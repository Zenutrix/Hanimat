/**
 * @file main.cpp
 * @author Thomas Schöpf / Hanimat
 * @brief Firmware fuer die HANIMAT Verkaufsmaschine (ESP32): Start, Hauptschleife, Reset-Menue.
 *
 * Aufbau der Module:
 *   config.h        Versionen, Pins, Grenzen, gemeinsame Typen
 *   state.*         gemeinsamer Laufzeit-Zustand
 *   settings.*      NVS: Laden/Speichern, Fach-Datenblock
 *   log.*, util.*   Logging, Hilfsfunktionen, Watchdog
 *   keypad.*        Tastatur und Bedienablauf am Automaten
 *   payment.*       Guthaben, Muenzen/Scheine, Warenausgabe, Verkaufslog, SumUp
 *   relay.*         Relais-Platinen (I2C)
 *   display.*       LVGL-Oberflaeche, i18n.* Display-Texte
 *   audio.*         Summer
 *   network.*       Netzwerk-Task: Telegram, Status-Heartbeat
 *   status.*        Ueberwachung: Bestand, Heap, NVS
 *   web.*, web_update.cpp  Weboberflaeche und Updates
 *   wg_tunnel.*     Fernzugriff ueber WireGuard (optional)
 *   service.*       Service-Menue am Automaten (Taster S1 kurz), slots.* Fach-Aktionen (Webif + Service)
 *
 * © Copyright Thomas Schöpf
 *
 * Der HANIMAT steht unter der **Creative Commons Namensnennung-NichtKommerziell-Weitergabe unter gleichen Bedingungen 4.0 International (CC BY-NC-SA 4.0)** Lizenz.
 * Urheber des Projekts ist Thomas Schöpf (Hanimat-Projekt).
 * Weitere Informationen finden Sie unter: www.hanimat.at
 */

#include <Arduino.h>
#include <esp_system.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <ESPmDNS.h>
#include <esp_wifi.h>
#include <LittleFS.h>
#include "state.h"
#include "settings.h"
#include "log.h"
#include "util.h"
#include "i18n.h"
#include "audio.h"
#include "display.h"
#include "keypad.h"
#include "payment.h"
#include "relay.h"
#include "network.h"
#include "status.h"
#include "web.h"
#include "wg_tunnel.h"
#include "service.h"

// --- Reset-Taster S1: kurz -> Service-Menue, 2 s halten -> Reset-Menue (1 = nur WLAN, 2 = Werksreset) ---
static constexpr unsigned long BTN_SHORT_MIN_MS = 50;   // kuerzer = Stoerung
static constexpr unsigned long BTN_SHORT_MAX_MS = 1500; // bis hier "kurz"; 1,5-2 s = nichts
static constexpr unsigned long BTN_LONG_MS      = 2000;
enum class ResetButtonState { NONE, DETECTING, MENU, CONFIRM };
static ResetButtonState resetButtonState = ResetButtonState::NONE;
static unsigned long resetDetectStartTime  = 0;
static unsigned long resetConfirmStartTime = 0;
static int  resetChoice        = 0;
static bool resetPinIsFloating = false; // offener Pin (ohne Taster bestueckt) -> Menue nie oeffnen

// --- Drossel bei Boot-Schleifen ---
// Im RTC-RAM (uebersteht Absturz/Watchdog/Software-Reset, nicht den Stromausfall; kein Flash-Verschleiss)
struct CrashGuard {
  uint32_t magic;
  uint32_t crashes;    // Abstuerze im aktuellen Zeitfenster
  uint32_t windowMs;   // Laufzeit seit dem ersten davon
  uint32_t uptimeMs;   // Laufzeit des letzten Starts (loop() schreibt sie laufend)
  uint32_t suppressed; // nicht einzeln gemeldete Abstuerze
  uint32_t throttled;
};
static RTC_NOINIT_ATTR CrashGuard crashGuard;
static constexpr uint32_t CRASH_GUARD_MAGIC  = 0x48435247; // "HCRG"
static constexpr uint32_t CRASH_WINDOW_MS    = 10UL * 60UL * 1000UL;
static constexpr uint32_t CRASH_STABLE_MS    = 10UL * 60UL * 1000UL;
static constexpr uint32_t CRASH_MAX_REPORTED = 3; // ab dem naechsten wird gedrosselt

