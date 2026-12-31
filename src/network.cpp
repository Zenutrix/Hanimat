// =================================================================
//  NETZWERK-TASK (siehe network.h)
// =================================================================
#include "network.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <UniversalTelegramBot.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include "state.h"
#include "log.h"
#include "util.h"

static const int      TG_QUEUE_LEN        = 6;
static const size_t   TG_MAX_TEXT         = 480;
static const uint32_t NET_TASK_STACK      = 12288; // TLS-Handshake braucht viel Stack
static const unsigned long TG_MIN_INTERVAL_MS  = 3000;    // Rate-Limit: 1 Nachricht / 3 s
static const unsigned long STATUS_INTERVAL_MS  = 3600000; // Heartbeat alle 60 min
static const unsigned long STATUS_FIRST_DELAY  = 20000;   // erster Heartbeat 20 s nach dem Start

// Fehlgeschlagene Telegram-Nachrichten: wachsende Pause, begrenzt durch Versuche und Alter
static const unsigned long TG_BACKOFF_MS[]     = { 10000, 30000, 60000, 120000, 300000 };
static const int           TG_MAX_ATTEMPTS     = 12;                         // ca. 40 min bei bestehendem WLAN
static const unsigned long TG_MAX_AGE_MS       = 24UL * 60UL * 60UL * 1000UL;
static const int           TG_IDLE_AFTER_FAILS = 3;                          // siehe networkIdle()

static const char* STATUS_SERVER_URL = "https://status.hanimat.at/api.php";
static const char* STATUS_API_KEY    = "HanimatKeyStatus";

struct TelegramMsg { char text[TG_MAX_TEXT]; unsigned long queuedMs; bool important; };

// Eigene Liste statt FreeRTOS-Queue: bei Platzmangel soll gezielt eine unwichtige Nachricht weichen
static TelegramMsg*      tgList     = nullptr; // TG_QUEUE_LEN Eintraege, aelteste zuerst
static volatile int      tgCount    = 0;
static SemaphoreHandle_t tgMutex    = nullptr;
static volatile bool     tgHeld     = false;   // der Task haelt eine noch nicht gesendete Nachricht
static volatile int      tgFails    = 0;       // Fehlversuche dieser Nachricht
static volatile bool     tgRetryNow = false;   // neue Zugangsdaten -> sofort erneut versuchen
static volatile unsigned long netBeat = 0;     // letztes Lebenszeichen des Tasks
static SemaphoreHandle_t cfgMutex   = nullptr;
static TaskHandle_t      netTask    = nullptr;
static volatile bool     netSending = false;

// Kopie der Zugangsdaten nur fuer den Task (die String-Variablen in state.h gehoeren dem loop()-Task)
static char tgToken[96]  = "";
static char tgChatId[40] = "";

// --- SumUp-Auftraege (je eine Warteschlange fuer Auftrag und Ergebnis, Laenge 1) ---
struct SumUpRequest { SumUpOp op; int amountCents; char txId[64]; };
static QueueHandle_t     sumUpReqQueue = nullptr;
static QueueHandle_t     sumUpResQueue = nullptr;
static SemaphoreHandle_t sumUpMutex    = nullptr;
static volatile bool     sumUpInFlight = false;
static unsigned long     sumUpSubmitMs = 0;    // nur loop()-Task

static bool isOnline() {
  return digitalRead(OFFLINE_MODE_PIN) != LOW && WiFi.status() == WL_CONNECTED;
}

void networkSetTelegramConfig(const String& token, const String& chatId) {
  if (cfgMutex) xSemaphoreTake(cfgMutex, portMAX_DELAY);
  strlcpy(tgToken,  token.c_str(),  sizeof(tgToken));
  strlcpy(tgChatId, chatId.c_str(), sizeof(tgChatId));
  if (cfgMutex) xSemaphoreGive(cfgMutex);
  tgRetryNow = true;
}

/** @brief Eintrag aus der Liste nehmen (nur unter tgMutex). */
static void tgRemove(int index) {
  memmove(&tgList[index], &tgList[index + 1], (tgCount - index - 1) * sizeof(TelegramMsg));
  tgCount = tgCount - 1;
}

void sendTelegramMessage(const String& message, bool important) {
  if (!telegramEnabled) return;
  if (telegramBotToken.length() == 0 || telegramChatId.length() == 0) {
    logMessage("Telegram: Nicht konfiguriert, Nachricht verworfen.");
    return;
  }
  if (!tgList) return;
  bool droppedOld = false, droppedNew = false;
  xSemaphoreTake(tgMutex, portMAX_DELAY);
  if (tgCount >= TG_QUEUE_LEN) {
    // Voll: die aelteste unwichtige weicht. Sind alle wichtig, verdraengt nur eine wichtige die aelteste.
    int victim = -1;
    for (int i = 0; i < tgCount; i++) {
      if (!tgList[i].important) { victim = i; break; }
    }
    if (victim < 0 && important) victim = 0;
    if (victim >= 0) { tgRemove(victim); droppedOld = true; }
    else             droppedNew = true;
  }
  if (!droppedNew) {
    TelegramMsg &m = tgList[tgCount];
    strlcpy(m.text, message.c_str(), sizeof(m.text));
    m.queuedMs  = millis();
    m.important = important;
    tgCount = tgCount + 1;
  }
  xSemaphoreGive(tgMutex);
  if (droppedOld) logEvent("Telegram: Warteschlange voll, aeltere Nachricht verworfen.");
  if (droppedNew) logEvent("Telegram: Warteschlange voll, neue Nachricht verworfen.");
  if (netTask) xTaskNotifyGive(netTask);
}

