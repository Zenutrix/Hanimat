// =================================================================
//  ZAHLUNG (siehe payment.h)
// =================================================================
#include "payment.h"
#include "service.h"
#include <LittleFS.h>
#include "state.h"
#include "settings.h"
#include "log.h"
#include "util.h"
#include "i18n.h"
#include "audio.h"
#include "display.h"
#include "relay.h"
#include "network.h"
#include "status.h"
#include "keypad.h"

SaleLogEntry saleLog[SALE_LOG_SIZE];
int saleLogCount = 0;
int saleLogNext  = 0;

// --- Muenz-/Scheinpruefer (ISR) ---
static volatile int           coinPulseCount           = 0;
static volatile unsigned long lastCoinPulseTime        = 0;
static volatile unsigned long billAcceptorPulseCount   = 0;
static volatile unsigned long lastBillPulseEdgeTime    = 0;
static volatile unsigned long lastBillDebounceEdgeTime = 0;
static volatile bool          billStartupWindowOver    = false;

// --- Guthaben-Automatik ---
static int  autoCreditResetLastDay = -1;    // Tageskennung des letzten Resets (Jahr*1000+Tag, -1 = noch nie), im NVS "acrLastDay"
static bool autoCreditResetPending = false; // Zielzeit erreicht, wartet auf einen Kauf-freien Moment
static unsigned long lastAutoCreditResetCheck = 0;
static bool creditWarnSent = false;          // Telegram-Warnschwelle: nur einmal je Ueberschreitung

// --- Guthaben sichern: Zeitpunkt der ersten noch nicht gesicherten Aenderung ---
static bool          creditSavePending = false;
static unsigned long creditSaveDueFrom = 0;

// --- Scheinpruefer: Stoerfenster nach einem Relais-Schaltvorgang ---
// Nur einzelne Flanken direkt beim Schalten ignorieren (frueher: 1 s lang ALLE Impulse verworfen
// -> ein Schein, dessen Impulse in dieses Fenster fielen, ging verloren).
static const unsigned long RELAY_NOISE_IGNORE_MS = 30;

// --- SumUp: Nachkontrolle nach Abbruch/Timeout ---
// Die SumUp-History liefert Zahlungen teils verzoegert. Wurde am Terminal kurz vor dem Abbruch
// doch noch bezahlt, wird das hier erkannt und als Guthaben gutgeschrieben.
// Das Fenster zaehlt erst als abgelaufen, wenn ausserdem SUMUP_LATE_MIN_OK_CHECKS Abfragen
// tatsaechlich bei SumUp angekommen sind (nach einem WLAN-Ausfall wird also erneut geprueft).
static const unsigned long SUMUP_LATE_CHECK_WINDOW_MS      = 45000;
static const unsigned long SUMUP_LATE_CHECK_LONG_WINDOW_MS = 10UL * 60UL * 1000UL; // Abbruch nicht bestaetigt / nach Neustart
static const unsigned long SUMUP_LATE_CHECK_MAX_MS         = 24UL * 60UL * 60UL * 1000UL; // spaetestens dann aufgeben
static const unsigned long SUMUP_LATE_CHECK_INTERVAL_MS    = 4000;  // in den ersten 45 s
static const unsigned long SUMUP_LATE_CHECK_SLOW_MS        = 15000; // danach
static const uint8_t       SUMUP_LATE_MIN_OK_CHECKS        = 3;
static const int           SUMUP_LATE_SLOTS                = 3;

// --- SumUp: Wiederholung bei HTTP 422 ("device offline" / Terminal nicht bereit) ---
// Das Terminal wacht oft gerade erst auf; ein zweiter Versuch nach ein paar Sekunden klappt meist.
// Nur wenn danach noch genug Zeit bis zum SumUp-Timeout bleibt.
static const unsigned long SUMUP_START_RETRY_MS            = 8000;
static const unsigned long SUMUP_START_RETRY_MIN_LEFT_MS   = 20000; // Restzeit zum Bezahlen nach dem 2. Versuch

// =================================================================
//  GUTHABEN
// =================================================================
/**
 * @brief Haelt creditCents im gueltigen Bereich und loggt, falls das je noetig war.
 *        Die Obergrenze maxCreditCents gilt nur fuer Bargeld/Gutschrift: der Anteil aus
 *        Kartenzahlungen (cardCreditCents) ist bezahlt und wird nie gekappt.
 *        Nach JEDER Aenderung von creditCents aufrufen.
 */
/** @brief Aktuelle Obergrenze fuer creditCents: maxCreditCents + (nie gekappter) Kartenanteil. */
static long creditCapCents() {
  return (long)maxCreditCents + (long)max(0, cardCreditCents);
}

/**
 * @brief Hoechster Schein (in Cent), der im Mapping einer Impulszahl zugeordnet ist UND ueberhaupt
 *        angenommen werden kann (<= maxCreditCents); 0 = keiner.
 *        Scheine ueber dem max. Guthaben (inkonsistente Altkonfiguration, das Webif lehnt das ab)
 *        zaehlen fuer die Sperre nicht - sonst waere der Scheinpruefer dauerhaft zu.
 *        Meldet einmal (Boot bzw. nach jeder Aenderung von Mapping/Limit), wenn solche Scheine existieren.
 */
static long largestBillCents() {
  int maxEuros    = 0;
  int tooBigEuros = 0; // groesster Schein ueber dem max. Guthaben
  for (size_t i = 1; i < sizeof(billValues) / sizeof(billValues[0]); i++) {
    if ((long)billValues[i] * 100L > (long)maxCreditCents) {
      if (billValues[i] > tooBigEuros) tooBigEuros = billValues[i];
    } else if (billValues[i] > maxEuros) {
      maxEuros = billValues[i];
    }
  }
  static int warnedTooBig    = -1;
  static int warnedMaxCredit = -1;
  if (tooBigEuros != warnedTooBig || maxCreditCents != warnedMaxCredit) {
    if (tooBigEuros > 0) {
      logEventf("WARNUNG: Schein %d EUR ist groesser als das max. Guthaben %s EUR - zaehlt nicht fuer "
                "die Scheinsperre. Schein deaktivieren oder Guthaben erhoehen.",
                tooBigEuros, centsToEurStr(maxCreditCents).c_str());
    }
    warnedTooBig    = tooBigEuros;
    warnedMaxCredit = maxCreditCents;
  }
  return (long)maxEuros * 100L;
}

static bool billCapBlocked = false; // Scheinpruefer wegen der Guthaben-Obergrenze gesperrt

bool billBlockedByCreditCap() {
  return billCapBlocked;
}

void enforceCreditCap() {
  long capCents = creditCapCents();
  if ((long)creditCents > capCents) {
    logEventf("SICHERHEIT: Guthaben (%s EUR) ueberschritt die Obergrenze von %s EUR - wurde gedeckelt!",
         centsToEurStr(creditCents).c_str(), centsToEurStr((int)capCents).c_str());
    creditCents = (int)capCents;
  }
  if (creditCents < 0) creditCents = 0; // Guthaben kann nie negativ sein
  // Herkunft des Guthabens: Karte + Gutschrift koennen nie mehr sein als das Guthaben selbst
  clampCreditOrigins(creditCents, cardCreditCents, manualCreditCents);
}

bool saveCreditToNVS(bool force) {
  // Nur speichern, wenn sich etwas geaendert hat (schont den Flash)
  if (!force && creditCents == lastCreditSavedCents && cashBoxCents == lastCashBoxSavedCents) return true;
  // Merkwert erst nach erfolgreichem Schreiben uebernehmen - sonst gilt ein nicht gesicherter
  // Stand als gesichert und wird nie wiederholt.
  bool creditOk = true, cashOk = true;
  int  creditToSave = creditCents, cashToSave = cashBoxCents;
  preferences.begin(NVS_NAMESPACE, false);
  if (force || creditToSave != lastCreditSavedCents)  creditOk = preferences.putInt("creditCts", creditToSave) > 0;
  if (force || cashToSave != lastCashBoxSavedCents)   cashOk   = preferences.putInt("cashBox",   cashToSave) > 0;
  preferences.end();
  if (creditOk) lastCreditSavedCents  = creditToSave;
  if (cashOk)   lastCashBoxSavedCents = cashToSave;
  if (creditOk && cashOk) {
    logf("NVS: Guthaben %s EUR, Kassenstand %s EUR gesichert.",
         centsToEurStr(creditToSave).c_str(), centsToEurStr(cashToSave).c_str());
  } else {
    logf("NVS: FEHLER - Guthaben/Kassenstand nicht gesichert, neuer Versuch folgt.");
  }
  return creditOk && cashOk;
}

/**
 * @brief Zentrale Stelle fuer jede Guthaben-Erhoehung (Muenze, Schein, Karte,
 *        manuell) - haelt die Obergrenze ein und merkt den Aenderungszeitpunkt.
 */
void addCredit(int amountCents) {
  creditCents += amountCents;
  enforceCreditCap();
  lastCreditChangeTime = millis();
  displayNeedsUpdate   = true;
}

/**
 * @brief Zentrale Stelle fuer jeden Guthaben-Reset auf 0: sichert sofort in
 *        NVS und schreibt den Grund ins Ereignis-Log (nur wenn Guthaben da war).
 */
void resetCredit(const String &reason) {
  if (creditCents != 0) {
    logEventf("Guthaben-Reset (%s): %s EUR -> 0.00 EUR.",
              reason.c_str(), centsToEurStr(creditCents).c_str());
  }
  creditCents = 0;
  cardCreditCents = 0;
  manualCreditCents = 0;
  saveCreditToNVS(true);
  displayNeedsUpdate = true;
}

/** @brief Tageskennung (Jahr*1000 + Tag im Jahr) - eindeutig auch ueber den Jahreswechsel. */
static int acrDayKey(const struct tm& t) { return (t.tm_year + 1900) * 1000 + t.tm_yday; }

/** @brief Tag des letzten Uhrzeit-Resets dauerhaft merken (ueberlebt Neustarts). */
static void acrStoreLastDay(int key) {
  autoCreditResetLastDay = key;
  preferences.begin(NVS_NAMESPACE, false);
  preferences.putInt("acrLastDay", key);
  preferences.end();
}