static void updateCrashGuard(esp_reset_reason_t reason) {
  CrashGuard &g = crashGuard;
  if (reason == ESP_RST_POWERON || g.magic != CRASH_GUARD_MAGIC) {
    g = {};
    g.magic = CRASH_GUARD_MAGIC;
  }
  if (g.uptimeMs >= CRASH_STABLE_MS) { // der letzte Lauf war stabil -> von vorn
    g.crashes = g.windowMs = g.throttled = 0;
  }
  g.windowMs += min(g.uptimeMs, CRASH_WINDOW_MS + 1);
  g.uptimeMs = 0;
  if (!g.throttled && g.windowMs > CRASH_WINDOW_MS) g.crashes = g.windowMs = 0;
  if (!wasUnexpectedReset) return;

  if (g.crashes == 0) g.windowMs = 0;
  g.crashes++;
  if (g.crashes <= CRASH_MAX_REPORTED) return;
  crashThrottled = true;
  g.suppressed++;
  if (!g.throttled) {
    g.throttled = 1;
    logf("Absturzschleife: %u Abstuerze in kurzer Zeit, Meldungen werden gedrosselt.", (unsigned)g.crashes);
  }
}

/** @brief Nach 10 min stabilem Lauf: unterdrueckte Abstuerze einmal gesammelt melden. */
static void processCrashGuard() {
  uint32_t now = millis();
  crashGuard.uptimeMs = now;
  static bool stableHandled = false;
  if (stableHandled || now < CRASH_STABLE_MS) return;
  stableHandled = true;
  uint32_t n = crashGuard.suppressed;
  crashGuard.crashes = crashGuard.windowMs = crashGuard.throttled = crashGuard.suppressed = 0;
  if (n == 0) return;

  crashCount += (int)n;
  preferences.begin(NVS_NAMESPACE, false);
  preferences.putInt("crashCount", crashCount);
  preferences.end();
  logEventf("Absturzschleife beendet: %u weitere Abstuerze (Zaehler %d), jetzt stabil.", (unsigned)n, crashCount);
  if (telegramEnabled && telegramNotifyCrash)
    sendTelegramMessage(trf(T_CRASH_LOOP, (int)n, lastResetReason.c_str(), FIRMWARE_VERSION), true);
}

/** @brief Hardware-Reset-Grund auslesen und einordnen (vor dem Laden der Einstellungen). */
static void checkAndLogResetReason() {
  esp_reset_reason_t reason = esp_reset_reason();
  switch (reason) {
    case ESP_RST_POWERON:   lastResetReason = "Power-On Reset";           wasUnexpectedReset = false; break;
    case ESP_RST_EXT:       lastResetReason = "Externer Reset-Pin";       wasUnexpectedReset = false; break;
    case ESP_RST_SW:        lastResetReason = "Software Reset (normal)";  wasUnexpectedReset = false; break;
    case ESP_RST_DEEPSLEEP: lastResetReason = "Deep-Sleep Aufwachen";     wasUnexpectedReset = false; break;
    case ESP_RST_BROWNOUT:  lastResetReason = "Brownout (Unterspannung)"; wasUnexpectedReset = true;  break;
    case ESP_RST_PANIC:     lastResetReason = "PANIC / Exception";        wasUnexpectedReset = true;  break;
    case ESP_RST_INT_WDT:   lastResetReason = "Interrupt-WDT Timeout";    wasUnexpectedReset = true;  break;
    case ESP_RST_TASK_WDT:  lastResetReason = "Task-WDT Timeout";         wasUnexpectedReset = true;  break;
    case ESP_RST_WDT:       lastResetReason = "Watchdog Reset";           wasUnexpectedReset = true;  break;
    default:                lastResetReason = "Unbekannt (" + String((int)reason) + ")";
                            wasUnexpectedReset = true; break;
  }
  if (wasUnexpectedReset) logf("ABSTURZ erkannt! Grund: %s", lastResetReason.c_str());
  else                    logf("System: Neustart-Grund: %s", lastResetReason.c_str());
  updateCrashGuard(reason);
}