/** @brief Aelteste Nachricht aus der Liste in den Task uebernehmen. */
static bool tgTake(TelegramMsg &out) {
  bool got = false;
  xSemaphoreTake(tgMutex, portMAX_DELAY);
  if (tgCount > 0) {
    out = tgList[0];
    tgHeld = true; // vor dem Entfernen setzen, damit networkIdle() keine Luecke sieht
    tgRemove(0);
    got = true;
  }
  xSemaphoreGive(tgMutex);
  return got;
}

bool networkOnline() {
  return isOnline();
}

bool networkIdle() {
  if (netSending) return false;
  if (!tgHeld && tgCount == 0) return true;
  return tgFails >= TG_IDLE_AFTER_FAILS;
}

static void sendStatusPing() {
  // client VOR http anlegen: lokale Objekte werden in umgekehrter Reihenfolge zerstoert, und
  // ~HTTPClient darf nicht auf einen schon zerstoerten Client zugreifen
  WiFiClientSecure client;
  HTTPClient http;
  client.setInsecure();
  client.setHandshakeTimeout(TLS_HANDSHAKE_TIMEOUT_S);
  http.setConnectTimeout(3000);
  http.setTimeout(3000);

  char chipId[12];
  snprintf(chipId, sizeof(chipId), "%X", (uint32_t)ESP.getEfuseMac());
  String url = String(STATUS_SERVER_URL) + "?id=" + chipId + "&key=" + STATUS_API_KEY + "&v=" + FIRMWARE_VERSION;

  if (http.begin(client, url)) {
    int code = http.GET();
    if      (code == 200) logMessage("Status: Heartbeat OK.");
    else if (code > 0)    logf("Status: Server-Fehler %d.", code);
    else                  logMessage("Status: Heartbeat fehlgeschlagen (Timeout/Netzwerk).");
    http.end();
  } else {
    logMessage("Status: Verbindung fehlgeschlagen.");
  }
}

static void netTaskMain(void*) {
  WiFiClientSecure client;
  client.setInsecure(); // Telegram rotiert Intermediate-CAs regelmaessig - Pinning wuerde brechen
  client.setHandshakeTimeout(TLS_HANDSHAKE_TIMEOUT_S);
  UniversalTelegramBot bot("", client);
  char activeToken[sizeof(tgToken)] = "";
  char chatId[sizeof(tgChatId)];

  unsigned long lastSend = 0;
  unsigned long lastPing = 0;
  unsigned long retryWait = 0; // Pause nach einem Fehlversuch
  bool firstPingDone = false;
  static TelegramMsg msg; // Nachricht bleibt hier, bis der Versand geklappt hat

  for (;;) {
    netBeat = millis();
    // --- SumUp (Vorrang: der Kunde steht am Automaten) ---
    SumUpRequest req;
    if (xQueueReceive(sumUpReqQueue, &req, 0) == pdTRUE) {
      SumUpResult res = {};
      res.op = req.op;
      xSemaphoreTake(sumUpMutex, portMAX_DELAY);
      if (req.op == SumUpOp::START) {
        String txId;
        int httpCode = 0;
        res.ok = sumUp.startPayment(req.amountCents, txId, &httpCode);
        res.httpCode = (int16_t)httpCode;
        strlcpy(res.txId, txId.c_str(), sizeof(res.txId));
      } else {
        if (req.op == SumUpOp::CANCEL_AND_STATUS) res.cancelOk = sumUp.cancel();
        // Nach einem Abbruch noch einmal nachsehen: das Terminal kann kurz davor bezahlt haben
        String status = sumUp.checkStatus(String(req.txId));
        strlcpy(res.status, status.c_str(), sizeof(res.status));
        res.ok = true;
      }
      xSemaphoreGive(sumUpMutex);
      xQueueOverwrite(sumUpResQueue, &res);
      continue; // gleich nach weiteren Auftraegen sehen
    }

    // --- Telegram (nicht waehrend einer Kartenzahlung: ein Versand kann Sekunden dauern) ---
    if (!telegramEnabled) {
      if (tgHeld || tgCount > 0) {
        xSemaphoreTake(tgMutex, portMAX_DELAY);
        tgCount = 0;
        xSemaphoreGive(tgMutex);
        tgHeld  = false;
        tgFails = 0;
      }
    } else if (!isSumUpTransactionActive) {
      if (!tgHeld && tgTake(msg)) {
        tgFails   = 0;
        retryWait = 0;
      }
      if (tgRetryNow) {
        tgRetryNow = false;
        tgFails    = 0;
        retryWait  = 0;
      }
      if (tgHeld && millis() - msg.queuedMs > TG_MAX_AGE_MS) {
        logEvent("Telegram: Nachricht nach 24 h nicht zustellbar, verworfen.");
        tgHeld  = false;
        tgFails = 0;
      } else if (tgHeld && isOnline() && millis() - lastSend >= max(TG_MIN_INTERVAL_MS, retryWait)) {
        netSending = true;
        xSemaphoreTake(cfgMutex, portMAX_DELAY);
        if (strcmp(activeToken, tgToken) != 0) {
          strlcpy(activeToken, tgToken, sizeof(activeToken));
          bot.updateToken(String(activeToken));
        }
        strlcpy(chatId, tgChatId, sizeof(chatId));
        xSemaphoreGive(cfgMutex);

        bool sent = bot.sendMessage(chatId, msg.text, "");
        lastSend = millis();
        netBeat  = lastSend;
        if (sent) {
          logMessage("Telegram: Nachricht gesendet.");
          tgHeld    = false;
          tgFails   = 0;
          retryWait = 0;
        } else if (tgFails + 1 >= TG_MAX_ATTEMPTS) {
          logEventf("Telegram: Nachricht nach %d Versuchen verworfen.", TG_MAX_ATTEMPTS);
          tgHeld  = false;
          tgFails = 0;
        } else {
          const int steps = sizeof(TG_BACKOFF_MS) / sizeof(TG_BACKOFF_MS[0]);
          retryWait = TG_BACKOFF_MS[min((int)tgFails, steps - 1)];
          tgFails = tgFails + 1;
          logf("Telegram: Sendefehler, neuer Versuch in %lu s.", retryWait / 1000UL);
        }
        netSending = false;
      }
    }

    // --- Status-Heartbeat ---
    bool pingDue = firstPingDone ? (millis() - lastPing >= STATUS_INTERVAL_MS)
                                 : (millis() >= STATUS_FIRST_DELAY);
    if (pingDue) {
      lastPing = millis();
      firstPingDone = true;
      if (statusEnabled && isOnline()) sendStatusPing();
    }

    // Auf neue Auftraege warten (SumUp/Telegram wecken den Task sofort), sonst max. 200 ms
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(200));
  }
}