/**
 * @brief Prueft, ob der taegliche Guthaben-Reset faellig ist, und fuehrt ihn aus,
 *        sobald gerade kein Kauf/keine Zahlung laeuft (sonst verschoben).
 *
 *        Nachhol-Reset: Faellig ist er, sobald die Zielzeit HEUTE erreicht oder vorbei ist und
 *        heute noch kein Reset lief. War der Automat zur Zielzeit aus, am Neustarten oder ohne
 *        Uhrzeit (kein WLAN/NTP), wird der Reset nachgeholt, sobald die Uhrzeit bekannt ist.
 *        Der Tag des letzten Resets steht im NVS ("acrLastDay").
 *        Schutz vor ungewolltem Sofort-Reset: Beim ersten Lauf ohne gespeicherten Tag (Update
 *        auf diese Version) und nach dem Aktivieren/Aendern der Uhrzeit im Webif gilt ein
 *        bereits vergangener Zeitpunkt von heute als erledigt - der erste Reset kommt dann
 *        regulaer am naechsten Tag.
 */
static void checkAutoCreditReset() {
  static bool lastEnabled = false;
  static int  lastHour = -1, lastMinute = -1;
  static bool lastDayLoaded = false;
  static bool firstCall = true;

  if (firstCall) {
    // Einstellungen beim Start sind keine Aenderung im Webif - ein verpasster Reset wird nachgeholt
    firstCall   = false;
    lastEnabled = autoCreditResetEnabled;
    lastHour    = autoCreditResetHour;
    lastMinute  = autoCreditResetMinute;
  }
  bool configChanged = autoCreditResetEnabled != lastEnabled ||
                       autoCreditResetHour != lastHour || autoCreditResetMinute != lastMinute;
  if (!autoCreditResetEnabled) {
    lastEnabled = false;
    autoCreditResetPending = false;
    return;
  }
  if (millis() - lastAutoCreditResetCheck < 5000) return; // alle 5 Sekunden reicht
  lastAutoCreditResetCheck = millis();

  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 0)) return; // Uhrzeit noch nicht synchronisiert -> spaeter nachholen

  int today   = acrDayKey(timeinfo);
  int nowMin  = timeinfo.tm_hour * 60 + timeinfo.tm_min;
  int dueMin  = autoCreditResetHour * 60 + autoCreditResetMinute;
  bool duePassed = nowMin >= dueMin;

  if (!lastDayLoaded) {
    lastDayLoaded = true;
    preferences.begin(NVS_NAMESPACE, true);
    autoCreditResetLastDay = preferences.getInt("acrLastDay", -1);
    preferences.end();
    if (autoCreditResetLastDay < 0) {
      // Noch nie gespeichert (Update auf diese Version): heutigen, schon vergangenen Termin nicht nachholen
      if (duePassed) acrStoreLastDay(today);
    }
  }
  if (configChanged) {
    // Im Webif aktiviert oder Uhrzeit geaendert: heute schon vergangene Zielzeit nicht sofort ausloesen
    if (duePassed && autoCreditResetLastDay != today && !autoCreditResetPending) acrStoreLastDay(today);
    lastEnabled = autoCreditResetEnabled;
    lastHour    = autoCreditResetHour;
    lastMinute  = autoCreditResetMinute;
  }

  if (!autoCreditResetPending && duePassed && autoCreditResetLastDay != today) {
    autoCreditResetPending = true;
    logEventf("Automatischer Guthaben-Reset: Zielzeit %02d:%02d erreicht%s, warte auf freien Moment.",
              autoCreditResetHour, autoCreditResetMinute,
              nowMin > dueMin + 1 ? " (nachgeholt)" : "");
  }

  if (autoCreditResetPending) {
    bool busy = dispenseJob.active || isSumUpTransactionActive ||
                currentSystemState != CurrentSystemState::IDLE;
    if (!busy) {
      resetCredit("Uhrzeit-Reset");
      acrStoreLastDay(today);
      autoCreditResetPending = false;
    }
  }
}

/**
 * @brief Setzt das Guthaben zurueck, wenn der Automat laenger als
 *        idleCreditResetMinutes unbenutzt war (unabhaengig von Uhrzeit/NTP).
 */
static void checkIdleCreditReset() {
  if (!idleCreditResetEnabled) return;
  if (creditCents <= 0) return; // nichts zurueckzusetzen

  // Gleicher Schutz wie beim Uhrzeit-Reset: nie mitten in einem Kauf/einer
  // Zahlung eingreifen (Geld-Pfad, defense-in-depth).
  if (dispenseJob.active || isSumUpTransactionActive ||
      currentSystemState != CurrentSystemState::IDLE) return;

  unsigned long idleMs = (unsigned long)idleCreditResetMinutes * 60000UL;
  if (millis() - lastUserInteractionTime >= idleMs) {
    resetCredit(String(idleCreditResetMinutes) + " min Inaktivitaet");
  }
}

/**
 * @brief Prueft periodisch, ob das Guthaben die Telegram-Warnschwelle ueberschreitet
 *        (unabhaengig davon, wodurch sich der Wert veraendert hat).
 */
static void checkCreditWarnThreshold() {
  if (!telegramNotifyCreditThreshold) return;

  if (creditCents > creditWarnThresholdCents) {
    if (!creditWarnSent) {
      sendTelegramMessage(trf(T_CREDIT_WARN, centsToEurStr(creditWarnThresholdCents).c_str(), centsToEurStr(creditCents).c_str()));
      creditWarnSent = true;
      logEvent("Telegram: Guthaben-Warnschwelle ueberschritten, Nachricht gesendet.");
    }
  } else {
    creditWarnSent = false; // Wieder unter der Schwelle -> naechstes Ueberschreiten erneut melden
  }
}

/**
 * @brief Guthaben und Kassenstand sichern, automatische Resets und Telegram-Warnschwelle pruefen.
 *        In jedem loop()-Durchlauf aufrufen.
 *        Gesichert wird spaetestens NVS_SAVE_DELAY nach der ERSTEN ungesicherten Aenderung (feste
 *        Frist, kein gleitender Timer: weitere Muenzen verschieben das Sichern nicht). Mehrere
 *        Muenzen kurz hintereinander landen so in einem Schreibvorgang. Scheine sichern sofort.
 */
void processCreditHousekeeping() {
  bool unsaved = (creditCents != lastCreditSavedCents || cashBoxCents != lastCashBoxSavedCents);
  if (!unsaved) {
    creditSavePending = false;
  } else if (!creditSavePending) {
    creditSavePending = true;
    creditSaveDueFrom = millis();
  } else if (millis() - creditSaveDueFrom >= NVS_SAVE_DELAY) {
    if (saveCreditToNVS()) creditSavePending = false;
    else                   creditSaveDueFrom = millis(); // Fehler: in NVS_SAVE_DELAY erneut versuchen
  }
  checkAutoCreditReset();
  checkIdleCreditReset();
  checkCreditWarnThreshold();
}

// =================================================================
//  MUENZ- UND SCHEINPRUEFER
// =================================================================
/**
 * @brief ISR für den Münzprüfer — zählt Impulse.
 */
static void IRAM_ATTR coinAcceptorISR() {
  unsigned long now = millis();
  // Nur zaehlen, wenn der letzte Puls mind. 20ms her ist (filtert Prellen bei FAST-Einstellung)
  if (now - lastCoinPulseTime > 20) { 
    coinPulseCount++;
    lastCoinPulseTime = now;
  }
}

/**
 * @brief ISR für den Scheinprüfer — zählt Impulse mit Entprellung.
 */
static void IRAM_ATTR billAcceptorISR() {
  unsigned long currentMillis = millis();
  // Impulse in den ersten Sekunden nach dem Start ignorieren. Als Flag statt "millis() < 5000":
  // sonst wuerden nach dem millis()-Ueberlauf (alle 49,7 Tage) 5 s lang Scheine verschluckt.
  if (!billStartupWindowOver) {
    if (currentMillis < STARTUP_IGNORE_BILL_TIME) return;
    billStartupWindowOver = true;
  }

  // Einzelne Stoerflanke direkt beim Relais-Schalten (Zeitstempel wird vor UND nach dem Schalten
  // gesetzt, siehe controlSlotRelay). Entprell-Zeit nicht beruehren, damit die Flanke keinen
  // echten Impuls danach verschluckt.
  if (currentMillis - lastRelayChangeTime < RELAY_NOISE_IGNORE_MS) return;

  if (currentMillis - lastBillDebounceEdgeTime > BILL_ISR_DEBOUNCE_MS) {
    billAcceptorPulseCount++;
    lastBillPulseEdgeTime = currentMillis;
    lastBillDebounceEdgeTime = currentMillis;
  }
}

void paymentInitInputs() {
  pinMode(BILL_INHIBIT_PIN, OUTPUT);
  digitalWrite(BILL_INHIBIT_PIN, HIGH); // Scheinpruefer gesperrt bis Ende Setup
  pinMode(COIN_ACCEPTOR_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(COIN_ACCEPTOR_PIN), coinAcceptorISR, RISING);
  pinMode(BILL_ACCEPTOR_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BILL_ACCEPTOR_PIN), billAcceptorISR, RISING);
}

// =================================================================
//  VERKAUFSLOG (persistent auf LittleFS)
//  Frueher als 1,6-KB-Blob im NVS: belegte ~52 der ~500 NVS-Eintraege, wurde bei jedem
//  Verkauf neu geschrieben (kurzzeitig doppelter Platzbedarf) und beim Start nie geladen.
// =================================================================
static const char*    SALE_LOG_FILE_TMP = "/salelog.tmp";
static const uint32_t SALE_LOG_MAGIC    = 0x31474C53; // "SLG1"

struct SaleLogFileHeader {
  uint32_t magic;
  int32_t  count;
  int32_t  next;
};

static bool saleLogIndicesValid(int count, int next) {
  return count >= 0 && count <= SALE_LOG_SIZE && next >= 0 && next < SALE_LOG_SIZE;
}

/**
 * @brief Schreibt den Verkaufslog nach LittleFS (erst Temp-Datei, dann umbenennen —
 *        ein Stromausfall mitten im Schreiben zerstoert so nicht den alten Stand).
 */
static void saveSaleLogFile() {
  SaleLogFileHeader header = { SALE_LOG_MAGIC, saleLogCount, saleLogNext };
  File f = LittleFS.open(SALE_LOG_FILE_TMP, "w");
  if (!f) {
    logMessage("Verkaufslog: Datei konnte nicht geoeffnet werden.");
    return;
  }
  size_t written  = f.write((const uint8_t*)&header, sizeof(header));
  written        += f.write((const uint8_t*)saleLog, sizeof(saleLog));
  f.close();

  if (written != sizeof(header) + sizeof(saleLog)) {
    LittleFS.remove(SALE_LOG_FILE_TMP);
    logMessage("Verkaufslog: Schreibfehler (LittleFS voll?).");
    return;
  }
  if (!LittleFS.rename(SALE_LOG_FILE_TMP, SALE_LOG_FILE)) {
    LittleFS.remove(SALE_LOG_FILE); // Fallback, falls rename kein Ueberschreiben unterstuetzt
    LittleFS.rename(SALE_LOG_FILE_TMP, SALE_LOG_FILE);
  }
}