// --- WLAN-Setup: Status und Fehlergrund fuer Display/Log ---
static volatile uint8_t wifiLastDiscReason = 0;   // letzter STA-Disconnect-Grund (wifi_err_reason_t)
static volatile bool    wifiAssociated     = false; // mit Router verbunden (evtl. noch ohne IP)
static bool   wifiSaveAttempted = false;
// Start-Info (IP) nach dem Boot stehen lassen, bis Zeit abgelaufen oder jemand etwas eingibt
static constexpr unsigned long BOOT_INFO_HOLD_MS = 10000;
static bool          bootInfoHold  = false;
static unsigned long bootInfoStart = 0;
static String wifiSaveSsid;
static bool   bootInfoPending = false; // IP-Anzeige nachholen, sobald das WLAN da ist

// mDNS ("<name>.local"): nach jeder neuen IP im loop() (neu) starten - nicht im WLAN-Event selbst
static volatile bool mdnsRestartPending = false;

/** @brief mDNS (neu) starten: Webif unter http://<name>.local erreichbar. */
static void startMdns() {
  MDNS.end();
  if (!MDNS.begin(deviceHostname.c_str())) {
    logf("Netz: mDNS-Start fehlgeschlagen (%s.local).", deviceHostname.c_str());
    return;
  }
  MDNS.addService("http", "tcp", 80);
  logf("Netz: Erreichbar unter http://%s.local", deviceHostname.c_str());
}

// Statische IP aus dem Webif (auch nach einem WLAN-Neustart wieder anwenden)
static bool      staticIpSet = false;
static IPAddress staticIP, staticGateway, staticSubnet, staticDns;

/** @brief Sind WLAN-Zugangsdaten im Flash gespeichert? (initialisiert dabei den STA-Modus) */
static bool hasStoredWifi() {
  WiFi.mode(WIFI_STA);
  wifi_config_t conf;
  return esp_wifi_get_config(WIFI_IF_STA, &conf) == ESP_OK && conf.sta.ssid[0] != 0;
}

/** @brief Verbindung mit den gespeicherten Daten anstossen (blockiert nicht). */
static void beginStoredWifi() {
  WiFi.mode(WIFI_STA);
  if (staticIpSet) WiFi.config(staticIP, staticGateway, staticSubnet, staticDns);
  WiFi.setAutoReconnect(true);
  WiFi.begin();
}

/** @brief Zeitzone und NTP einstellen - auch ohne Verbindung, NTP synchronisiert dann spaeter. */
static void setupTime() {
  configTime(0, 0, "pool.ntp.org"); // NTP laeuft im Hintergrund
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
  tzset();
}

/** @brief Fehlergrund eines Verbindungsversuchs als Display-Text (+ optionaler Hinweis). */
static const char* wifiFailText(const char*& hint, char* codeBuf, size_t codeLen) {
  hint = "";
  uint8_t r = wifiLastDiscReason;
  if (wifiAssociated) return tr(S_WIFI_ERR_DHCP);
  switch (r) {
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_AUTH_EXPIRE:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_MIC_FAILURE:
      return tr(S_WIFI_ERR_PASS);
    case WIFI_REASON_NO_AP_FOUND:
      hint = tr(S_WIFI_HINT_24GHZ);
      return tr(S_WIFI_ERR_NOTFOUND);
    case 0:
      return tr(S_WIFI_ERR_TIMEOUT);
    default:
      snprintf(codeBuf, codeLen, tr(S_WIFI_ERR_CODE_FMT), (int)r);
      return codeBuf;
  }
}

