// =================================================================
//  EINSTELLUNGEN (NVS / Preferences) - siehe settings.h
// =================================================================
#include "settings.h"
#include "state.h"
#include "log.h"
#include "util.h"
#include "i18n.h"
#include "payment.h"
#include "logic.h"
#include <LittleFS.h>

int  nvsWriteErrorCount  = 0;
char nvsLastErrorKey[16] = "";
CheckedPreferences preferences;

// -----------------------------------------------------------------
//  CheckedPreferences
// -----------------------------------------------------------------
size_t CheckedPreferences::putString(const char* key, const char* value) {
  size_t ret = Preferences::putString(key, value);
  // putString() liefert strlen(value) -> bei "" ist 0 auch im Erfolgsfall; dann per Rueckleseprobe pruefen
  bool ok = (value[0] != '\0') ? (ret > 0) : (isKey(key) && getString(key).length() == 0);
  _check(key, ok);
  return ret;
}

void CheckedPreferences::end() {
  if (_sessionFails > 0) {
    logEventf("NVS-FEHLER: %d Wert(e) nicht gespeichert (zuletzt '%s') - NVS-Speicher voll?",
              _sessionFails, nvsLastErrorKey);
    _sessionFails = 0;
  }
  Preferences::end();
}

size_t CheckedPreferences::_check(const char* key, bool ok) {
  if (!ok) {
    _sessionFails++;
    nvsWriteErrorCount++;
    strlcpy(nvsLastErrorKey, key, sizeof(nvsLastErrorKey));
  }
  return ok ? 1 : 0;
}

// -----------------------------------------------------------------
//  FACH-DATEN ALS EIN BLOCK
//  Frueher 6 Eintraege pro Fach (priceC/avail/locked/sales/pickup/pin) = bis zu 768 NVS-Eintraege
//  bei 128 Faechern - mehr als die 20-KB-Partition fasst. Jetzt ein Block mit 16 Byte pro Fach.
// -----------------------------------------------------------------
struct SlotRecord {
  int32_t priceCents;
  int32_t sales;
  uint8_t flags;     // Bit 0 verfuegbar, Bit 1 gesperrt, Bit 2 Abholfach
  char    pin[7];    // Abholcode, "" = keiner
};
static_assert(sizeof(SlotRecord) == 16, "SlotRecord muss 16 Byte gross sein (Format im NVS)");

struct SlotDataHeader {
  uint32_t magic;
  uint16_t count;      // Anzahl gespeicherter Faecher
  uint16_t recordSize; // sizeof(SlotRecord) - Schutz gegen ein anderes Format
};

static const char*    SLOT_DATA_KEY   = "slotData";
static const uint32_t SLOT_DATA_MAGIC = 0x31544C53; // "SLT1"
static const uint8_t  SLOT_FLAG_AVAIL  = 0x01;
static const uint8_t  SLOT_FLAG_LOCKED = 0x02;
static const uint8_t  SLOT_FLAG_PICKUP = 0x04;
static const char* const LEGACY_SLOT_PREFIXES[] = {"priceC", "avail", "locked", "sales", "pickup", "pin"};

void resetSlotsFrom(int firstSlot) {
  for (int i = firstSlot; i < MAX_SLOTS; i++) {
    slotPriceCents[i] = DEFAULT_SLOT_PRICE_CENTS;
    slotAvailable[i]  = true;
    slotLocked[i]     = false;
    slotSalesCount[i] = 0;
  }
}

void growPickupArrays(int oldCount, int newCount) {
  bool  *newPickup  = new bool[newCount]();
  char (*newPin)[7] = new char[newCount][7]();
  for (int i = 0; i < oldCount && i < newCount; i++) {
    newPickup[i] = slotIsPickup[i];
    memcpy(newPin[i], slotPinCode[i], sizeof(newPin[i]));
  }
  delete[] slotIsPickup;
  delete[] slotPinCode;
  slotIsPickup = newPickup;
  slotPinCode  = newPin;
}