/**
 * @brief Laedt den Verkaufslog beim Start von LittleFS und verschiebt einen alten
 *        NVS-Blob (<= V1.5.3) dorthin. Erwartet eine offene preferences-Session.
 */
void loadSaleLog() {
  bool loaded = false;

  File f = LittleFS.open(SALE_LOG_FILE, "r");
  if (f) {
    SaleLogFileHeader header;
    if (f.size() == sizeof(header) + sizeof(saleLog) &&
        f.read((uint8_t*)&header, sizeof(header)) == sizeof(header) &&
        header.magic == SALE_LOG_MAGIC && saleLogIndicesValid(header.count, header.next) &&
        f.read((uint8_t*)saleLog, sizeof(saleLog)) == sizeof(saleLog)) {
      saleLogCount = header.count;
      saleLogNext  = header.next;
      loaded = true;
    }
    f.close();
  }

  if (preferences.isKey("saleLogData")) {
    int legacyCount = preferences.getInt("saleLogCount", 0);
    int legacyNext  = preferences.getInt("saleLogNext", 0);
    if (!loaded && preferences.getBytesLength("saleLogData") == sizeof(saleLog) &&
        saleLogIndicesValid(legacyCount, legacyNext)) {
      preferences.getBytes("saleLogData", saleLog, sizeof(saleLog));
      saleLogCount = legacyCount;
      saleLogNext  = legacyNext;
      loaded = true;
      saveSaleLogFile();
    }
    preferences.remove("saleLogData");
    preferences.remove("saleLogCount");
    preferences.remove("saleLogNext");
    logEvent("Verkaufslog: von NVS nach LittleFS verschoben, NVS-Speicher freigegeben.");
  }

  if (!loaded) {
    saleLogCount = 0;
    saleLogNext  = 0;
    return;
  }
  // Einzelne Eintraege absichern (Datei koennte von einer anderen Firmware-Version stammen)
  for (int i = 0; i < SALE_LOG_SIZE; i++) {
    saleLog[i].time[sizeof(saleLog[i].time) - 1] = '\0';
    if ((int)saleLog[i].method < (int)PaymentMethod::CASH || (int)saleLog[i].method > (int)PaymentMethod::MANUAL) {
      saleLog[i].method = PaymentMethod::CASH;
    }
  }
  logf("Verkaufslog: %d Eintraege geladen.", saleLogCount);
}

/**
 * @brief Fuegt einen Verkaufseintrag in den Ringpuffer ein und speichert ihn auf LittleFS.
 *        Aeltere Eintraege werden bei vollem Puffer (max. SALE_LOG_SIZE) ueberschrieben.
 */
/**
 * @brief Schreibt nur einen Eintrag und den Kopf an ihre feste Stelle in der Datei, statt die
 *        ganze Datei (1,6 KB) neu zu schreiben und umzubenennen. LittleFS uebernimmt Aenderungen
 *        erst beim Schliessen - bei Stromausfall bleibt der alte Stand erhalten.
 *        Fehlt die Datei oder hat sie die falsche Groesse, wird sie komplett neu geschrieben.
 */
static void writeSaleLogEntry(int index) {
  File f = LittleFS.open(SALE_LOG_FILE, "r+");
  if (!f || f.size() != sizeof(SaleLogFileHeader) + sizeof(saleLog)) {
    if (f) f.close();
    saveSaleLogFile();
    return;
  }
  SaleLogFileHeader header = { SALE_LOG_MAGIC, saleLogCount, saleLogNext };
  bool ok = f.seek(sizeof(header) + (size_t)index * sizeof(SaleLogEntry)) &&
            f.write((const uint8_t*)&saleLog[index], sizeof(SaleLogEntry)) == sizeof(SaleLogEntry) &&
            f.seek(0) &&
            f.write((const uint8_t*)&header, sizeof(header)) == sizeof(header);
  f.close();
  if (!ok) {
    logMessage("Verkaufslog: Teil-Schreiben fehlgeschlagen, schreibe Datei neu.");
    saveSaleLogFile();
  }
}

static void addSaleLogEntry(int slot, int priceCents, PaymentMethod method) {
  int index = saleLogNext;
  SaleLogEntry& e = saleLog[saleLogNext];
  e.slot       = slot;
  e.priceCents = priceCents;
  e.method     = method;
  formatLogTimestamp(e.time, sizeof(e.time));

  saleLogNext = (saleLogNext + 1) % SALE_LOG_SIZE;
  if (saleLogCount < SALE_LOG_SIZE) saleLogCount++;
  writeSaleLogEntry(index);
}

void clearSaleLog() {
  saleLogCount = 0;
  saleLogNext  = 0;
  LittleFS.remove(SALE_LOG_FILE);
}

/**
 * @brief Plant einen Ausgabe-Job für ein bestimmtes Fach.
 */
void scheduleDispense(int slotToDispense, PaymentMethod method) {
  if (slotToDispense < 0 || slotToDispense >= activeSlots) {
    logf("Ausgabe: FEHLER - ungueltiges Fach %d (aktive Faecher: %d).", slotToDispense + 1, activeSlots);
    return;
  }
  if (isCashSlot(slotToDispense)) {
    logEventf("Ausgabe: Fach %d ist das Geldfach - Ausgabe verweigert.", slotToDispense + 1);
    return;
  }
  if (dispenseJob.active) {
    logMessage("Ausgabe: Es laeuft bereits eine Ausgabe - Anfrage ignoriert.");
    return;
  }
  if (relayFaultActive()) {
    // Ein Relais liess sich nicht ausschalten - erst wieder verkaufen, wenn das behoben ist
    logMessage("Ausgabe: Relais-Fehler aktiv - Kauf abgelehnt.");
    displayFaultMessage();
    return;
  }
  if (!checkRelayBoardOnline(slotToDispense)) {
    displayFaultMessage();
    return;
  }

  // Laufende Relais-Sequenzen/-Tests abbrechen: Der Kauf hat Vorrang, sonst koennte die
  // Sequenz das Relais wieder abschalten und die Ausgabe abwuergen (Ware fest, Geld abgebucht).
  relayAbortTests();

  dispenseJob.active         = true;
  dispenseJob.slot           = slotToDispense;
  dispenseJob.startTime      = millis();
  dispenseJob.relayActivated = false;
  dispenseJob.relayReleased  = false;
  dispenseJob.method         = method;
  // Preis-Snapshot beim Einplanen: Karte = Preis beim Zahlungsstart (die Terminal-Wartezeit kann
  // bis zu 80 s dauern), Bargeld = Preis, gegen den das Guthaben gerade geprueft wurde.
  // Ein danach im Webif geaenderter Preis veraendert diesen Verkauf nicht mehr.
  bool isCardBased = (method == PaymentMethod::SUMUP || method == PaymentMethod::MIXED);
  dispenseJob.priceCents     = (method == PaymentMethod::PICKUP) ? 0
                             : (isCardBased ? pendingSumUpPriceCents : slotPriceCents[slotToDispense]);

  logf("Ausgabe: Fach %d eingeplant.", slotToDispense + 1);
  // Eine noch laufende Fehleranzeige beenden - der Ausgabe-Screen hat Vorrang
  errorDisplayActive = false;
  lastDrawnMode      = DrawnMode::NONE;
  currentSystemState = CurrentSystemState::DISPENSING;
  displayNeedsUpdate = true;
}

/**
 * @brief Verwaltet den aktiven Ausgabe-Job vom Relais-AN bis zum Relais-AUS.
 */