/**
 * @brief WLAN verbinden bzw. Offline-Hotspot starten. Mit gespeicherten Zugangsdaten wird nur
 *        angestossen (loop() uebernimmt); das WiFiManager-Portal gibt es nur ohne Zugangsdaten
 *        (Ersteinrichtung, WLAN-Reset) und direkt nach einem WLAN-Wechsel im Webif.
 */
static void setupNetwork() {
  // Netzwerkname vor dem ersten WiFi.mode()/begin(): der Core uebernimmt ihn beim Start der
  // STA-Schnittstelle (spaeter gesetzt wirkt er erst nach einem WLAN-Neustart). Bleibt auch fuer
  // den WLAN-Neustart in checkWifiConnection() gespeichert. Fritzbox & Co.: http://<name>/
  WiFi.setHostname(deviceHostname.c_str());

  if (digitalRead(OFFLINE_MODE_PIN) == LOW) {
    logMessage("Netz: Offline-Modus (eigener Hotspot).");
    WiFi.softAP("HANIMAT-Offline", SETUP_AP_PASSWORD);
    WiFi.softAPsetHostname(deviceHostname.c_str());
    startMdns(); // auch im eigenen Hotspot: http://<name>.local
    setupTime();
    displayOfflineModeScreen(WiFi.softAPIP().toString());
    bootInfoHold = true;
    return;
  }

  WiFiManager wm;
  wm.setHostname(deviceHostname.c_str());
  // Verbindungsaufbau braucht im AP+STA-Betrieb oft 5-10 s (Kanalwechsel, DHCP).
  // Mit nur 3 s schlug das Speichern im Setup-Portal fehl -> Portal blieb offen.
  wm.setConnectTimeout(15);      // Boot mit gespeicherten Daten
  wm.setSaveConnectTimeout(30);  // nach "Save" im Setup-Portal
  wm.setConfigPortalTimeout(180);
  wm.setAPCallback(configModeCallback);
  // Nach "Save" das Portal verlassen, auch wenn die Verbindung scheitert -> wir zeigen den Grund an
  wm.setBreakAfterConfig(true);
  wm.setPreSaveConfigCallback([&wm]() {
    wifiSaveAttempted  = true;
    wifiSaveSsid       = wm.server ? wm.server->arg("s") : String();
    wifiLastDiscReason = 0;
    wifiAssociated     = false;
    logf("WLAN: Zugangsdaten gespeichert, verbinde mit '%s'...", wifiSaveSsid.c_str());
    char net[64];
    snprintf(net, sizeof(net), tr(S_WIFI_NET_FMT), wifiSaveSsid.c_str());
    displayWifiSetupStatus(tr(S_WIFI_CONNECTING), net, tr(S_WIFI_WAIT), "", false);
  });
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t info) {
    wifiLastDiscReason = info.wifi_sta_disconnected.reason;
    wifiAssociated = false;
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t) {
    wifiAssociated = true;
  }, ARDUINO_EVENT_WIFI_STA_CONNECTED);
  // Neue IP (Boot, Reconnect, nach WLAN-Neustart): mDNS im loop() neu starten
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t) {
    mdnsRestartPending = true;
  }, ARDUINO_EVENT_WIFI_STA_GOT_IP);

  preferences.begin(NVS_NAMESPACE, false);
  // Statische IP, falls im Web-Interface konfiguriert
  if (preferences.isKey("static_ip")) {
    staticIP.fromString(preferences.getString("static_ip", ""));
    staticGateway.fromString(preferences.getString("gateway", ""));
    staticSubnet.fromString(preferences.getString("subnet", ""));
    staticDns.fromString(preferences.getString("dns1", "8.8.8.8"));
    if (staticIP[0] != 0) {
      staticIpSet = true;
      wm.setSTAStaticIPConfig(staticIP, staticGateway, staticSubnet, staticDns);
    }
  }
  // Neue WLAN-Zugangsdaten aus dem Web-Interface uebernehmen
  String ovSsid, ovPass;
  if (preferences.isKey("wifi_ssid")) {
    ovSsid = preferences.getString("wifi_ssid", "");
    ovPass = preferences.getString("wifi_pass", "");
    preferences.remove("wifi_ssid");
    preferences.remove("wifi_pass");
  }
  preferences.end();
  if (ovSsid.length() > 0) {
    wm.resetSettings();                          // alte WiFiManager-Zugangsdaten loeschen
    WiFi.begin(ovSsid.c_str(), ovPass.c_str());  // neue in den Flash schreiben
    delay(300);
  } else if (hasStoredWifi()) {
    // Kein Portal: sofort verkaufsbereit, auch wenn der Router gerade nicht da ist
    beginStoredWifi();
    setupTime();
    bootInfoPending = true;
    logMessage("Netz: Verbinde im Hintergrund mit dem gespeicherten WLAN.");
    return;
  }

  bool connected = wm.autoConnect("HANIMAT-Setup", SETUP_AP_PASSWORD);
  // Solange im Portal gespeichert wurde, die Verbindung aber scheitert: Grund zeigen, Portal neu starten.
  // Laeuft das Portal ohne "Save" ab (Timeout), geht es ohne WLAN weiter.
  while (!connected && wifiSaveAttempted) {
    const char* hint;
    char codeBuf[32];
    const char* reason = wifiFailText(hint, codeBuf, sizeof(codeBuf));
    logEventf("WLAN: Verbindung zu '%s' fehlgeschlagen: %s (Grund %u, Status %s)",
              wifiSaveSsid.c_str(), reason, (unsigned)wifiLastDiscReason,
              wm.getWLStatusString(wm.getLastConxResult()).c_str());
    char net[64];
    snprintf(net, sizeof(net), tr(S_WIFI_NET_FMT), wifiSaveSsid.c_str());
    displayWifiSetupStatus(tr(S_WIFI_FAILED), net, reason, *hint ? hint : tr(S_WIFI_RETRY), true);
    if (soundEnabled) { ledcWriteTone(0, 400); delay(400); ledcWriteTone(0, 0); }
    delay(8000);  // Zeit zum Ablesen
    wifiSaveAttempted = false;
    connected = wm.startConfigPortal("HANIMAT-Setup", SETUP_AP_PASSWORD);
  }
  setupTime();
  if (!connected) {
    logMessage("Netz: Verbindung fehlgeschlagen / Setup-Portal beendet.");
    return;
  }
  logf("Netz: Verbunden, IP %s", WiFi.localIP().toString().c_str());
  displayWifiConnectedScreen(WiFi.localIP().toString(), String(FIRMWARE_VERSION));
  bootInfoHold = true;
}