/** @brief Schreibt den Fach-Block. Erwartet eine offene preferences-Session. */
static bool writeSlotBlob() {
  size_t len = sizeof(SlotDataHeader) + (size_t)activeSlots * sizeof(SlotRecord);
  uint8_t *buf = (uint8_t*)malloc(len);
  if (!buf) {
    logEvent("NVS: Kein Speicher fuer den Fach-Block - nicht gespeichert.");
    return false;
  }
  SlotDataHeader *h = (SlotDataHeader*)buf;
  h->magic      = SLOT_DATA_MAGIC;
  h->count      = (uint16_t)activeSlots;
  h->recordSize = sizeof(SlotRecord);
  SlotRecord *rec = (SlotRecord*)(buf + sizeof(SlotDataHeader));
  for (int i = 0; i < activeSlots; i++) {
    rec[i].priceCents = slotPriceCents[i];
    rec[i].sales      = slotSalesCount[i];
    rec[i].flags      = (slotAvailable[i] ? SLOT_FLAG_AVAIL : 0) |
                        (slotLocked[i]    ? SLOT_FLAG_LOCKED : 0) |
                        (slotIsPickup[i]  ? SLOT_FLAG_PICKUP : 0);
    memcpy(rec[i].pin, slotPinCode[i], sizeof(rec[i].pin));
    rec[i].pin[sizeof(rec[i].pin) - 1] = '\0';
  }
  bool ok = preferences.putBytes(SLOT_DATA_KEY, buf, len) > 0;
  free(buf);
  return ok;
}

bool saveSlotData() {
  preferences.begin(NVS_NAMESPACE, false);
  bool ok = writeSlotBlob();
  preferences.end();
  return ok;
}

/** @brief Loescht die alten Einzel-Eintraege aller Faecher. Erwartet eine offene Session. */
static int removeLegacySlotKeys() {
  char key[16];
  int removed = 0;
  for (int i = 0; i < MAX_SLOTS; i++) {
    for (const char* prefix : LEGACY_SLOT_PREFIXES) {
      snprintf(key, sizeof(key), "%s%d", prefix, i);
      if (preferences.isKey(key) && preferences.remove(key)) removed++;
    }
  }
  return removed;
}

/** @brief Liest den Fach-Block. false, wenn keiner da oder er unbrauchbar ist. */
static bool readSlotBlob() {
  size_t len = preferences.getBytesLength(SLOT_DATA_KEY);
  if (len < sizeof(SlotDataHeader)) return false;
  uint8_t *buf = (uint8_t*)malloc(len);
  if (!buf) return false;
  bool ok = false;
  if (preferences.getBytes(SLOT_DATA_KEY, buf, len) == len) {
    const SlotDataHeader *h = (const SlotDataHeader*)buf;
    if (h->magic == SLOT_DATA_MAGIC && h->recordSize == sizeof(SlotRecord) &&
        len == sizeof(SlotDataHeader) + (size_t)h->count * sizeof(SlotRecord)) {
      const SlotRecord *rec = (const SlotRecord*)(buf + sizeof(SlotDataHeader));
      int n = min((int)h->count, activeSlots); // weitere Faecher behalten die Standardwerte
      for (int i = 0; i < n; i++) {
        slotPriceCents[i] = rec[i].priceCents;
        slotSalesCount[i] = rec[i].sales;
        slotAvailable[i]  = rec[i].flags & SLOT_FLAG_AVAIL;
        slotLocked[i]     = rec[i].flags & SLOT_FLAG_LOCKED;
        slotIsPickup[i]   = rec[i].flags & SLOT_FLAG_PICKUP;
        memcpy(slotPinCode[i], rec[i].pin, sizeof(slotPinCode[i]));
        slotPinCode[i][sizeof(slotPinCode[i]) - 1] = '\0';
      }
      ok = true;
    }
  }
  free(buf);
  if (!ok) logEvent("NVS: Fach-Block ungueltig - Faecher auf Standardwerte gesetzt.");
  return ok;
}

/**
 * @brief Einmalige Umstellung (<= V1.5.3): alte Einzel-Eintraege lesen, als Block speichern
 *        und danach loeschen. Erwartet eine offene Session.
 */
static void migrateLegacySlotKeys() {
  char key[16];
  int found = 0;
  for (int i = 0; i < activeSlots; i++) {
    snprintf(key, sizeof(key), "priceC%d", i);
    if (preferences.isKey(key)) { slotPriceCents[i] = preferences.getInt(key, DEFAULT_SLOT_PRICE_CENTS); found++; }
    snprintf(key, sizeof(key), "avail%d", i);
    if (preferences.isKey(key)) { slotAvailable[i] = preferences.getBool(key, true); found++; }
    snprintf(key, sizeof(key), "locked%d", i);
    if (preferences.isKey(key)) { slotLocked[i] = preferences.getBool(key, false); found++; }
    snprintf(key, sizeof(key), "sales%d", i);
    if (preferences.isKey(key)) { slotSalesCount[i] = preferences.getInt(key, 0); found++; }
    snprintf(key, sizeof(key), "pickup%d", i);
    if (preferences.isKey(key)) { slotIsPickup[i] = preferences.getBool(key, false); found++; }
    snprintf(key, sizeof(key), "pin%d", i);
    if (preferences.isKey(key)) { preferences.getString(key, slotPinCode[i], sizeof(slotPinCode[i])); found++; }
  }

  // Erst Block schreiben, dann alte Eintraege loeschen. Ist der NVS zu voll fuer den Block,
  // zuerst loeschen (gibt viel mehr frei als der Block braucht) und erneut versuchen.
  bool saved = writeSlotBlob();
  int removed = removeLegacySlotKeys();
  if (!saved) saved = writeSlotBlob();

  if (found > 0 || removed > 0) {
    logEventf("NVS: Fachdaten auf Block-Speicherung umgestellt (%d Werte uebernommen, %d alte Eintraege entfernt)%s.",
              found, removed, saved ? "" : " - FEHLER: Block nicht gespeichert");
  }
}