void processDispenseJob() {
  if (!dispenseJob.active) return;

  unsigned long currentTime = millis();
  if (currentSystemState != CurrentSystemState::DISPENSING &&
      currentSystemState != CurrentSystemState::OTA_UPDATE) {
    currentSystemState = CurrentSystemState::USER_INTERACTION;
  }

  // --- Schritt 1: Relais aktivieren und Bezahlung verbuchen ---
  if (!dispenseJob.relayActivated) {
    // Scheinpruefer sofort sperren; solange die Ausgabe laeuft, haelt processBillAcceptorPulses()
    // die Sperre (frueher dort jede Runde wieder freigegeben).
    digitalWrite(BILL_INHIBIT_PIN, HIGH);

    // Laeuft gerade noch eine Schein-Impulsfolge, erst deren Ende abwarten (nicht blockierend,
    // der Job bleibt eingeplant): das Stoerfenster beim Relais-Schalten (RELAY_NOISE_IGNORE_MS)
    // koennte sonst einen echten Impuls verschlucken -> falscher Scheinwert. Hoechstens
    // DISPENSE_BILL_WAIT_MAX_MS ab dem Einplanen, danach wird trotzdem ausgegeben.
    noInterrupts();
    unsigned long billPulses = billAcceptorPulseCount;
    unsigned long billEdge   = lastBillPulseEdgeTime;
    interrupts();
    bool billGroupRunning = billPulses > 0 || (millis() - billEdge <= BILL_GROUP_PROCESSING_TIMEOUT_MS);
    if (billGroupRunning) {
      if (currentTime - dispenseJob.startTime < DISPENSE_BILL_WAIT_MAX_MS) return;
      logMessage("Ausgabe: Schein-Impulse laufen noch - Wartezeit abgelaufen, Ausgabe startet trotzdem.");
    }

    if (!controlSlotRelay(dispenseJob.slot, true)) {
      logf("Ausgabe: FEHLER - Relais Fach %d liess sich nicht einschalten, Kauf abgebrochen.", dispenseJob.slot + 1);
      dispenseJob.active = false; // zuerst: waehrend einer Ausgabe werden Fehlermeldungen unterdrueckt
      resetDisplayToDefault();
      displayFaultMessage();
      return;
    }

    bool isPickup = (dispenseJob.method == PaymentMethod::PICKUP);
    // Preis-Snapshot aus scheduleDispense() (siehe dort)
    int saleCents = isPickup ? 0 : dispenseJob.priceCents;

    // Zahlungsart aus der Herkunft des Guthabens bestimmen (nicht aus dem Weg, auf dem die
    // Ausgabe ausgeloest wurde). Verbrauchsreihenfolge: Karte, dann Gutschrift, dann Bargeld.
    // So bleibt eine Kartenzahlung auch dann "Karte", wenn das Fach danach neu gewaehlt wurde.
    // Den Kassenstand beruehrt der Verkauf nicht - der zaehlt das eingeworfene Bargeld.
    PaymentMethod saleMethod = dispenseJob.method;
    if (!isPickup) {
      SaleSplit split = splitSalePayment(saleCents, cardCreditCents, manualCreditCents); // logic.h
      cardCreditCents   -= split.cardCents;
      manualCreditCents -= split.manualCents;
      saleMethod = split.method;
      // Guthaben abziehen (Abholfächer sind kostenlos)
      creditCents -= saleCents;
      enforceCreditCap();
      totalRevenueCents += saleCents;
    }

    // Slot als leer markieren + Statistik
    slotAvailable[dispenseJob.slot] = false;
    slotSalesCount[dispenseJob.slot]++;
    if (isPickup) {
      slotPinCode[dispenseJob.slot][0] = '\0'; // Einmal-Code verbraucht
    }
    logf("Ausgabe abgeschlossen fuer Fach %d (%s). Guthaben: %s EUR. Gesamtumsatz: %s EUR",
         dispenseJob.slot + 1,
         isPickup ? "Abholung" : "Verkauf",
         centsToEurStr(creditCents).c_str(),
         centsToEurStr(totalRevenueCents).c_str());

    // Fachdaten (leer, Verkaufszaehler, verbrauchter Code) als Block, Guthaben/Umsatz einzeln
    saveSlotData();
    if (!isPickup) {
      preferences.begin(NVS_NAMESPACE, false);
      preferences.putInt("totalRev",  totalRevenueCents);
      bool creditOk = preferences.putInt("creditCts", creditCents) > 0;
      preferences.end();
      // Nur bei Erfolg als gesichert merken - sonst wiederholt processCreditHousekeeping()
      if (creditOk) lastCreditSavedCents = creditCents;
    }
    logf("NVS: Ausgabe gesichert (%s EUR)", centsToEurStr(creditCents).c_str());

    // Benachrichtigungen
    if (telegramNotifyOnSale) {
      sendTelegramMessage(trf(isPickup ? T_PICKUP : T_SALE, dispenseJob.slot + 1));
    }
    checkOverallStockLevel();
    addSaleLogEntry(dispenseJob.slot, saleCents, saleMethod);

    currentSystemState = CurrentSystemState::DISPENSING;
    playThankYouMelody();

    dispenseJob.relayActivated = true;
    dispenseJob.startTime      = currentTime;
    displayNeedsUpdate         = true;
  }

  // --- Schritt 2: Relais nach der Relaiszeit aus (Schloss/Motor) ---
  if (dispenseJob.relayActivated && !dispenseJob.relayReleased &&
      (currentTime - dispenseJob.startTime >= DISPENSE_RELAY_ON_TIME)) {
    logf("Ausgabe: Zeit abgelaufen, Relais Fach %d aus.", dispenseJob.slot + 1);
    controlSlotRelay(dispenseJob.slot, false);
    dispenseJob.relayReleased = true;
  }

  // --- Schritt 3: Ausgabe-Anzeige nach der Anzeigedauer beenden ---
  if (dispenseJob.relayReleased && (currentTime - dispenseJob.startTime >= dispenseShowTimeMs())) {
    dispenseJob.active = false;
    resetDisplayToDefault(); // Scheinpruefer gibt processBillAcceptorPulses() wieder frei
  }
}

/**
 * @brief Nach einem Geldeinwurf: Bedienzeit merken und in den Bedienmodus wechseln - aber nie
 *        waehrend Kartenzahlung, Update oder Ausgabe (deren Ablauf/Display haengt am Zustand).
 *        Geld wird seit V1.6.2 auch dann verbucht (frueher liefen die Impulse auf und ergaben
 *        danach eine ungueltige Summe -> Geld weg).
 */
static void noteCashInserted() {
  lastUserInteractionTime = millis();
  if (isSumUpTransactionActive || otaUpdateInProgress || dispenseJob.active ||
      currentSystemState == CurrentSystemState::SUMUP_PENDING ||
      currentSystemState == CurrentSystemState::OTA_UPDATE ||
      currentSystemState == CurrentSystemState::DISPENSING) return;
  currentSystemState = CurrentSystemState::USER_INTERACTION;
}

/**
 * @brief Verarbeitet Münzpulse nach einem Debounce-Delay. Laeuft in jedem loop()-Durchlauf,
 *        auch waehrend Kartenzahlung und Update.
 */
void processAcceptedCoin() {
  if (!coinAcceptorEnabled) { coinPulseCount = 0; return; }
  if (coinPulseCount > 0 && (millis() - lastCoinPulseTime > COIN_PROCESSING_DELAY)) {
    int pulsesToProcess;

    noInterrupts();
    pulsesToProcess = coinPulseCount;
    coinPulseCount  = 0;
    interrupts();

    logf("Muenzpruefer: %d Impulse erkannt.", pulsesToProcess);

    if (pulsesToProcess > 0 && pulsesToProcess < (int)(sizeof(pulseValues) / sizeof(pulseValues[0]))) {
      int coinValueCents = pulseValues[pulsesToProcess];
      if (coinValueCents > 0) {
        addCredit(coinValueCents);
        cashBoxCents += coinValueCents; // Kassenstand = tatsaechlich eingeworfenes Bargeld
        logf("Muenze: +%s EUR, Guthaben %s EUR.", centsToEurStr(coinValueCents).c_str(), centsToEurStr(creditCents).c_str());
        noteCashInserted();
        startBeep(1200, 40);
        // Sichern: spaetestens NVS_SAVE_DELAY nach der ersten Muenze (processCreditHousekeeping)
      } else {
        logf("Muenzpruefer: %d Impulse sind keinem Wert zugeordnet.", pulsesToProcess);
      }
    } else {
      logf("Muenzpruefer: %d Impulse ungueltig.", pulsesToProcess);
    }
  }
}

/**
 * @brief Verarbeitet Scheinpulse nach Gruppen-Timeout und steuert die Scheinpruefer-Sperre.
 *        Laeuft in jedem loop()-Durchlauf, auch waehrend Kartenzahlung und Update.
 *        Stoerflanken beim Relais-Schalten filtert bereits der ISR (RELAY_NOISE_IGNORE_MS).
 */
void processBillAcceptorPulses() {
  if (!billAcceptorEnabled) {
    billAcceptorPulseCount = 0;
    if (billCapBlocked) { billCapBlocked = false; displayNeedsUpdate = true; } // kein Hinweis ohne Scheinpruefer
    digitalWrite(BILL_INHIBIT_PIN, HIGH);
    return;
  }

  if (billAcceptorPulseCount > 0 && (millis() - lastBillPulseEdgeTime > BILL_GROUP_PROCESSING_TIMEOUT_MS)) {
    int pulsesToProcess;
    noInterrupts();
    pulsesToProcess        = billAcceptorPulseCount;
    billAcceptorPulseCount = 0;
    interrupts();

    logf("Scheinpruefer: %d Impulse erkannt.", pulsesToProcess);

    if (pulsesToProcess > 0 && pulsesToProcess < (int)(sizeof(billValues) / sizeof(billValues[0]))) {
      int billValueEuros = billValues[pulsesToProcess];
      if (billValueEuros > 0) {
        addCredit(billValueEuros * 100);
        cashBoxCents += billValueEuros * 100; // Kassenstand = tatsaechlich eingeworfenes Bargeld
        logf("Schein: +%d EUR, Guthaben %s EUR.", billValueEuros, centsToEurStr(creditCents).c_str());
        noteCashInserted();
        startBeep(1000, 150);
        saveCreditToNVS(); // Scheine sofort sichern (hoher Betrag, seltener Einwurf)
      } else {
        logf("Scheinpruefer: %d Impulse sind keinem Wert zugeordnet.", pulsesToProcess);
      }
    } else {
      logf("Scheinpruefer: %d Impulse ungueltig.", pulsesToProcess);
    }
  }

  // Scheinpruefer sperren, solange ein Schein gezaehlt wird, eine Kartenzahlung, ein Update, eine
  // Ausgabe oder ein Relais-Test laeuft oder das Service-Menue offen ist. Ein schon angenommener Schein wird trotzdem fertig
  // gezaehlt und verbucht.
  // Zusaetzlich: solange schon der groesste angenommene Schein die Guthaben-Obergrenze
  // ueberschreiten wuerde (sonst wird er eingezogen und das Guthaben gekappt -> Geld weg).
  // Gleiche Grenze wie enforceCreditCap(): der Kartenanteil zaehlt nicht gegen das Limit.
  long billCents = largestBillCents();
  bool capBlocked = billCents > 0 && (long)creditCents + billCents > creditCapCents();
  if (capBlocked != billCapBlocked) {
    billCapBlocked = capBlocked;
    if (capBlocked) {
      logf("Scheinpruefer: gesperrt - Guthaben %s EUR + %ld EUR-Schein > max. %s EUR.",
           centsToEurStr(creditCents).c_str(), billCents / 100L, centsToEurStr(maxCreditCents).c_str());
    } else {
      logMessage("Scheinpruefer: Sperre wegen Guthaben-Obergrenze aufgehoben.");
    }
    displayNeedsUpdate = true; // Hinweis am Display ein-/ausblenden
  }

  bool lockBill = billAcceptorPulseCount > 0 || isSumUpTransactionActive || otaUpdateInProgress ||
                  currentSystemState == CurrentSystemState::OTA_UPDATE ||
                  dispenseJob.active || relayTestsActive() || capBlocked || serviceMenuActive();
  digitalWrite(BILL_INHIBIT_PIN, lockBill ? HIGH : LOW);
}

// =================================================================
//  SUMUP-KARTENZAHLUNG
//  Alle SumUp-Aufrufe laufen im Netzwerk-Task (network.cpp). Hier wird nur ein Auftrag abgegeben
//  und das Ergebnis in einem spaeteren loop()-Durchlauf abgeholt - Tasten, Display und Webif
//  bleiben waehrend der Zahlung bedienbar.
//
//  Ablauf:  STARTING (Checkout anlegen) -> WAITING (Status alle 2 s) -> Ausgabe
//           Taste * oder Timeout -> CANCELLING (Terminal abbrechen + letzter Statusblick)
//           -> danach Nachkontrolle (verspaetete Zahlung wird Guthaben)
//           Start fehlgeschlagen -> ebenfalls CANCELLING (das Terminal koennte den Betrag trotzdem zeigen)
//
//  Die laufende Zahlung und die Nachkontrollen stehen zusaetzlich im NVS: nach einem Neustart
//  (Absturz, Stromausfall) werden sie weiter nachkontrolliert, sobald WLAN da ist.
// =================================================================
enum class SumUpPhase : uint8_t { IDLE, STARTING, WAITING, CANCELLING };
// ORPHAN_*: Auftraege einer Zahlung, die wegen eines haengenden Netzwerk-Tasks schon abgebrochen wurde
enum class SumUpJob   : uint8_t { NONE, START, POLL, CANCEL, LATE, ORPHAN_START, ORPHAN_CANCEL };