void setup() {
  // --- 1. Sofort sichtbarer Start ---
  Serial.begin(115200);
  logInit();
  initDisplay();
  displayStartupScreen();
  logf("System: Start HANIMAT %s", FIRMWARE_VERSION);
  bootTime = millis();
  checkAndLogResetReason();

  // --- 2. Relais sofort in definierten AUS-Zustand ---
  relayInit();

  if (!LittleFS.begin(true)) { // true = bei Fehler formatieren
    logMessage("FEHLER: LittleFS konnte nicht gestartet werden!");
  } else {
    logf("LittleFS gestartet, %u Bytes frei.", (unsigned)(LittleFS.totalBytes() - LittleFS.usedBytes()));
    logStartEventWriter();
    if (wasUnexpectedReset && !crashThrottled) logEventf("ABSTURZ erkannt beim Start: %s", lastResetReason.c_str());
  }

  // --- 3. Pins & Zahlungseingaenge ---
  pinMode(WIFI_RESET_BUTTON, INPUT);
  pinMode(OFFLINE_MODE_PIN, INPUT_PULLUP);
  pinMode(SUMUP_BUTTON_PIN, INPUT);
  audioInit();
  keypadInit();
  paymentInitInputs();

  // --- 4. Einstellungen laden ---
  loadSettings();
  wgTunnelInit();            // Fernzugriff: Einstellungen pruefen (Start erst mit WLAN-IP)
  relayEnsureOffAfterBoot(); // Platinen der aktiven Faecher sicher ausschalten
  sumUpRestorePending(); // offene/abgebrochene Kartenzahlungen nachkontrollieren (sobald WLAN da ist)
  applyLVGLTheme();
  applyLanguage();

  // --- 5. Reset-Pin pruefen (ohne bestueckten Taster floatet er) ---
  int lowCount = 0;
  for (int i = 0; i < 500; i++) {
    if (digitalRead(WIFI_RESET_BUTTON) == LOW) lowCount++;
    delayMicroseconds(100);
  }
  resetPinIsFloating = (lowCount > 5);

  // --- 6. Netzwerk & Dienste ---
  setupNetwork();
  networkBegin();
  setupWebServer();
  if (wasUnexpectedReset && !crashThrottled && telegramEnabled && telegramNotifyCrash) pendingCrashTelegram = true;

  // Loop-Watchdog erst jetzt scharf schalten (das WLAN-Portal darf minutenlang laufen)
  enableLoopWatchdog();

  uint32_t lvUsed, lvPeak, lvTotal;
  displayMemUsage(lvUsed, lvPeak, lvTotal);
  logf("System: Setup abgeschlossen. Heap frei %u B, LVGL %u von %u B.", ESP.getFreeHeap(), lvUsed, lvTotal);
  digitalWrite(BILL_INHIBIT_PIN, LOW); // Scheinpruefer freigeben
  displayNeedsUpdate = true;
  lastUserInteractionTime = millis();
  bootInfoStart = lastUserInteractionTime;
  currentSystemState = CurrentSystemState::IDLE;
}