// -----------------------------------------------------------------
//  EINSTELLUNGS-TABELLE
//  Jede Einstellung steht nur hier: Laden, Pruefen, Speichern und /api/config laufen darueber.
//  Neue Einstellung: Zeile ergaenzen + Feld in data/index.html (+ ggf. setVal in app.js).
// -----------------------------------------------------------------
#define PAGE_TIMING   "timing-config"
#define PAGE_TELEGRAM "telegram-config"
#define PAGE_DISPLAY  "display-config"
#define PAGE_SUMUP    "sumup-config"
#define PAGE_PAYMENT  "payment-config"
#define PAGE_WG       "wg-config"     // Fernzugriff: eigenes Formular mit eigener Pruefung (web.cpp)
#define PAGE_SERVICE  "service-config" // Service-Menue: eigenes Formular auf der Seite Einstellungen (PIN-Pruefung in web.cpp)

static constexpr SettingRange TEXT_MAX(long maxLen) { return SettingRange{0, maxLen, 0}; }
static constexpr SettingRange BOOL_DEF(bool def)    { return SettingRange{0, 1, def ? 1 : 0}; }

//  Formularfeld               JSON-Feld                   NVS-Key          Typ               Variable                           Bereich / Standard          Seite          Text-Standard
const SettingDef SETTINGS[] = {
  // --- Zeiten & Guthaben ---
  { "coin_delay",              "coin_delay",               "coinDelay",     SetType::MS,      &COIN_PROCESSING_DELAY,            RANGE_COIN_DELAY_MS,        PAGE_TIMING,   nullptr },
  { "bill_isr_debounce",       "bill_isr_debounce",        "billIsrDeb",    SetType::MS,      &BILL_ISR_DEBOUNCE_MS,             RANGE_BILL_DEBOUNCE_MS,     PAGE_TIMING,   nullptr },
  { "bill_group_timeout",      "bill_group_timeout",       "billGrpTout",   SetType::MS,      &BILL_GROUP_PROCESSING_TIMEOUT_MS, RANGE_BILL_GROUP_MS,        PAGE_TIMING,   nullptr },
  { "disp_time",               "disp_time",                "dispTime",      SetType::MS,      &DISPENSE_RELAY_ON_TIME,           RANGE_DISPENSE_MS,          PAGE_TIMING,   nullptr },
  { "keypad_time",             "keypad_time",              "keypadTime",    SetType::MS,      &KEYPAD_INPUT_TIMEOUT,             RANGE_KEYPAD_TIMEOUT_MS,    PAGE_TIMING,   nullptr },
  { "slot_sel_time",           "slot_sel_time",            "slotSelTime",   SetType::MS,      &SLOT_SELECTION_TIMEOUT,           RANGE_SLOT_SEL_MS,          PAGE_TIMING,   nullptr },
  { "disp_timeout",            "disp_timeout",             "dispTimeout",   SetType::MS,      &DISPLAY_TIMEOUT,                  RANGE_DISPLAY_TIMEOUT_MS,   PAGE_TIMING,   nullptr },
  { "web_timeout",             "web_timeout",              "webTout",       SetType::SECONDS, &WEB_TIMEOUT,                      RANGE_WEB_TIMEOUT_MS,       PAGE_TIMING,   nullptr },
  { "status_enabled",          "status_enabled",           "statusEnabled", SetType::BOOL,    &statusEnabled,                    BOOL_DEF(true),             PAGE_TIMING,   nullptr },
  { "autocredit_enabled",      "autocredit_enabled",       "acrEnabled",    SetType::BOOL,    &autoCreditResetEnabled,           BOOL_DEF(false),            PAGE_TIMING,   nullptr },
  { nullptr,                   nullptr,                    "acrHour",       SetType::INT,     &autoCreditResetHour,              RANGE_ACR_HOUR,             PAGE_TIMING,   nullptr }, // Formular: autocredit_time
  { nullptr,                   nullptr,                    "acrMinute",     SetType::INT,     &autoCreditResetMinute,            RANGE_ACR_MINUTE,           PAGE_TIMING,   nullptr },
  { "idle_credit_reset_enabled","idle_credit_reset_enabled","idleCrEn",     SetType::BOOL,    &idleCreditResetEnabled,           BOOL_DEF(false),            PAGE_TIMING,   nullptr },
  { "idle_credit_reset_min",   "idle_credit_reset_min",    "idleCrMin",     SetType::INT,     &idleCreditResetMinutes,           RANGE_IDLE_RESET_MIN,       PAGE_TIMING,   nullptr },
  { "max_credit",              "max_credit",               "maxCreditCts",  SetType::EURO,    &maxCreditCents,                   RANGE_MAX_CREDIT_CENTS,     PAGE_TIMING,   nullptr },
  { "max_topup",               "max_topup",                "maxTopUpCts",   SetType::EURO,    &maxTopUpCents,                    RANGE_MAX_TOPUP_CENTS,      PAGE_TIMING,   nullptr },
  // --- Telegram ---
  { "tg_enabled",              "tg_enabled",               "tgEnabled",     SetType::BOOL,    &telegramEnabled,                  BOOL_DEF(false),            PAGE_TELEGRAM, nullptr },
  { "tg_token",                "tg_token",                 "tgToken",       SetType::TEXT,    &telegramBotToken,                 TEXT_MAX(95),               PAGE_TELEGRAM, "" },
  { "tg_chat_id",              "tg_chat_id",               "tgChatId",      SetType::TEXT,    &telegramChatId,                   TEXT_MAX(39),               PAGE_TELEGRAM, "" },
  { "notify_sale",             "notify_sale",              "tgNotifySale",  SetType::BOOL,    &telegramNotifyOnSale,             BOOL_DEF(false),            PAGE_TELEGRAM, nullptr },
  { "notify_almost_empty",     "notify_almost_empty",      "tgNotifyAlmost",SetType::BOOL,    &telegramNotifyAlmostEmpty,        BOOL_DEF(true),             PAGE_TELEGRAM, nullptr },
  { "almost_empty_threshold",  "almost_empty_threshold",   "tgAlmostThres", SetType::INT,     &almostEmptyThreshold,             RANGE_ALMOST_EMPTY,         PAGE_TELEGRAM, nullptr },
  { "notify_empty",            "notify_empty",             "tgNotifyEmpty", SetType::BOOL,    &telegramNotifyEmpty,              BOOL_DEF(true),             PAGE_TELEGRAM, nullptr },
  { "notify_crash",            "notify_crash",             "tgNotifyCrash", SetType::BOOL,    &telegramNotifyCrash,              BOOL_DEF(true),             PAGE_TELEGRAM, nullptr },
  { "notify_bruteforce",       "notify_bruteforce",        "tgNotifyBrute", SetType::BOOL,    &telegramNotifyBruteForce,         BOOL_DEF(true),             PAGE_TELEGRAM, nullptr },
  { "notify_credit_threshold", "notify_credit_threshold",  "tgNotifyCredit",SetType::BOOL,    &telegramNotifyCreditThreshold,    BOOL_DEF(false),            PAGE_TELEGRAM, nullptr },
  { "credit_warn_threshold",   "credit_warn_threshold",    "creditWarnCts", SetType::EURO,    &creditWarnThresholdCents,         RANGE_CREDIT_WARN_CENTS,    PAGE_TELEGRAM, nullptr },
  // --- Anzeige (Sprache: eigenes Feld "lang", siehe web.cpp) ---
  { "slogan",                  "slogan",                   "dispSlogan",    SetType::TEXT,    &displaySlogan,                    TEXT_MAX(SLOGAN_MAX_LENGTH),PAGE_DISPLAY,  "" },
  { "footer",                  "footer",                   "dispFooter",    SetType::TEXT,    &displayFooter,                    TEXT_MAX(30),               PAGE_DISPLAY,  "www.hanimat.at" },
  { "display_white_mode",      "display_white_mode",       "dispWhite",     SetType::BOOL,    &displayWhiteMode,                 BOOL_DEF(false),            PAGE_DISPLAY,  nullptr },
  { "sound_enabled",           "sound_enabled",            "soundOn",       SetType::BOOL,    &soundEnabled,                     BOOL_DEF(true),             PAGE_DISPLAY,  nullptr },
  // --- SumUp ---
  { "enabled",                 "sumup_enabled",            "suEnabled",     SetType::BOOL,    &sumupEnabled,                     BOOL_DEF(false),            PAGE_SUMUP,    nullptr },
  { "apiKey",                  "sumup_apiKey",             "suApiKey",      SetType::TEXT,    &sumupApiKey,                      TEXT_MAX(200),              PAGE_SUMUP,    "" },
  { "merchantId",              "sumup_merchantId",         "suMid",         SetType::TEXT,    &sumupMerchantId,                  TEXT_MAX(40),               PAGE_SUMUP,    "" },
  { "readerId",                "sumup_readerId",           "suRid",         SetType::TEXT,    &sumupReaderId,                    TEXT_MAX(80),               PAGE_SUMUP,    "" },
  { "timeout",                 "sumup_timeout",            "suTimeout",     SetType::SECONDS, &sumupTimeout,                     RANGE_SUMUP_TIMEOUT_MS,     PAGE_SUMUP,    nullptr },
  // --- Zahlungs-Setup (Impulszuordnung: eigene Felder, siehe web.cpp) ---
  { "coinEnabled",             "coinEnabled",              "coinEnabled",   SetType::BOOL,    &coinAcceptorEnabled,              BOOL_DEF(true),             PAGE_PAYMENT,  nullptr },
  { "billEnabled",             "billEnabled",              "billEnabled",   SetType::BOOL,    &billAcceptorEnabled,              BOOL_DEF(true),             PAGE_PAYMENT,  nullptr },
  // --- Service-Menue am Automaten (PIN: eigene Pruefung in web.cpp, geht nur maskiert an den Browser) ---
  { "svc_enabled",             "svc_enabled",              "svcEnabled",    SetType::BOOL,    &serviceMenuEnabled,               BOOL_DEF(false),            PAGE_SERVICE,  nullptr },
  { "svc_cash",                "svc_cash",                 "svcCash",       SetType::BOOL,    &serviceMenuCashAllowed,           BOOL_DEF(false),            PAGE_SERVICE,  nullptr },
  { nullptr,                   "svc_pin",                  "svcPin",        SetType::TEXT,    &serviceMenuPin,                   TEXT_MAX(4),                PAGE_SERVICE,  "" },
  // --- Fernzugriff (WireGuard): Formular und Pruefung in web.cpp, privater Schluessel nie in /api/config ---
  { nullptr,                   "wg_enabled",               "wgEnabled",     SetType::BOOL,    &wgEnabled,                        BOOL_DEF(false),            PAGE_WG,       nullptr },
  { nullptr,                   "wg_addr",                  "wgAddr",        SetType::TEXT,    &wgAddress,                        TEXT_MAX(15),               PAGE_WG,       "" },
  { nullptr,                   "wg_prefix",                "wgPrefix",      SetType::INT,     &wgPrefix,                         RANGE_WG_PREFIX,            PAGE_WG,       nullptr },
  { nullptr,                   nullptr,                    "wgPrivKey",     SetType::TEXT,    &wgPrivateKey,                     TEXT_MAX(44),               PAGE_WG,       "" },
  { nullptr,                   "wg_peer_pub",              "wgPeerPub",     SetType::TEXT,    &wgPeerPublicKey,                  TEXT_MAX(44),               PAGE_WG,       "" },
  { nullptr,                   "wg_host",                  "wgHost",        SetType::TEXT,    &wgEndpointHost,                   TEXT_MAX(63),               PAGE_WG,       "" },
  { nullptr,                   "wg_port",                  "wgPort",        SetType::INT,     &wgPort,                           RANGE_WG_PORT,              PAGE_WG,       nullptr },
  { nullptr,                   "wg_keepalive",             "wgKeepalive",   SetType::INT,     &wgKeepalive,                      RANGE_WG_KEEPALIVE_S,       PAGE_WG,       nullptr },
};
const size_t SETTINGS_COUNT = sizeof(SETTINGS) / sizeof(SETTINGS[0]);