static SumUpPhase sumUpPhase          = SumUpPhase::IDLE;
static SumUpJob   sumUpJobInFlight    = SumUpJob::NONE;
static bool       sumUpAbortRequested = false; // * waehrend STARTING gedrueckt
static bool       sumUpStartRetried   = false; // 2. Start-Versuch nach HTTP 422 schon verbraucht
static bool       sumUpRetryWaiting   = false; // wartet auf den 2. Start-Versuch
static unsigned long sumUpRetryStart  = 0;     // ... seit diesem Zeitpunkt (millis)
static StrId      sumUpAbortLine1     = S_PAYMENT;
static StrId      sumUpAbortLine2     = S_CANCELLED;
static int        sumUpOrphanAmountCents = 0;  // Betrag eines abgebrochenen, noch laufenden START-Auftrags

// --- Nachkontrolle: bis zu SUMUP_LATE_SLOTS abgebrochene Zahlungen gleichzeitig ---
struct SumUpLateCheck {
  bool          active;
  char          txId[64];
  int           amountCents;
  unsigned long start;
  unsigned long lastCheck;
  unsigned long windowMs;
  uint8_t       okChecks;  // von SumUp beantwortete Abfragen (seit dem letzten WLAN-Ausfall)
};
static SumUpLateCheck sumUpLate[SUMUP_LATE_SLOTS];
static int  sumUpLateJobIndex = -1;     // Eintrag des laufenden LATE-Auftrags
static char sumUpLateJobTxId[64] = "";  // ... und dessen ID (der Eintrag koennte inzwischen ersetzt sein)

// --- Im NVS gemerkte Zahlungen ---
// "suOpen": laufende Zahlung (vom angelegten Checkout bis zum Ergebnis)
// "suLate": Liste der Nachkontrollen
// Geschrieben wird nur bei Start/Ende einer Kartenzahlung bzw. Nachkontrolle (schont den Flash).
static const char*    SUMUP_NVS_OPEN  = "suOpen";
static const char*    SUMUP_NVS_LATE  = "suLate";
static const char*    SUMUP_NVS_CRED  = "suCred"; // Gutschrift-Journal (siehe sumUpCreditJournalBegin)
static const uint32_t SUMUP_NVS_MAGIC = 0x31505553; // "SUP1"

struct SumUpOpenRecord {
  uint32_t magic;
  char     txId[64];
  int32_t  amountCents;  // an SumUp geschickter Betrag
  int32_t  priceCents;   // Fachpreis beim Start
  int16_t  slot;         // Fach beim Start (0-basiert)
  uint8_t  mixed;        // beim Start war schon Guthaben da
  uint8_t  reserved;
};
struct SumUpLateRecord {
  char    txId[64];      // "" = frei
  int32_t amountCents;
};
struct SumUpLateFile {
  uint32_t        magic;
  SumUpLateRecord entries[SUMUP_LATE_SLOTS];
};
// Gutschrift-Journal: steht im NVS, solange eine bezahlte Kartenzahlung gutgeschrieben wird.
// Nach einem Neustart: Guthaben im NVS == beforeCents -> Gutschrift fehlt noch -> afterCents
// uebernehmen; sonst ist sie schon gesichert. Zahlungen mit dieser ID werden nie nochmal
// nachkontrolliert (kein doppeltes Guthaben).
struct SumUpCreditJournal {
  uint32_t magic;
  char     txId[64];
  int32_t  beforeCents;  // Guthaben im NVS vor der Gutschrift (lastCreditSavedCents)
  int32_t  afterCents;   // Guthaben (RAM) nach der Gutschrift
};
static bool          sumUpJournalPending   = false; // Journal noch im NVS (Loeschen steht aus)
static bool          sumUpJournalErrLogged = false; // Loesch-Fehler nur einmal ins Ereignis-Log
static unsigned long sumUpJournalLastRetry = 0;
static bool          sumUpLateNvsOk        = true;  // letzte Nachkontroll-Liste im NVS gesichert
static unsigned long sumUpLateLastRetry    = 0;

static void sumUpEndTransaction() {
  sumUpPhase               = SumUpPhase::IDLE;
  sumUpAbortRequested      = false;
  sumUpStartRetried        = false;
  sumUpRetryWaiting        = false;
  isSumUpTransactionActive = false;
  currentSumUpTxId         = "";
}

static bool sumUpSubmit(SumUpOp op, SumUpJob job, int amountCents, const String &txId) {
  if (!netSumUpSubmit(op, amountCents, txId)) return false;
  sumUpJobInFlight = job;
  return true;
}

/** @brief Laufende Zahlung im NVS merken (Checkout ist angelegt, das Terminal zeigt den Betrag). */
static void sumUpPersistOpen() {
  SumUpOpenRecord rec = {};
  rec.magic       = SUMUP_NVS_MAGIC;
  strlcpy(rec.txId, currentSumUpTxId.c_str(), sizeof(rec.txId));
  rec.amountCents = pendingSumUpAmountCents;
  rec.priceCents  = pendingSumUpPriceCents;
  rec.slot        = (int16_t)pendingSumUpSlot;
  rec.mixed       = pendingSumUpWasMixed ? 1 : 0;
  preferences.begin(NVS_NAMESPACE, false);
  bool ok = preferences.putBytes(SUMUP_NVS_OPEN, &rec, sizeof(rec)) > 0;
  preferences.end();
  if (!ok) logEvent("SumUp: Offene Zahlung konnte nicht im NVS gemerkt werden (nur im RAM).");
}

/**
 * @brief Laufende Zahlung im NVS vergessen. Erst aufrufen, wenn das Ergebnis gesichert ist
 *        (Guthaben gespeichert bzw. Nachkontrolle gemerkt) - sonst ginge bei einem Neustart
 *        genau dazwischen die Zahlung verloren.
 */
static void sumUpClearOpen() {
  preferences.begin(NVS_NAMESPACE, false);
  if (preferences.isKey(SUMUP_NVS_OPEN) && !preferences.remove(SUMUP_NVS_OPEN)) {
    logEvent("SumUp: FEHLER - gemerkte Zahlung konnte nicht aus dem NVS geloescht werden.");
  }
  preferences.end();
}

/** @brief Liste der Nachkontrollen im NVS aktualisieren (keine mehr -> Eintrag loeschen). */
static void sumUpPersistLate() {
  SumUpLateFile file = {};
  file.magic = SUMUP_NVS_MAGIC;
  bool any = false;
  for (int i = 0; i < SUMUP_LATE_SLOTS; i++) {
    if (!sumUpLate[i].active) continue;
    strlcpy(file.entries[i].txId, sumUpLate[i].txId, sizeof(file.entries[i].txId));
    file.entries[i].amountCents = sumUpLate[i].amountCents;
    any = true;
  }
  preferences.begin(NVS_NAMESPACE, false);
  bool ok = true;
  if (any)                                    ok = preferences.putBytes(SUMUP_NVS_LATE, &file, sizeof(file)) > 0;
  else if (preferences.isKey(SUMUP_NVS_LATE)) ok = preferences.remove(SUMUP_NVS_LATE);
  preferences.end();
  sumUpLateNvsOk     = ok;
  sumUpLateLastRetry = millis();
  if (!ok) logEvent("SumUp: FEHLER - Nachkontrolle konnte nicht im NVS aktualisiert werden.");
}

/**
 * @brief Gutschrift einer bezahlten Kartenzahlung im NVS ankuendigen - VOR addCredit() aufrufen,
 *        afterCents ist das Guthaben nach der Gutschrift.
 * @return false, wenn das Journal nicht geschrieben werden konnte (dann alte Reihenfolge).
 */
static bool sumUpCreditJournalBegin(const char* txId, int afterCents) {
  SumUpCreditJournal j = {};
  j.magic       = SUMUP_NVS_MAGIC;
  strlcpy(j.txId, txId ? txId : "", sizeof(j.txId));
  j.beforeCents = lastCreditSavedCents;
  j.afterCents  = afterCents;
  preferences.begin(NVS_NAMESPACE, false);
  bool ok = preferences.putBytes(SUMUP_NVS_CRED, &j, sizeof(j)) == sizeof(j);
  preferences.end();
  if (!ok) logEvent("SumUp: FEHLER - Gutschrift konnte nicht im NVS vorgemerkt werden.");
  else     sumUpJournalPending = true;
  return ok;
}

/** @brief Journal loeschen - erst wenn das Guthaben gesichert ist. Klappt es nicht: spaeter erneut. */
static void sumUpCreditJournalEnd() {
  sumUpJournalLastRetry = millis();
  preferences.begin(NVS_NAMESPACE, false);
  bool ok = !preferences.isKey(SUMUP_NVS_CRED) || preferences.remove(SUMUP_NVS_CRED);
  if (!ok) ok = preferences.remove(SUMUP_NVS_CRED); // ein zweiter Versuch
  preferences.end();
  if (ok) {
    sumUpJournalPending   = false;
    sumUpJournalErrLogged = false;
  } else if (!sumUpJournalErrLogged) {
    sumUpJournalErrLogged = true;
    logEvent("SumUp: FEHLER - Gutschrift-Vormerkung konnte nicht aus dem NVS geloescht werden (neuer Versuch folgt).");
  }
}

/**
 * @brief Im loop(): Journal loeschen, sobald das Guthaben gesichert ist (nach einem fehlgeschlagenen
 *        Sichern bzw. Loeschen), und eine nicht gesicherte Nachkontroll-Liste erneut schreiben.
 */
static void sumUpRetryNvs(unsigned long now) {
  // Sofort, sobald das Guthaben gesichert ist (sonst koennte ein Kauf das NVS-Guthaben wieder auf den
  // Stand VOR der Gutschrift bringen und ein Neustart die Gutschrift doppelt nachholen). Die 10-s-Pause
  // gilt nur, wenn das Loeschen selbst schon fehlgeschlagen ist.
  if (sumUpJournalPending && creditCents == lastCreditSavedCents &&
      (!sumUpJournalErrLogged || now - sumUpJournalLastRetry >= 10000UL)) {
    sumUpCreditJournalEnd();
  }
  if (!sumUpLateNvsOk && now - sumUpLateLastRetry >= 60000UL) sumUpPersistLate();
}

bool sumUpNvsUnsaved() {
  return sumUpJournalPending || (!sumUpLateNvsOk && sumUpLateCheckPending());
}