/**
 * @brief Reset-Taster S1: kurz (50 ms bis 1,5 s) -> Service-Menue (service.cpp); 2 s halten -> Reset-Menue
 *        (1 = nur WLAN, 2 = Werksreset, * = Abbruch, # bestaetigt). Losgelassen zwischen 1,5 und 2 s: nichts.
 */
static void processResetButton() {
  if (resetPinIsFloating) return;
  bool btnPressed = (digitalRead(WIFI_RESET_BUTTON) == LOW);

  switch (resetButtonState) {
    case ResetButtonState::NONE:
      if (btnPressed) {
        resetButtonState = ResetButtonState::DETECTING;
        resetDetectStartTime = millis();
      }
      break;

    case ResetButtonState::DETECTING:
      if (!btnPressed) {
        unsigned long held = millis() - resetDetectStartTime;
        resetButtonState = ResetButtonState::NONE; // unter 50 ms: Stoerung, kein echter Tastendruck
        if (held >= BTN_SHORT_MIN_MS && held < BTN_SHORT_MAX_MS) serviceButtonShortPress();
      } else if (millis() - resetDetectStartTime >= BTN_LONG_MS) {
        resetButtonState = ResetButtonState::MENU;
        resetConfirmStartTime = millis();
        if (serviceMenuActive()) {
          serviceExit("Reset-Menue", ServiceExit::SILENT);
          displayNeedsUpdate = false; // sonst zeichnet loop() gleich die Startansicht ueber das Reset-Menue
        }
        logMessage("Reset-Taster gedrueckt. Auswahl: 1 = WLAN, 2 = Werksreset, * = Abbruch.");
        lastDrawnMode = DrawnMode::NONE;
        displayResetScreen(0);
        playKeyPressBeep();
      }
      break;

    case ResetButtonState::MENU: {
      char key = manualGetKeyState();
      if (key == '1' || key == '2') {
        resetChoice = key - '0';
        resetButtonState = ResetButtonState::CONFIRM;
        resetConfirmStartTime = millis();
        displayResetScreen(resetChoice);
        playKeyPressBeep();
      } else if (key == '*' || millis() - resetConfirmStartTime >= 15000) {
        logMessage("Reset-Menue abgebrochen.");
        resetButtonState = ResetButtonState::NONE;
        resetDisplayToDefault();
      }
      break;
    }

    case ResetButtonState::CONFIRM: {
      char key = manualGetKeyState();
      if (key == '#') {
        lastDrawnMode = DrawnMode::NONE;
        if (resetChoice == 1) {
          logEvent("WLAN-RESET bestaetigt (Einstellungen bleiben erhalten).");
          displayResetScreen(3);
          playKeyPressBeep();
        } else {
          logEvent("WERKSRESET bestaetigt!");
          displayResetScreen(4);
          playErrorSound();
        }
        delay(2000); // Anzeige vor dem Neustart - hier bewusst blockierend
        if (resetChoice != 1) {
          preferences.begin(NVS_NAMESPACE, false);
          preferences.clear();
          preferences.end();
        }
        WiFiManager wm;
        wm.resetSettings();
        safeRestart(resetChoice == 1 ? "WLAN-Reset" : "Werksreset", resetChoice == 1);
      } else if (key == '*' || millis() - resetConfirmStartTime >= 10000) {
        logMessage("Reset abgebrochen.");
        resetButtonState = ResetButtonState::NONE;
        resetDisplayToDefault();
      }
      break;
    }
  }
}