/** @brief Laedt alle Tabellen-Einstellungen; Werte ausserhalb des Bereichs -> Standardwert. Session muss offen sein. */
static void loadSettingsTable() {
  for (size_t i = 0; i < SETTINGS_COUNT; i++) {
    const SettingDef &s = SETTINGS[i];
    long v = 0;
    switch (s.type) {
      case SetType::MS:
      case SetType::SECONDS: v = (long)preferences.getULong(s.nvsKey, (uint32_t)s.range.def); break;
      case SetType::INT:
      case SetType::EURO:    v = preferences.getInt(s.nvsKey, (int32_t)s.range.def); break;
      case SetType::BOOL:    *(bool*)s.value = preferences.getBool(s.nvsKey, s.range.def != 0); continue;
      case SetType::TEXT:    *(String*)s.value = preferences.getString(s.nvsKey, s.textDefault ? s.textDefault : ""); continue;
    }
    // unsigned-Werte > LONG_MAX werden negativ -> ebenfalls ungueltig
    if (v < s.range.lo || v > s.range.hi) {
      logEventf("NVS: Ungueltiger Wert %s=%ld - Standardwert %ld verwendet.", s.nvsKey, v, s.range.def);
      v = s.range.def;
    }
    if (s.type == SetType::MS || s.type == SetType::SECONDS) *(unsigned long*)s.value = (unsigned long)v;
    else                                                      *(int*)s.value = (int)v;
  }
}