/**
 * @brief Nachkontrolle fuer eine Zahlung beginnen (nur RAM - danach sumUpPersistLate()).
 *        Gleiche ID schon vorhanden -> laengeres Fenster gilt. Liste voll -> aelteste verdraengt.
 */
static void sumUpAddLateCheck(const char* txId, int amountCents, unsigned long windowMs) {
  if (!txId || strlen(txId) < 5) return; // ohne ID nicht nachpruefbar
  unsigned long now = millis();
  for (int i = 0; i < SUMUP_LATE_SLOTS; i++) {
    if (sumUpLate[i].active && strcmp(sumUpLate[i].txId, txId) == 0) {
      if (windowMs > sumUpLate[i].windowMs) sumUpLate[i].windowMs = windowMs;
      return;
    }
  }
  int slot = -1;
  for (int i = 0; i < SUMUP_LATE_SLOTS && slot < 0; i++) {
    if (!sumUpLate[i].active) slot = i;
  }
  if (slot < 0) {
    slot = 0;
    for (int i = 1; i < SUMUP_LATE_SLOTS; i++) {
      if (now - sumUpLate[i].start > now - sumUpLate[slot].start) slot = i;
    }
    logEventf("SumUp: Nachkontrolle fuer ID %s (%s EUR) verdraengt (zu viele offene Zahlungen) - bitte im SumUp-Konto pruefen.",
              sumUpLate[slot].txId, centsToEurStr(sumUpLate[slot].amountCents).c_str());
  }
  SumUpLateCheck &c = sumUpLate[slot];
  c.active      = true;
  strlcpy(c.txId, txId, sizeof(c.txId));
  c.amountCents = amountCents;
  c.start       = now;
  c.lastCheck   = now;
  c.windowMs    = windowMs;
  c.okChecks    = 0;
}

static void sumUpRemoveLateCheck(int i) {
  sumUpLate[i].active  = false;
  sumUpLate[i].txId[0] = '\0';
}

bool sumUpLateCheckPending() {
  for (int i = 0; i < SUMUP_LATE_SLOTS; i++) {
    if (sumUpLate[i].active) return true;
  }
  return false;
}

/** @brief Plausibler Kartenbetrag aus dem NVS (Schutz gegen defekte/fremde Daten). */
static bool sumUpAmountPlausible(int32_t cents) {
  return cents >= 100 && cents <= RANGE_MAX_CREDIT_CENTS.hi;
}

void sumUpRestorePending() {
  SumUpOpenRecord    open;
  SumUpLateFile      late;
  SumUpCreditJournal journal;
  bool haveOpen = false, haveLate = false, hadOpenKey = false, haveJournal = false, hadJournalKey = false;

  preferences.begin(NVS_NAMESPACE, false);
  hadJournalKey = preferences.isKey(SUMUP_NVS_CRED);
  if (hadJournalKey && preferences.getBytesLength(SUMUP_NVS_CRED) == sizeof(journal) &&
      preferences.getBytes(SUMUP_NVS_CRED, &journal, sizeof(journal)) == sizeof(journal) &&
      journal.magic == SUMUP_NVS_MAGIC) {
    haveJournal = true;
  }
  hadOpenKey = preferences.isKey(SUMUP_NVS_OPEN);
  if (hadOpenKey && preferences.getBytesLength(SUMUP_NVS_OPEN) == sizeof(open) &&
      preferences.getBytes(SUMUP_NVS_OPEN, &open, sizeof(open)) == sizeof(open) &&
      open.magic == SUMUP_NVS_MAGIC) {
    haveOpen = true;
  }
  if (preferences.isKey(SUMUP_NVS_LATE) && preferences.getBytesLength(SUMUP_NVS_LATE) == sizeof(late) &&
      preferences.getBytes(SUMUP_NVS_LATE, &late, sizeof(late)) == sizeof(late) &&
      late.magic == SUMUP_NVS_MAGIC) {
    haveLate = true;
  }
  preferences.end();

  // Zuerst eine unterbrochene Gutschrift abschliessen (Stromausfall waehrend des Gutschreibens).
  // Diese Zahlung ist damit verbucht -> unten weder offene Zahlung noch Nachkontrolle dafuer.
  bool journalSaved = true;
  if (haveJournal) {
    journal.txId[sizeof(journal.txId) - 1] = '\0';
    int32_t delta = journal.afterCents - journal.beforeCents;
    if (creditCents == journal.beforeCents && journal.beforeCents >= 0 && sumUpAmountPlausible(delta)) {
      cardCreditCents += delta; // Herkunft zuerst: Kartenzahlungen werden nie gekappt
      creditCents      = journal.afterCents;
      enforceCreditCap();
      journalSaved = saveCreditToNVS(true);
      logEventf("SumUp: Unterbrochene Gutschrift nach Neustart nachgeholt (ID %s, %s EUR). Guthaben: %s EUR",
                journal.txId, centsToEurStr(delta).c_str(), centsToEurStr(creditCents).c_str());
    } else {
      logf("SumUp: Gutschrift (ID %s) war bereits gesichert.", journal.txId);
    }
  }
  auto alreadyCredited = [&](const char* txId) {
    return haveJournal && journal.txId[0] != '\0' && strcmp(journal.txId, txId) == 0;
  };

  // Nach einem Neustart ist unbekannt, wie lange es her ist -> langes Fenster
  if (haveLate) {
    for (int i = 0; i < SUMUP_LATE_SLOTS; i++) {
      SumUpLateRecord &e = late.entries[i];
      e.txId[sizeof(e.txId) - 1] = '\0';
      if (e.txId[0] == '\0' || !sumUpAmountPlausible(e.amountCents)) continue;
      if (alreadyCredited(e.txId)) continue; // schon gutgeschrieben
      logEventf("SumUp: Nachkontrolle nach Neustart fortgesetzt (ID %s, %s EUR).",
                e.txId, centsToEurStr(e.amountCents).c_str());
      sumUpAddLateCheck(e.txId, e.amountCents, SUMUP_LATE_CHECK_LONG_WINDOW_MS);
    }
  }
  if (haveOpen) {
    open.txId[sizeof(open.txId) - 1] = '\0';
    if (alreadyCredited(open.txId)) {
      logf("SumUp: Offene Kartenzahlung (ID %s) ist bereits gutgeschrieben.", open.txId);
    } else if (open.txId[0] != '\0' && sumUpAmountPlausible(open.amountCents)) {
      logEventf("SumUp: Beim Start offene Kartenzahlung gefunden (ID %s, %s EUR, Fach %d, Preis %s EUR%s) - "
                "wird nachkontrolliert, bezahlt -> Guthaben.",
                open.txId, centsToEurStr(open.amountCents).c_str(), open.slot + 1,
                centsToEurStr(open.priceCents).c_str(), open.mixed ? ", Bar+Karte" : "");
      sumUpAddLateCheck(open.txId, open.amountCents, SUMUP_LATE_CHECK_LONG_WINDOW_MS);
    }
  }
  // Erst die Nachkontrollen sichern, dann die offene Zahlung loeschen, zuletzt das Journal
  // (nur wenn das Guthaben gesichert ist - sonst beim naechsten Start erneut)
  if (haveOpen || haveLate) sumUpPersistLate();
  if (hadOpenKey) sumUpClearOpen();
  if (hadJournalKey) {
    if (journalSaved) sumUpCreditJournalEnd();
    else              sumUpJournalPending = true; // sumUpRetryNvs() loescht es nach dem Sichern
  }
}

/**
 * @brief Zahlungstaste gedrueckt: prueft Fach und Betrag, zeigt den Kartenzahlungs-Screen und
 *        gibt den Start-Auftrag ab (nicht blockierend).
 */
static void handleSumUpPaymentInitiation() {
  if (dispenseJob.active) {
    // Waehrend der Ausgabe keine Kartenzahlung (sonst Relais bis zum Zahlungsende an)
    logMessage("SumUp: Ausgabe laeuft noch - Kartenzahlung nicht gestartet.");
    return;
  }
  if (!sumupEnabled) {
    logMessage("SumUp: Kartenzahlung ist deaktiviert.");
    displayErrorMessage(tr(S_ERR_API), tr(S_PAY_CASH), tr(S_CARD_PAYMENT));
    return;
  }
  if (selectedSlot == -1) {
    displayErrorMessage(tr(S_ERR_NO_SLOT), tr(S_ERR_PLEASE_CHOOSE), "", "", MSG_WARN, MsgHint::CHOOSE_SLOT);
    return;
  }
  String slotLabel = trf(S_ERR_SLOT_FMT, String(selectedSlot + 1).c_str());
  if (slotLocked[selectedSlot])  { displayErrorMessage(tr(S_LOCKED), tr(S_LOCKED_INFO), slotLabel, "", MSG_WARN, MsgHint::OTHER_SLOT);  return; }
  if (!slotAvailable[selectedSlot]) { displayErrorMessage(tr(S_EMPTY), tr(S_EMPTY_INFO), slotLabel, "", MSG_WARN, MsgHint::OTHER_SLOT); return; }
  if (slotIsPickup[selectedSlot] || isCashSlot(selectedSlot)) { displayErrorMessage(tr(S_ERR_INVALID), "", slotLabel); return; }
  // Ausgabe waere nach der Zahlung nicht moeglich (wie scheduleDispense) -> gar nicht erst kassieren
  if (relayFaultActive()) {
    logMessage("SumUp: Relais-Fehler aktiv - Kartenzahlung nicht gestartet.");
    displayFaultMessage();
    return;
  }
  if (!checkRelayBoardOnline(selectedSlot)) {
    logf("SumUp: Relais-Platine fuer Fach %d nicht erreichbar - Kartenzahlung nicht gestartet.", selectedSlot + 1);
    displayFaultMessage();
    return;
  }

  int priceCents     = slotPriceCents[selectedSlot];
  int remainingCents = priceCents - creditCents;
  logf("SumUp: Kartenzahlung fuer Fach %d - Preis %s EUR, Guthaben %s EUR, zu zahlen %s EUR.",
       selectedSlot + 1, centsToEurStr(priceCents).c_str(), centsToEurStr(creditCents).c_str(),
       centsToEurStr(remainingCents).c_str());

  if (remainingCents <= 0) {
    logMessage("SumUp: Nicht noetig, Guthaben deckt bereits den Preis.");
    scheduleDispense(selectedSlot, PaymentMethod::CASH);
    return;
  }
  if (remainingCents < 100) {
    displayErrorMessage(tr(S_ERR_MIN_CARD), trf(S_ERR_MIN_CARD_AMOUNT_FMT, moneyStr(100).c_str()), tr(S_CARD_PAYMENT));
    return;
  }

  // Snapshot: Betrag, Preis und Fach gelten fuer diese Zahlung, egal was danach passiert
  pendingSumUpAmountCents = remainingCents;
  pendingSumUpPriceCents  = priceCents;
  pendingSumUpWasMixed    = (creditCents > 0);
  pendingSumUpSlot        = selectedSlot;
  sumUpStartTime          = millis();
  lastSumUpCheckTime      = millis();
  sumUpAbortRequested     = false;
  sumUpStartRetried       = false;
  sumUpRetryWaiting       = false;
  sumUpPhase              = SumUpPhase::STARTING; // Auftrag wird in processSumUp() abgegeben
  isSumUpTransactionActive = true;
  currentSystemState      = CurrentSystemState::SUMUP_PENDING;
  lastUserInteractionTime = millis();

  // Eine noch laufende Fehleranzeige beenden - ihr Timeout wuerde sonst mitten in der Zahlung
  // resetDisplayToDefault() ausloesen.
  errorDisplayActive = false;
  lastDrawnMode = DrawnMode::NONE;
  displayCardPaymentScreen(trf(S_TO_PAY_FMT, moneyStr(remainingCents).c_str()), tr(S_FOLLOW_TERMINAL));
}