// Lange ohne WLAN: den ganzen WLAN-Stack neu starten (hoechstens alle 30 min, nur im Leerlauf)
static constexpr unsigned long WIFI_ESCALATE_AFTER_MS = 30UL * 60UL * 1000UL;
static constexpr unsigned long WIFI_IDLE_NEEDED_MS    = 2UL * 60UL * 1000UL;
static constexpr unsigned long WIFI_OFF_PAUSE_MS      = 1000;

/** @brief Kein Kauf, keine Zahlung, kein Test/Update und seit 2 min keine Bedienung. */
static bool isIdleForWifiRestart() {
  return currentSystemState == CurrentSystemState::IDLE && !dispenseJob.active && !isSumUpTransactionActive &&
         !relayTestsActive() && !otaUpdateInProgress &&
         elapsedSince(lastUserInteractionTime, WIFI_IDLE_NEEDED_MS) &&
         elapsedSince(lastActivityTimeWeb, WIFI_IDLE_NEEDED_MS);
}

/** @brief WLAN periodisch pruefen, bei Verlust neu verbinden, nach langer Zeit den Stack neu starten. */
static void checkWifiConnection() {
  static unsigned long lastWiFiCheckTime = 0;
  static unsigned long downSince = 0, lastRestart = 0, offSince = 0;
  static bool down = false, restarted = false, radioOff = false, wasConnected = false;
  if (digitalRead(OFFLINE_MODE_PIN) == LOW) return;

  if (radioOff) { // zweiter Schritt des WLAN-Neustarts, ohne delay()
    if (!elapsedSince(offSince, WIFI_OFF_PAUSE_MS)) return;
    radioOff = false;
    beginStoredWifi();
    lastWiFiCheckTime = millis();
    return;
  }

  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected != wasConnected) {
    wasConnected = connected;
    displayNeedsUpdate = true; // WLAN-Punkt am Display
    if (connected) logf("Netz: Verbunden, IP %s", WiFi.localIP().toString().c_str());
  }
  if (connected && mdnsRestartPending) {
    mdnsRestartPending = false;
    startMdns();
  }
  // Fernzugriff (WireGuard): Task einmalig starten, sobald das WLAN eine IP hat (nicht im
  // Offline-Hotspot - siehe oben - und nicht im Setup-Portal, dort ist nie WL_CONNECTED)
  if (connected) wgTunnelStart();
  // Nach einem Start ohne blockierenden Verbindungsaufbau die IP-Anzeige nachholen
  if (connected && bootInfoPending) {
    bootInfoPending = false;
    if (currentSystemState == CurrentSystemState::IDLE && !isSumUpTransactionActive && !dispenseJob.active &&
        !errorDisplayActive && creditCents == 0 && millis() - bootTime < 120000UL) {
      displayWifiConnectedScreen(WiFi.localIP().toString(), String(FIRMWARE_VERSION));
      lastUserInteractionTime = millis();
      bootInfoStart = lastUserInteractionTime;
      bootInfoHold  = true;
    }
  }
  if (connected) {
    down = false;
    return;
  }
  if (!down) {
    down = true;
    downSince = millis();
  }

  if (millis() - lastWiFiCheckTime < 30000) return;
  lastWiFiCheckTime = millis();

  if (elapsedSince(downSince, WIFI_ESCALATE_AFTER_MS) &&
      (!restarted || elapsedSince(lastRestart, WIFI_ESCALATE_AFTER_MS)) &&
      isIdleForWifiRestart() && hasStoredWifi()) {
    logEventf("Netz: Seit %lu min ohne WLAN - starte den WLAN-Teil neu.", (millis() - downSince) / 60000UL);
    restarted   = true;
    lastRestart = millis();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    radioOff = true;
    offSince = millis();
    return;
  }
  logMessage("Netz: WLAN-Verbindung verloren, verbinde neu...");
  WiFi.reconnect();
}