void networkBegin() {
  if (netTask) return;
  tgMutex       = xSemaphoreCreateMutex();
  tgList        = (TelegramMsg*)malloc(TG_QUEUE_LEN * sizeof(TelegramMsg));
  cfgMutex      = xSemaphoreCreateMutex();
  sumUpReqQueue = xQueueCreate(1, sizeof(SumUpRequest));
  sumUpResQueue = xQueueCreate(1, sizeof(SumUpResult));
  sumUpMutex    = xSemaphoreCreateMutex();
  networkSetTelegramConfig(telegramBotToken, telegramChatId);
  netBeat = millis();
  // Kern 0 (dort laeuft auch der WLAN-Stack), loop() laeuft auf Kern 1
  if (xTaskCreatePinnedToCore(netTaskMain, "net", NET_TASK_STACK, nullptr, 1, &netTask, 0) != pdPASS) {
    logEvent("FEHLER: Netzwerk-Task konnte nicht gestartet werden (zu wenig Speicher).");
    netTask = nullptr;
  }
}

bool netSumUpSubmit(SumUpOp op, int amountCents, const String& txId) {
  if (!netTask || sumUpInFlight) return false;
  SumUpRequest req;
  req.op = op;
  req.amountCents = amountCents;
  strlcpy(req.txId, txId.c_str(), sizeof(req.txId));
  if (xQueueSend(sumUpReqQueue, &req, 0) != pdTRUE) return false;
  sumUpInFlight = true;
  sumUpSubmitMs = millis();
  xTaskNotifyGive(netTask);
  return true;
}

bool netSumUpTakeResult(SumUpResult& out) {
  if (!sumUpResQueue || xQueueReceive(sumUpResQueue, &out, 0) != pdTRUE) return false;
  sumUpInFlight = false;
  return true;
}

bool netSumUpBusy() {
  return sumUpInFlight;
}

bool sumUpLock(uint32_t timeoutMs) {
  if (!sumUpMutex) return true;
  unsigned long start = millis();
  while (xSemaphoreTake(sumUpMutex, pdMS_TO_TICKS(100)) != pdTRUE) {
    feedWatchdog();
    if (millis() - start >= timeoutMs) return false;
  }
  return true;
}
void sumUpUnlock() { if (sumUpMutex) xSemaphoreGive(sumUpMutex); }

unsigned long netTaskStallMs() {
  if (!netTask) return 0;
  unsigned long beat = netBeat; // zuerst lesen: sonst koennte millis() - beat unterlaufen
  return millis() - beat;
}

unsigned long netSumUpAgeMs() {
  return sumUpInFlight ? millis() - sumUpSubmitMs : 0;
}