/**
 * @brief Verbucht eine erfolgreiche Kartenzahlung und startet die Ausgabe fuer das Fach,
 *        das beim Zahlungsstart gewaehlt war (nicht das aktuelle selectedSlot).
 */
static void completeSumUpPayment() {
  // Gutgeschrieben wird der beim Start an SumUp geschickte Betrag, nicht der aktuelle Fachpreis.
  // Reihenfolge gegen doppeltes Guthaben bzw. verlorene Zahlung bei Stromausfall:
  //   1. Journal (Guthaben vorher/nachher) ins NVS   2. Guthaben sichern
  //   3. offene Zahlung loeschen                      4. Journal loeschen
  // Nach einem Neustart zwischen 1 und 4 holt sumUpRestorePending() die Gutschrift genau einmal
  // nach (bzw. erkennt sie als gesichert) und kontrolliert diese ID nicht mehr nach.
  bool journal = sumUpCreditJournalBegin(currentSumUpTxId.c_str(), creditCents + pendingSumUpAmountCents);
  // Herkunft ZUERST merken: der Kartenanteil faellt nie unter die Guthaben-Obergrenze.
  cardCreditCents += pendingSumUpAmountCents; // siehe processDispenseJob / enforceCreditCap
  addCredit(pendingSumUpAmountCents);
  logEventf("SumUp: Zahlung abgeschlossen (%s EUR, %s). Guthaben: %s EUR",
            centsToEurStr(pendingSumUpAmountCents).c_str(),
            pendingSumUpWasMixed ? "Bar+Karte" : "Karte",
            centsToEurStr(creditCents).c_str());
  bool saved = saveCreditToNVS(true); // Absturzsicherheit vor der Warenausgabe
  sumUpClearOpen();                    // erst nach dem Sichern des Guthabens
  if (journal && saved) sumUpCreditJournalEnd(); // sonst: sumUpRetryNvs() nach dem Sichern

  sumUpEndTransaction();
  currentSystemState = CurrentSystemState::IDLE;
  scheduleDispense(pendingSumUpSlot, pendingSumUpWasMixed ? PaymentMethod::MIXED : PaymentMethod::SUMUP);

  if (!dispenseJob.active) {
    // Ausgabe nicht moeglich (z.B. Relais-Board offline): Geld bleibt als Guthaben erhalten
    logEventf("SumUp: Ausgabe fuer Fach %d nicht gestartet - %s EUR bleiben als Guthaben.",
              pendingSumUpSlot + 1, centsToEurStr(creditCents).c_str());
    if (!errorDisplayActive) displayErrorMessage(tr(S_PAID), tr(S_AS_CREDIT), tr(S_CARD_PAYMENT), "", MSG_OK);
  }
}

/** @brief Abbruch (Taste *, Timeout, Startfehler) einleiten; der Abbruch-Auftrag folgt, sobald der Task frei ist. */
static void beginSumUpCancel(StrId line1, StrId line2) {
  sumUpAbortLine1 = line1;
  sumUpAbortLine2 = line2;
  sumUpPhase = SumUpPhase::CANCELLING;
}

/**
 * @brief Abbruch fertig und keine Zahlung gefunden: Nachkontrolle starten, Meldung anzeigen.
 * @param cancelOk SumUp hat den Abbruch am Terminal bestaetigt. Wenn nicht, zeigt das Terminal
 *                 den Betrag evtl. noch an -> laengere Nachkontrolle.
 */
static void finishSumUpCancel(bool cancelOk) {
  if (currentSumUpTxId.length() > 0) {
    // Die SumUp-History liefert Zahlungen teils verzoegert -> noch eine Weile nachsehen
    if (!cancelOk) logEvent("SumUp: Abbruch am Terminal nicht bestaetigt - Nachkontrolle laeuft 10 min.");
    sumUpAddLateCheck(currentSumUpTxId.c_str(), pendingSumUpAmountCents,
                      cancelOk ? SUMUP_LATE_CHECK_WINDOW_MS : SUMUP_LATE_CHECK_LONG_WINDOW_MS);
    sumUpPersistLate(); // erst die Nachkontrolle merken ...
    sumUpClearOpen();   // ... dann die offene Zahlung loeschen
  } else if (!cancelOk && sumupReaderId.length() >= 5) {
    // Ohne Reader-ID kann kein Checkout entstanden sein - dann nichts zu melden
    logEvent("SumUp: Abbruch am Terminal nicht bestaetigt und keine Checkout-ID - bitte Terminal und SumUp-Konto pruefen.");
  }
  sumUpEndTransaction();
  // Titel: "Abgebrochen" bzw. "Zeit abgelaufen"
  displayErrorMessage(tr(sumUpAbortLine1 == S_PAYMENT ? sumUpAbortLine2 : sumUpAbortLine1), tr(S_RETRY),
                      tr(S_CARD_PAYMENT), "", MSG_MUTED, MsgHint::CHOOSE_SLOT);
}

/** @brief Ergebnis der Nachkontrolle: verspaetete Zahlung wird Guthaben (keine automatische Ausgabe). */
static void handleSumUpLateResult(const char* status) {
  int i = sumUpLateJobIndex;
  sumUpLateJobIndex = -1;
  if (i < 0 || i >= SUMUP_LATE_SLOTS || !sumUpLate[i].active ||
      strcmp(sumUpLate[i].txId, sumUpLateJobTxId) != 0) return; // Eintrag inzwischen ersetzt/beendet
  SumUpLateCheck &c = sumUpLate[i];
  if (strcmp(status, "ERROR") != 0 && strcmp(status, "UNKNOWN") != 0 && c.okChecks < 255) c.okChecks++;

  if (strcmp(status, "SUCCESSFUL") == 0) {
    int amountCents = c.amountCents;
    // Gleiche Reihenfolge wie completeSumUpPayment(): Journal, Guthaben, Nachkontrolle, Journal
    bool journal = sumUpCreditJournalBegin(c.txId, creditCents + amountCents);
    cardCreditCents += amountCents; // Herkunft zuerst: Kartenzahlungen werden nie gekappt
    addCredit(amountCents);
    bool saved = saveCreditToNVS(true);
    logEventf("SumUp: Verspaetete Zahlung erkannt (%s EUR, ID %s) - als Guthaben gutgeschrieben.",
              centsToEurStr(amountCents).c_str(), c.txId);
    sumUpRemoveLateCheck(i);
    sumUpPersistLate(); // erst nach dem Sichern des Guthabens (bzw. mit Journal als Absicherung)
    if (journal && saved) sumUpCreditJournalEnd(); // sonst: sumUpRetryNvs() nach dem Sichern
    sendTelegramMessage(trf(T_LATE_CARD, centsToEurStr(amountCents).c_str()), true);
    lastUserInteractionTime = millis();
    if (!isSumUpTransactionActive) {
      displayErrorMessage(tr(S_PAYMENT_RECEIVED), trf(S_CREDIT_FMT, moneyStr(creditCents).c_str()),
                          tr(S_CARD_PAYMENT), "", MSG_OK);
    }
  } else if (strcmp(status, "FAILED") == 0) {
    logf("SumUp: Nachkontrolle - Zahlung %s fehlgeschlagen/abgebrochen, beendet.", c.txId);
    sumUpRemoveLateCheck(i);
    sumUpPersistLate();
  }
}

/** @brief Nachkontrollen im Leerlauf: abgelaufene beenden, die naechste faellige abfragen. */
static void processSumUpLateChecks(unsigned long now) {
  if (currentSystemState == CurrentSystemState::OTA_UPDATE || otaUpdateInProgress) return;
  bool online  = networkOnline();
  bool changed = false;
  int  due     = -1;

  for (int i = 0; i < SUMUP_LATE_SLOTS; i++) {
    SumUpLateCheck &c = sumUpLate[i];
    if (!c.active) continue;
    unsigned long elapsed = now - c.start;
    if (!online) c.okChecks = 0; // nach einem WLAN-Ausfall erst wieder pruefen, dann beenden

    if (elapsed >= SUMUP_LATE_CHECK_MAX_MS) {
      logEventf("SumUp: Nachkontrolle fuer ID %s (%s EUR) nach 24 h ohne Ergebnis beendet - bitte im SumUp-Konto pruefen.",
                c.txId, centsToEurStr(c.amountCents).c_str());
      sumUpRemoveLateCheck(i);
      changed = true;
      continue;
    }
    if (elapsed >= c.windowMs && c.okChecks >= SUMUP_LATE_MIN_OK_CHECKS) {
      logf("SumUp: Nachkontrolle beendet, keine verspaetete Zahlung gefunden (ID %s).", c.txId);
      sumUpRemoveLateCheck(i);
      changed = true;
      continue;
    }
    unsigned long interval = (elapsed < SUMUP_LATE_CHECK_WINDOW_MS) ? SUMUP_LATE_CHECK_INTERVAL_MS
                                                                    : SUMUP_LATE_CHECK_SLOW_MS;
    if (due < 0 && online && !dispenseJob.active && now - c.lastCheck >= interval) due = i;
  }
  if (changed) sumUpPersistLate();

  if (due >= 0 && sumUpSubmit(SumUpOp::STATUS, SumUpJob::LATE, 0, String(sumUpLate[due].txId))) {
    sumUpLate[due].lastCheck = now;
    sumUpLateJobIndex = due;
    strlcpy(sumUpLateJobTxId, sumUpLate[due].txId, sizeof(sumUpLateJobTxId));
  }
}