void loop() {
  webLoop();
  displayTick();
  processCrashGuard();

  if (pendingCrashTelegram) {
    pendingCrashTelegram = false;
    sendTelegramMessage(trf(T_CRASH, lastResetReason.c_str(), crashCount, FIRMWARE_VERSION), true);
  }

  // Fehlermeldung am Display nach ERROR_DISPLAY_MS beenden (ueberlaufsicher)
  if (errorDisplayActive && millis() - errorDisplayStart >= ERROR_DISPLAY_MS) {
    errorDisplayActive = false;
    resetDisplayToDefault();
  }

  processAudio();
  processRelayJobs();
  processResetButton();

  // --- Bedienung am Automaten (nicht waehrend Update oder Kartenzahlung) ---
  if (serviceMenuActive()) {
    processServiceMenu(); // Service-Menue statt Kauf-Bedienung (Taster S1 kurz)
  } else if (currentSystemState != CurrentSystemState::OTA_UPDATE && !isSumUpTransactionActive) {
    processInputTimeouts();
    processKeypad();

    // Fortschrittsbalken waehrend der Ausgabe alle 200 ms neu zeichnen
    static unsigned long lastDispenseBarUpdate = 0;
    if (currentSystemState == CurrentSystemState::DISPENSING && millis() - lastDispenseBarUpdate >= 200) {
      lastDispenseBarUpdate = millis();
      displayNeedsUpdate = true;
    }
  }

  // --- Geld und Warenausgabe IMMER auswerten (auch waehrend Kartenzahlung/Update) ---
  // Muenz-/Scheinimpulse laufen per Interrupt weiter auf; frueher wurden sie hier ausgesetzt und
  // ergaben danach eine ungueltige Summe (Geld weg). Eine laufende Ausgabe muss ihr Relais immer
  // rechtzeitig ausschalten koennen.
  processAcceptedCoin();
  processBillAcceptorPulses();
  processDispenseJob();

  processSumUp();
  checkNetworkTask();

  // Display nur aktualisieren, wenn noetig - nicht waehrend Update, Kartenzahlung oder Fehlermeldung
  // IP-/Hotspot-Anzeige nach dem Start stehen lassen (endet bei Tastendruck, Geldeinwurf o. ae.)
  if (bootInfoHold && (lastUserInteractionTime != bootInfoStart ||
                       currentSystemState != CurrentSystemState::IDLE ||
                       elapsedSince(bootInfoStart, BOOT_INFO_HOLD_MS))) {
    bootInfoHold = false;
    displayNeedsUpdate = true;
  }
  if (displayNeedsUpdate && !bootInfoHold && currentSystemState != CurrentSystemState::OTA_UPDATE &&
      !isSumUpTransactionActive && !errorDisplayActive && !serviceMenuActive()) {
    updateDisplayScreen();
    displayNeedsUpdate = false;
  }

  checkWifiConnection();
  checkHeapMonitor();
  checkNvsHealth();
  processCreditHousekeeping();

  // 1 ms abgeben statt Dauerschleife: der Kern laeuft sonst ununterbrochen auf 100 %.
  // Unkritisch: Muenzen/Scheine zaehlen per Interrupt, Tasten werden mit 50 ms entprellt.
  delay(1);
}