bool settingsSavePage(const char* page) {
  preferences.begin(NVS_NAMESPACE, false);
  int failsBefore = nvsWriteErrorCount;
  for (size_t i = 0; i < SETTINGS_COUNT; i++) {
    const SettingDef &s = SETTINGS[i];
    if (strcmp(s.page, page) != 0) continue;
    switch (s.type) {
      case SetType::MS:
      case SetType::SECONDS: preferences.putULong(s.nvsKey, (uint32_t)*(unsigned long*)s.value); break;
      case SetType::INT:
      case SetType::EURO:    preferences.putInt(s.nvsKey, *(int*)s.value); break;
      case SetType::BOOL:    preferences.putBool(s.nvsKey, *(bool*)s.value); break;
      case SetType::TEXT:    preferences.putString(s.nvsKey, *(String*)s.value); break;
    }
  }
  bool ok = (nvsWriteErrorCount == failsBefore);
  preferences.end();
  return ok;
}

// -----------------------------------------------------------------
//  LADEN & PRUEFEN
// -----------------------------------------------------------------

/** @brief Ersetzt einen geladenen Wert ausserhalb des gueltigen Bereichs durch den Standardwert. */
template<typename T>
static void sanitizeSetting(const char* name, T &value, const SettingRange &range) {
  long v = (long)value; // unsigned-Werte > LONG_MAX werden negativ -> ebenfalls ungueltig
  if (v >= range.lo && v <= range.hi) return;
  logEventf("NVS: Ungueltiger Wert %s=%ld - Standardwert %ld verwendet.", name, v, range.def);
  value = (T)range.def;
}