void sumUpAbortStuck() {
  if (!isSumUpTransactionActive) return;
  if (sumUpPhase == SumUpPhase::STARTING && sumUpJobInFlight != SumUpJob::START) {
    // Es wurde (noch) kein Checkout angefragt bzw. der 1. Versuch abgelehnt -> nichts nachzupruefen
    sumUpEndTransaction();
    displayErrorMessage(tr(S_CANCELLED), tr(S_RETRY), tr(S_CARD_PAYMENT), "", MSG_MUTED, MsgHint::CHOOSE_SLOT);
    return;
  }
  if (sumUpJobInFlight == SumUpJob::START) {
    // Die Checkout-ID ist noch unbekannt: kommt das Ergebnis spaeter doch, wird nachkontrolliert
    sumUpJobInFlight       = SumUpJob::ORPHAN_START;
    sumUpOrphanAmountCents = pendingSumUpAmountCents;
  } else if (sumUpJobInFlight == SumUpJob::POLL || sumUpJobInFlight == SumUpJob::CANCEL) {
    sumUpJobInFlight = SumUpJob::NONE; // Ergebnis ignorieren, die Nachkontrolle uebernimmt
  }
  sumUpAbortLine1 = S_PAYMENT;
  sumUpAbortLine2 = S_CANCELLED;
  finishSumUpCancel(false); // wie jeder unbestaetigte Abbruch: Nachkontrolle 10 min, im NVS gemerkt
}

/** @brief Ergebnis eines Auftrags auswerten. */
static void handleSumUpResult(const SumUpResult &r) {
  SumUpJob job = sumUpJobInFlight;
  sumUpJobInFlight = SumUpJob::NONE;

  switch (job) {
    case SumUpJob::START:
      if (!r.ok && r.httpCode == 422 && !sumUpStartRetried && !sumUpAbortRequested &&
          millis() - sumUpStartTime + SUMUP_START_RETRY_MS + SUMUP_START_RETRY_MIN_LEFT_MS <= sumupTimeout) {
        // HTTP 422 = SumUp hat den Checkout ABGELEHNT (meist "device offline": Terminal schlaeft
        // oder hat noch kein Netz) - es existiert also kein Checkout und ein 2. Versuch kann keine
        // zweite offene Zahlung erzeugen. Bei Timeout/Netzfehler (Code <= 0) wird NICHT wiederholt,
        // da dort unklar ist, ob SumUp den Checkout angelegt hat.
        // Das Display zeigt weiter den Kartenzahlungs-Screen; die Wartezeit laeuft im loop() ab.
        sumUpStartRetried = true;
        sumUpRetryWaiting = true;
        sumUpRetryStart   = millis();
        logEventf("SumUp: Terminal nicht bereit (HTTP 422) - neuer Versuch in %lu s.", SUMUP_START_RETRY_MS / 1000UL);
        return; // Phase bleibt STARTING
      }
      if (!r.ok) {
        if (r.httpCode == 422)
          logEvent("SumUp: Terminal nicht bereit (HTTP 422) - bitte Terminal einschalten/Netz pruefen.");
        // Auch bei Timeout/Fehler kann SumUp den Checkout angelegt haben: das Terminal zeigt dann
        // den Betrag und der Kunde koennte zahlen. Deshalb immer Abbruch ans Terminal senden.
        // Ohne Checkout-ID ist danach keine Nachkontrolle moeglich.
        logEvent("SumUp: Checkout konnte nicht gestartet werden (API nicht erreichbar oder Konfiguration falsch) - sende Abbruch ans Terminal.");
        beginSumUpCancel(S_CARD_PAYMENT, S_ERR_API);
        return;
      }
      currentSumUpTxId   = r.txId;
      lastSumUpCheckTime = millis();
      logf("SumUp: Checkout gestartet (ID %s), warte auf das Terminal...", r.txId);
      sumUpPersistOpen(); // ueberlebt ab jetzt Neustart/Stromausfall
      if (sumUpAbortRequested) beginSumUpCancel(S_PAYMENT, S_CANCELLED);
      else                     sumUpPhase = SumUpPhase::WAITING;
      return;

    case SumUpJob::POLL:
      if (strcmp(r.status, "PENDING") != 0) logf("SumUp: Status %s.", r.status);
      if (strcmp(r.status, "SUCCESSFUL") == 0) {
        completeSumUpPayment(); // auch wenn gerade ein Abbruch eingeleitet wurde: bezahlt ist bezahlt
      } else if (strcmp(r.status, "FAILED") == 0 && sumUpPhase == SumUpPhase::WAITING) {
        logEvent("SumUp: Zahlung fehlgeschlagen oder am Terminal abgebrochen.");
        sumUpClearOpen();
        sumUpEndTransaction();
        displayErrorMessage(tr(S_CANCELLED), tr(S_RETRY), tr(S_CARD_PAYMENT), "", MSG_MUTED, MsgHint::CHOOSE_SLOT);
      }
      return;

    case SumUpJob::CANCEL:
      if (strcmp(r.status, "SUCCESSFUL") == 0) {
        logEvent("SumUp: Zahlung war trotz Abbruch erfolgreich - Ausgabe wird fortgesetzt.");
        completeSumUpPayment();
      } else {
        finishSumUpCancel(r.cancelOk);
      }
      return;

    case SumUpJob::LATE:
      handleSumUpLateResult(r.status);
      return;

    case SumUpJob::ORPHAN_START:
      if (r.ok) {
        logEventf("SumUp: Checkout (ID %s) wurde verspaetet angelegt - wird nachkontrolliert.", r.txId);
        sumUpAddLateCheck(r.txId, sumUpOrphanAmountCents, SUMUP_LATE_CHECK_LONG_WINDOW_MS);
        sumUpPersistLate();
      }
      // Das Terminal zeigt den Betrag evtl. noch an (422 = sicher kein Checkout)
      if (r.ok || r.httpCode != 422)
        sumUpSubmit(SumUpOp::CANCEL_AND_STATUS, SumUpJob::ORPHAN_CANCEL, 0, String(r.txId));
      return;

    case SumUpJob::ORPHAN_CANCEL: // eine Zahlung findet die Nachkontrolle
      return;

    case SumUpJob::NONE:
      return;
  }
}

/**
 * @brief SumUp im loop(): Zahlungstaste (entprellt), Auftraege an den Netzwerk-Task, Abbruch mit *,
 *        Timeout und die Nachkontrolle nach einem Abbruch. Blockiert nie.
 */
void processSumUp() {
  // --- Zahlungstaste (nicht waehrend Zahlung, Ausgabe oder Update) ---
  static unsigned long sumupBtnPressTime = 0;
  bool buttonAllowed = sumupEnabled && !isSumUpTransactionActive && !dispenseJob.active &&
                       !otaUpdateInProgress && currentSystemState != CurrentSystemState::OTA_UPDATE &&
                       !serviceMenuActive(); // Service-Menue: kein Verkauf
  if (buttonAllowed && digitalRead(SUMUP_BUTTON_PIN) == LOW) {
    if (sumupBtnPressTime == 0) {
      sumupBtnPressTime = millis();
    } else if (millis() - sumupBtnPressTime >= 100) {
      sumupBtnPressTime = 0;
      handleSumUpPaymentInitiation();
    }
  } else {
    sumupBtnPressTime = 0;
  }

  // --- Ergebnis eines laufenden Auftrags abholen ---
  SumUpResult result;
  if (netSumUpTakeResult(result)) handleSumUpResult(result);

  unsigned long now = millis();
  sumUpRetryNvs(now); // fehlgeschlagene NVS-Schreibzugriffe (Journal, Nachkontrollen) nachholen
  if (isSumUpTransactionActive) {
    lastUserInteractionTime = now; // Display-Ruhezustand waehrend der Zahlung verhindern
    if (manualGetKeyState() == '*') {
      logEvent("SumUp: Abbruch durch Kunden (Taste *).");
      if (sumUpPhase == SumUpPhase::STARTING && sumUpRetryWaiting) {
        // Wartet auf den 2. Versuch (1. wurde mit 422 abgelehnt, kein Checkout) -> sofort abbrechen
        sumUpRetryWaiting = false;
        beginSumUpCancel(S_PAYMENT, S_CANCELLED);
      }
      else if (sumUpPhase == SumUpPhase::STARTING) sumUpAbortRequested = true;
      else if (sumUpPhase == SumUpPhase::WAITING)  beginSumUpCancel(S_PAYMENT, S_CANCELLED);
    }
    if (sumUpPhase == SumUpPhase::WAITING && now - sumUpStartTime > sumupTimeout) {
      logEvent("SumUp: Zeit abgelaufen (Timeout).");
      beginSumUpCancel(S_TIMEOUT, S_RETRY);
    }
  }

  if (netSumUpBusy()) return; // erst das laufende Ergebnis abwarten

  switch (sumUpPhase) {
    case SumUpPhase::STARTING:
      // 2. Versuch nach HTTP 422: Wartezeit nicht blockierend im loop() abwarten
      if (sumUpRetryWaiting) {
        if (!elapsedSince(sumUpRetryStart, SUMUP_START_RETRY_MS)) break;
        sumUpRetryWaiting = false;
        logMessage("SumUp: 2. Versuch, Checkout zu starten...");
      }
      if (!sumUpSubmit(SumUpOp::START, SumUpJob::START, pendingSumUpAmountCents, "")) {
        // Netzwerk-Task fehlt (Speichermangel beim Start) - Zahlung nicht moeglich
        logMessage("SumUp: Netzwerk-Task nicht verfuegbar.");
        sumUpEndTransaction();
        currentSystemState = CurrentSystemState::IDLE;
        displayErrorMessage(tr(S_ERR_API), tr(S_PAY_CASH), tr(S_CARD_PAYMENT));
      }
      break;

    case SumUpPhase::WAITING:
      if (now - lastSumUpCheckTime >= 2000) { // Status alle 2 s ueber die History-Suche
        lastSumUpCheckTime = now;
        sumUpSubmit(SumUpOp::STATUS, SumUpJob::POLL, 0, currentSumUpTxId);
      }
      break;

    case SumUpPhase::CANCELLING:
      // Auch ohne Checkout-ID (Startfehler): Abbruch ans Terminal, die Statusabfrage entfaellt dann
      sumUpSubmit(SumUpOp::CANCEL_AND_STATUS, SumUpJob::CANCEL, 0, currentSumUpTxId);
      break;

    case SumUpPhase::IDLE:
      // Nachkontrolle nach Abbruch/Timeout/Neustart: verspaetet eingetroffene Kartenzahlung erkennen
      processSumUpLateChecks(now);
      break;
  }
}