/** @brief true, wenn jeder Wert in values[] einer der erlaubten Werte ist. */
static bool valuesInSet(const int *values, int count, const int *allowed, int allowedCount) {
  for (int i = 0; i < count; i++) {
    bool ok = false;
    for (int a = 0; a < allowedCount && !ok; a++) ok = (values[i] == allowed[a]);
    if (!ok) return false;
  }
  return true;
}

/**
 * @brief Prueft alle geladenen Einstellungen auf Plausibilitaet und ersetzt ungueltige Werte
 *        (defekter Speicher, alte Firmware, fruehere Fehleingaben) durch Standardwerte.
 *        Korrigiert nur den RAM - dauerhaft gespeichert wird erst beim naechsten Speichern im Webif.
 */
static void sanitizeLoadedSettings() {
  // Einzelwerte aus der Einstellungs-Tabelle prueft schon loadSettingsTable()

  int fixedPrices = 0;
  for (int i = 0; i < MAX_SLOTS; i++) {
    if (slotPriceCents[i] < RANGE_SLOT_PRICE_CENTS.lo || slotPriceCents[i] > RANGE_SLOT_PRICE_CENTS.hi) {
      slotPriceCents[i] = DEFAULT_SLOT_PRICE_CENTS;
      fixedPrices++;
    }
    if (slotSalesCount[i] < 0) slotSalesCount[i] = 0;
  }
  if (fixedPrices > 0) {
    logEventf("NVS: %d ungueltige Fachpreise auf %s EUR gesetzt.",
              fixedPrices, centsToEurStr(DEFAULT_SLOT_PRICE_CENTS).c_str());
  }
  if (totalRevenueCents < 0) totalRevenueCents = 0;
  if (cashBoxCents < 0)      cashBoxCents = 0;

  // Pulse-Mapping: nur bekannte Nennwerte zulassen, sonst komplettes Mapping auf Standard
  static const int coinDenomsCents[] = {0, 1, 2, 5, 10, 20, 50, 100, 200};
  static const int billDenomsEur[]   = {0, 5, 10, 20, 50, 100};
  if (!valuesInSet(pulseValues, 7, coinDenomsCents, 9)) {
    memcpy(pulseValues, DEFAULT_PULSE_VALUES, sizeof(pulseValues));
    logEvent("NVS: Ungueltiges Muenz-Mapping - Standard wiederhergestellt.");
  }
  if (!valuesInSet(billValues, 17, billDenomsEur, 6)) {
    memcpy(billValues, DEFAULT_BILL_VALUES, sizeof(billValues));
    logEvent("NVS: Ungueltiges Schein-Mapping - Standard wiederhergestellt.");
  }

  // Ueber der Obergrenze kann das Guthaben nur durch Kartenzahlungen liegen (die werden nie
  // gekappt). Die Herkunft steht nur im RAM -> nach dem Neustart den Ueberhang wieder als
  // Kartenguthaben fuehren, sonst wuerde er hier bzw. beim naechsten Einwurf abgeschnitten.
  // Unplausible Werte (defekter Speicher) werden weiterhin gekappt.
  if (creditCents > maxCreditCents && creditCents <= RANGE_MAX_CREDIT_CENTS.hi) {
    cardCreditCents = creditCents - maxCreditCents;
    logEventf("NVS: Guthaben %s EUR liegt ueber der Obergrenze %s EUR (Kartenzahlung) - bleibt erhalten.",
              centsToEurStr(creditCents).c_str(), centsToEurStr(maxCreditCents).c_str());
  }
  enforceCreditCap(); // Guthaben aus NVS in [0, maxCreditCents + Kartenanteil] halten

  // Service-PIN: leer oder genau 4 Ziffern, sonst gar keine (Menue bleibt per Webif-Schalter geschuetzt)
  if (serviceMenuPin.length() > 0 && !isValidServicePin(serviceMenuPin.c_str())) {
    logEvent("NVS: Ungueltige Service-PIN verworfen.");
    serviceMenuPin = "";
  }
}

String detectFsImageVersion(const String &fallback) {
  File f = LittleFS.open("/fs_version.txt", "r");
  if (f) {
    String ver = f.readStringUntil('\n');
    f.close();
    ver.trim();
    long parts[5];
    if (ver.length() > 0 && ver.length() <= 31 && parseVersionParts(ver.c_str(), parts)) return ver;
  }
  // Altes WebIF (unkomprimiert, ohne Versionsdatei) bzw. leeres Dateisystem: Version unbekannt
  if (!LittleFS.exists("/index.html.gz")) return String();
  return fallback;
}

void loadSettings() {
  preferences.begin(NVS_NAMESPACE, false);

  if (!preferences.isKey("initialized")) {
    logMessage("NVS: Erst-Initialisierung...");
    preferences.putInt("activeSlots", 16);
    preferences.putString("password", DEFAULT_PASSWORD);
    preferences.putBool("initialized", true);
  }

  // --- Einmalige Migration: float-Preise -> int-Cent-Werte (sehr alte Firmware) ---
  if (!preferences.isKey("migratedV3")) {
    logMessage("NVS: Starte Einmal-Migration float -> Cent...");
    char oldKey[12], newKey[12];
    for (int i = 0; i < MAX_SLOTS; i++) {
      snprintf(oldKey, sizeof(oldKey), "price%d", i);
      if (preferences.isKey(oldKey)) {
        float oldPrice = preferences.getFloat(oldKey, 5.0f);
        snprintf(newKey, sizeof(newKey), "priceC%d", i);
        preferences.putInt(newKey, (int)(oldPrice * 100.0f + 0.5f));
        preferences.remove(oldKey);
      }
    }
    if (preferences.isKey("credit")) {
      float oldCredit = preferences.getFloat("credit", 0.0f);
      preferences.putInt("creditCts", (int)(oldCredit * 100.0f + 0.5f));
      preferences.remove("credit");
    }
    preferences.putBool("migratedV3", true);
  }

  // --- Alle Einstellungen aus der Tabelle (Zeiten, Telegram, Anzeige, SumUp, Zahlungskanaele) ---
  loadSettingsTable();
  sumUp = SumUpController(sumupApiKey, sumupMerchantId, sumupReaderId);
  currentLang = langFromCode(preferences.getString("lang", "de"));

  // --- Netzwerkname (WLAN-Hostname / mDNS) ---
  {
    char host[33];
    String stored = preferences.getString("hostname", DEFAULT_HOSTNAME);
    if (normalizeHostname(stored.c_str(), host, sizeof(host))) {
      deviceHostname = host;
    } else {
      logEventf("NVS: Ungueltiger Netzwerkname '%s' - Standard '%s' verwendet.", stored.c_str(), DEFAULT_HOSTNAME);
      deviceHostname = DEFAULT_HOSTNAME;
    }
  }

  // --- Faecher ---
  activeSlots = preferences.getInt("activeSlots", 16);
  // Zwingend VOR der Array-Allokation: ein ungueltiger Wert wuerde sonst ueber die Arrays hinausschreiben
  sanitizeSetting("activeSlots", activeSlots, RANGE_ACTIVE_SLOTS);
  cashSlotIndex = preferences.getInt("cashSlot", -1);
  if (cashSlotIndex < -1 || cashSlotIndex >= activeSlots) cashSlotIndex = -1;

  // new T[n]() initialisiert auf 0/false
  slotIsPickup = new bool[activeSlots]();
  slotPinCode  = new char[activeSlots][7]();
  resetSlotsFrom(0);
  if (!readSlotBlob()) {
    migrateLegacySlotKeys();
  } else if (preferences.isKey("priceC0") || preferences.isKey("avail0")) {
    // Alte Einzel-Eintraege neben dem Block (z.B. nach Downgrade + Upgrade) belegen nur Platz
    int removed = removeLegacySlotKeys();
    logEventf("NVS: %d veraltete Fach-Eintraege entfernt.", removed);
  }

  // --- Guthaben, Passwort, Statistik ---
  creditCents       = preferences.getInt("creditCts", 0);
  savedPassword     = preferences.getString("password", DEFAULT_PASSWORD);
  totalRevenueCents = preferences.getInt("totalRev", 0);
  cashBoxCents      = preferences.getInt("cashBox",  0);

  // --- Muenz- und Schein-Mapping (falls gespeichert, sonst Standard) ---
  memcpy(pulseValues, DEFAULT_PULSE_VALUES, sizeof(pulseValues));
  memcpy(billValues,  DEFAULT_BILL_VALUES,  sizeof(billValues));
  if (preferences.isKey("coinPulses")) preferences.getBytes("coinPulses", pulseValues, sizeof(pulseValues));
  if (preferences.isKey("billPulses")) preferences.getBytes("billPulses", billValues,  sizeof(billValues));

  sanitizeLoadedSettings();
  lastCreditSavedCents  = creditCents;
  lastCashBoxSavedCents = cashBoxCents;
  if (preferences.isKey("nvsMigV2")) preferences.remove("nvsMigV2"); // Marker nicht mehr noetig

  // Verkaufslog von LittleFS laden (verschiebt ggf. den alten NVS-Blob)
  loadSaleLog();

  // Neue Firmware ohne Online-Update (USB oder Datei-Upload) -> installierte WebIF-Version neu bestimmen.
  // Frueher wurde hier immer FS_VERSION angenommen: nach einem reinen Firmware-Upload auf einem
  // V1.5.x-Geraet lag aber noch das alte WebIF im Flash, und das Online-Update bot es nie an.
  String storedFwVer = preferences.getString("fwVerNvs", "");
  if (storedFwVer != String(FIRMWARE_VERSION)) {
    installedFsVersion = detectFsImageVersion(String(FS_VERSION));
    preferences.putString("fwVerNvs", FIRMWARE_VERSION);
    preferences.putString("fsFwVer",  installedFsVersion);
    if (installedFsVersion.isEmpty()) logEvent("WebIF: altes oder fehlendes Web-Interface erkannt - bitte Online-Update (WebIF) ausfuehren.");
  } else {
    installedFsVersion = preferences.getString("fsFwVer", String(FS_VERSION));
    // WebIF per USB/Installer neu geflasht, Firmware-Version aber gleich geblieben: die Versionsdatei
    // im Image ist massgeblich, sonst zeigt die Update-Seite weiter den alten WebIF-Stand.
    String fsImage = detectFsImageVersion(installedFsVersion);
    if (fsImage.length() > 0 && fsImage != installedFsVersion) {
      logEventf("WebIF: Version %s erkannt (gespeichert war %s).", fsImage.c_str(), installedFsVersion.c_str());
      installedFsVersion = fsImage;
      preferences.putString("fsFwVer", installedFsVersion);
    }
  }

  // Absturzzaehler laden und ggf. erhoehen
  crashCount = preferences.getInt("crashCount", 0);
  // In einer Absturzschleife nicht bei jedem Start schreiben - wird gesammelt nachgetragen (main.cpp)
  if (wasUnexpectedReset && !crashThrottled) {
    crashCount++;
    preferences.putInt("crashCount", crashCount);
    logf("NVS: Absturzzaehler -> %d", crashCount);
  }

  preferences.end();
}
