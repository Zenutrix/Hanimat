// =================================================================
//  EINSTELLUNGEN SICHERN / WIEDERHERSTELLEN
//  Sichert den kompletten NVS-Namensraum "hanimat" als JSON-Datei auf den PC und spielt sie
//  wieder ein. Generisch ueber alle NVS-Eintraege: neue Einstellungen sind automatisch dabei.
//  Beim Laden nach dem Neustart prueft loadSettings() wie immer alle Werte (Bereiche, Mapping,
//  Fach-Block) - ungueltige Werte aus einer Datei werden dort durch Standardwerte ersetzt.
// =================================================================
#include "backup.h"
#include "web.h"
#include "settings.h"
#include "state.h"
#include "log.h"
#include "util.h"
#include <nvs.h>
#include <nvs_flash.h>
#include <ArduinoJson.h>

static const int    BACKUP_FORMAT        = 1;
static const size_t BACKUP_MAX_BODY      = 48 * 1024;
static const size_t BACKUP_MAX_BLOB      = 8 * 1024;

// Laufzeit-/Zustandswerte: nie sichern und nie zurueckschreiben (Update-Stand, Zaehler, Geld im Automaten)
static const char* const BACKUP_SKIP_KEYS[] = {
  "fwVerNvs", "fsFwVer", "crashCount", "initialized", "migratedV3", "nvsMigV2",
  "acrLastDay", "creditCts", "cashBox", "saleLogCount", "saleLogData", "saleLogNext",
};
// Zugangsdaten: nur mit Haken "Zugangsdaten mitsichern"
static const char* const BACKUP_SECRET_KEYS[] = {
  "password", "suApiKey", "tgToken", "wgPrivKey", "svcPin", "wifi_pass",
};

template<size_t N>
static bool keyIn(const char* key, const char* const (&list)[N]) {
  for (const char* k : list) if (strcmp(k, key) == 0) return true;
  return false;
}

// -----------------------------------------------------------------
//  Ausgabe in Stuecken (wie ChunkedResponse in web.cpp, ohne grossen String im Heap)
// -----------------------------------------------------------------
namespace {
class Out {
public:
  void print(const char* s) { while (*s) put(*s++); }
  void printNum(long long v) { char t[24]; snprintf(t, sizeof(t), "%lld", v); print(t); }
  void printUNum(unsigned long long v) { char t[24]; snprintf(t, sizeof(t), "%llu", v); print(t); }
  void printStr(const char* s) {
    put('"');
    for (; *s; s++) {
      unsigned char c = (unsigned char)*s;
      if (c == '"' || c == '\\') { put('\\'); put((char)c); }
      else if (c < 0x20) { char u[8]; snprintf(u, sizeof(u), "\\u%04x", c); print(u); }
      else put((char)c);
    }
    put('"');
  }
  void end() { flush(); server.sendContent(""); }
private:
  void put(char c) { if (_len == sizeof(_buf)) flush(); _buf[_len++] = c; }
  void flush() { if (_len) { server.sendContent(_buf, _len); _len = 0; } }
  char   _buf[512];
  size_t _len = 0;
};
}

static const char* typeName(nvs_type_t t) {
  switch (t) {
    case NVS_TYPE_U8:  return "u8";  case NVS_TYPE_I8:  return "i8";
    case NVS_TYPE_U16: return "u16"; case NVS_TYPE_I16: return "i16";
    case NVS_TYPE_U32: return "u32"; case NVS_TYPE_I32: return "i32";
    case NVS_TYPE_U64: return "u64"; case NVS_TYPE_I64: return "i64";
    case NVS_TYPE_STR: return "str"; case NVS_TYPE_BLOB: return "blob";
    default: return nullptr;
  }
}

/** @brief Einen Eintrag als  "key":["typ",wert]  ausgeben. false = uebersprungen. */
static bool printEntry(Out &out, nvs_handle_t h, const char* key, nvs_type_t type, bool first) {
  const char* tn = typeName(type);
  if (!tn) return false;
  // Zahlen zuerst lesen, damit bei einem Lesefehler nichts Halbes in der Datei steht
  long long sv = 0; unsigned long long uv = 0; bool isSigned = false; esp_err_t err = ESP_OK;
  String strVal; uint8_t *blob = nullptr; size_t blobLen = 0;
  switch (type) {
    case NVS_TYPE_U8:  { uint8_t v;  err = nvs_get_u8(h, key, &v);  uv = v; break; }
    case NVS_TYPE_U16: { uint16_t v; err = nvs_get_u16(h, key, &v); uv = v; break; }
    case NVS_TYPE_U32: { uint32_t v; err = nvs_get_u32(h, key, &v); uv = v; break; }
    case NVS_TYPE_U64: { uint64_t v; err = nvs_get_u64(h, key, &v); uv = v; break; }
    case NVS_TYPE_I8:  { int8_t v;   err = nvs_get_i8(h, key, &v);  sv = v; isSigned = true; break; }
    case NVS_TYPE_I16: { int16_t v;  err = nvs_get_i16(h, key, &v); sv = v; isSigned = true; break; }
    case NVS_TYPE_I32: { int32_t v;  err = nvs_get_i32(h, key, &v); sv = v; isSigned = true; break; }
    case NVS_TYPE_I64: { int64_t v;  err = nvs_get_i64(h, key, &v); sv = v; isSigned = true; break; }
    case NVS_TYPE_STR: {
      size_t len = 0;
      err = nvs_get_str(h, key, nullptr, &len);
      if (err == ESP_OK && len > 0) {
        char *buf = (char*)malloc(len);
        if (!buf) return false;
        err = nvs_get_str(h, key, buf, &len);
        if (err == ESP_OK) strVal = buf;
        free(buf);
      }
      break;
    }
    case NVS_TYPE_BLOB: {
      err = nvs_get_blob(h, key, nullptr, &blobLen);
      if (err != ESP_OK || blobLen > BACKUP_MAX_BLOB) return false;
      blob = (uint8_t*)malloc(blobLen ? blobLen : 1);
      if (!blob) return false;
      err = nvs_get_blob(h, key, blob, &blobLen);
      break;
    }
    default: return false;
  }
  if (err != ESP_OK) { free(blob); return false; }

  if (!first) out.print(",");
  out.print("\n    "); out.printStr(key); out.print(": [\""); out.print(tn); out.print("\", ");
  if (type == NVS_TYPE_STR) {
    out.printStr(strVal.c_str());
  } else if (type == NVS_TYPE_BLOB) {
    out.print("\"");
    static const char HEX_DIGITS[] = "0123456789abcdef";
    char two[3] = {0, 0, 0};
    for (size_t i = 0; i < blobLen; i++) {
      two[0] = HEX_DIGITS[blob[i] >> 4]; two[1] = HEX_DIGITS[blob[i] & 0x0F];
      out.print(two);
    }
    out.print("\"");
    free(blob);
  } else if (isSigned) {
    out.printNum(sv);
  } else {
    out.printUNum(uv);
  }
  out.print("]");
  return true;
}

static String euro(int cents) { String e = centsToEurStr(cents); e.replace('.', ','); return e + " \u20AC"; }

/** @brief Lesbarer Teil: aktive Werte (auch Standardwerte, die nie gespeichert wurden). Beim Wiederherstellen ignoriert. */
static void printReadable(Out &out, bool withSecrets) {
  out.print(",\n  \"lesbar\": {\n    \"hinweis\": ");
  out.printStr("Nur zur Ansicht. Wiederhergestellt wird aus dem Teil \"nvs\".");

  out.print(",\n    \"muenzen\": {");
  bool first = true;
  for (int i = 1; i < 7; i++) {
    if (pulseValues[i] <= 0) continue;
    char k[16]; snprintf(k, sizeof(k), "%d Impulse", i);
    out.print(first ? "\n      " : ",\n      "); first = false;
    out.printStr(k); out.print(": "); out.printStr(euro(pulseValues[i]).c_str());
  }
  out.print(first ? "}" : "\n    }");

  out.print(",\n    \"scheine\": {");
  first = true;
  for (int i = 1; i < 17; i++) {
    if (billValues[i] <= 0) continue;
    char k[16]; snprintf(k, sizeof(k), "%d Impulse", i);
    out.print(first ? "\n      " : ",\n      "); first = false;
    out.printStr(k); out.print(": "); out.printStr(euro(billValues[i] * 100).c_str());
  }
  out.print(first ? "}" : "\n    }");

  out.print(",\n    \"faecher_anzahl\": "); out.printNum(activeSlots);
  out.print(",\n    \"geldfach\": ");
  if (cashSlotIndex >= 0) out.printNum(cashSlotIndex + 1); else out.printStr("keins");
  out.print(",\n    \"faecher\": [");
  for (int i = 0; i < activeSlots; i++) {
    out.print(i ? ",\n      " : "\n      ");
    out.print("{\"fach\": "); out.printNum(i + 1);
    out.print(", \"preis\": "); out.printStr(euro(slotPriceCents[i]).c_str());
    out.print(", \"voll\": "); out.print(slotAvailable[i] ? "true" : "false");
    if (slotLocked[i])   out.print(", \"gesperrt\": true");
    if (slotIsPickup[i]) out.print(", \"abholfach\": true");
    out.print("}");
  }
  out.print(activeSlots ? "\n    ]" : "]");

  out.print(",\n    \"einstellungen\": {");
  for (size_t i = 0; i < SETTINGS_COUNT; i++) {
    const SettingDef &d = SETTINGS[i];
    out.print(i ? ",\n      " : "\n      ");
    out.printStr(d.nvsKey); out.print(": ");
    switch (d.type) {
      case SetType::MS:      { String v = String(*(unsigned long*)d.value) + " ms"; out.printStr(v.c_str()); break; }
      case SetType::SECONDS: { String v = String(*(unsigned long*)d.value / 1000UL) + " s"; out.printStr(v.c_str()); break; }
      case SetType::EURO:    out.printStr(euro(*(int*)d.value).c_str()); break;
      case SetType::INT:     out.printNum(*(int*)d.value); break;
      case SetType::BOOL:    out.printStr(*(bool*)d.value ? "an" : "aus"); break;
      case SetType::TEXT:
        if (keyIn(d.nvsKey, BACKUP_SECRET_KEYS) && !withSecrets) out.printStr("(nicht gesichert)");
        else out.printStr(((String*)d.value)->c_str());
        break;
    }
  }
  out.print("\n    }\n  }");
}

/** @brief Einstellungen, die nie gespeichert wurden (Standardwerte), mit ihrem aktiven Wert in "nvs" ergaenzen. */
static int printMissingDefaults(Out &out, int count, bool withSecrets) {
  preferences.begin(NVS_NAMESPACE, true);
  for (size_t i = 0; i < SETTINGS_COUNT; i++) {
    const SettingDef &d = SETTINGS[i];
    if (preferences.isKey(d.nvsKey)) continue;
    if (!withSecrets && keyIn(d.nvsKey, BACKUP_SECRET_KEYS)) continue;
    out.print(count ? ",\n    " : "\n    ");
    out.printStr(d.nvsKey);
    switch (d.type) {
      case SetType::MS:
      case SetType::SECONDS: out.print(": [\"u32\", "); out.printUNum(*(unsigned long*)d.value); break;
      case SetType::INT:
      case SetType::EURO:    out.print(": [\"i32\", "); out.printNum(*(int*)d.value); break;
      case SetType::BOOL:    out.print(": [\"u8\", ");  out.printNum(*(bool*)d.value ? 1 : 0); break;
      case SetType::TEXT:    out.print(": [\"str\", "); out.printStr(((String*)d.value)->c_str()); break;
    }
    out.print("]");
    count++;
  }
  // Impuls-Zuordnung: als Block wie in payment-config gespeichert (int32, little endian)
  struct { const char* key; const int* vals; size_t n; } maps[] = {
    { "coinPulses", pulseValues, 7 }, { "billPulses", billValues, 17 },
  };
  for (auto &m : maps) {
    if (preferences.isKey(m.key)) continue;
    out.print(count ? ",\n    " : "\n    ");
    out.printStr(m.key); out.print(": [\"blob\", \"");
    static const char HEX_DIGITS[] = "0123456789abcdef";
    const uint8_t *b = (const uint8_t*)m.vals;
    char two[3] = {0, 0, 0};
    for (size_t j = 0; j < m.n * sizeof(int); j++) {
      two[0] = HEX_DIGITS[b[j] >> 4]; two[1] = HEX_DIGITS[b[j] & 0x0F];
      out.print(two);
    }
    out.print("\"]");
    count++;
  }
  preferences.end();
  return count;
}

void handleBackupDownload() {
  if (!requireAuth()) return;
  bool withSecrets = server.arg("secrets") == "1";

  nvs_handle_t h;
  if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &h) != ESP_OK) {
    webReply(500, "FEHLER: Einstellungen konnten nicht gelesen werden.");
    return;
  }

  String fname = "hanimat-einstellungen-" + deviceHostname + ".json";
  server.sendHeader("Content-Disposition", "attachment; filename=\"" + fname + "\"");
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json; charset=UTF-8", "");

  Out out;
  out.print("{\n  \"hanimat_backup\": "); out.printNum(BACKUP_FORMAT);
  out.print(",\n  \"firmware\": "); out.printStr(FIRMWARE_VERSION);
  out.print(",\n  \"hostname\": "); out.printStr(deviceHostname.c_str());
  out.print(",\n  \"secrets\": "); out.print(withSecrets ? "true" : "false");
  printReadable(out, withSecrets);
  out.print(",\n  \"nvs\": {");

  int count = 0;
  nvs_iterator_t it = nvs_entry_find(NVS_DEFAULT_PART_NAME, NVS_NAMESPACE, NVS_TYPE_ANY);
  while (it != nullptr) {
    nvs_entry_info_t info;
    nvs_entry_info(it, &info);
    it = nvs_entry_next(it); // gibt den Iterator am Ende selbst frei (IDF 4.4)
    if (keyIn(info.key, BACKUP_SKIP_KEYS)) continue;
    if (!withSecrets && keyIn(info.key, BACKUP_SECRET_KEYS)) continue;
    if (printEntry(out, h, info.key, info.type, count == 0)) count++;
    feedWatchdog();
  }
  nvs_close(h);
  count = printMissingDefaults(out, count, withSecrets);
  out.print("\n  }\n}\n");
  out.end();
  logEventf("Web: Einstellungen gesichert (%d Werte, Zugangsdaten %s).", count, withSecrets ? "mit" : "ohne");
}

static int hexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

/** @brief Einen Eintrag schreiben. Liefert ESP_OK, ESP_ERR_INVALID_ARG bei kaputtem Eintrag. */
static esp_err_t writeEntry(nvs_handle_t h, const char* key, JsonArrayConst e) {
  if (e.size() != 2 || !e[0].is<const char*>()) return ESP_ERR_INVALID_ARG;
  const char* t = e[0];
  JsonVariantConst v = e[1];
  if (strcmp(t, "str") == 0) {
    if (!v.is<const char*>()) return ESP_ERR_INVALID_ARG;
    return nvs_set_str(h, key, v.as<const char*>());
  }
  if (strcmp(t, "blob") == 0) {
    if (!v.is<const char*>()) return ESP_ERR_INVALID_ARG;
    const char* hex = v.as<const char*>();
    size_t n = strlen(hex);
    if (n % 2 || n / 2 > BACKUP_MAX_BLOB) return ESP_ERR_INVALID_ARG;
    uint8_t *buf = (uint8_t*)malloc(n / 2 ? n / 2 : 1);
    if (!buf) return ESP_ERR_NO_MEM;
    for (size_t i = 0; i < n / 2; i++) {
      int hi = hexNibble(hex[2 * i]), lo = hexNibble(hex[2 * i + 1]);
      if (hi < 0 || lo < 0) { free(buf); return ESP_ERR_INVALID_ARG; }
      buf[i] = (uint8_t)((hi << 4) | lo);
    }
    esp_err_t err = nvs_set_blob(h, key, buf, n / 2);
    free(buf);
    return err;
  }
  if (!v.is<long long>() && !v.is<unsigned long long>()) return ESP_ERR_INVALID_ARG;
  long long s = v.as<long long>();
  unsigned long long u = v.as<unsigned long long>();
  if (strcmp(t, "u8") == 0)  return s >= 0 && s <= 0xFF       ? nvs_set_u8(h, key, (uint8_t)s)   : ESP_ERR_INVALID_ARG;
  if (strcmp(t, "u16") == 0) return s >= 0 && s <= 0xFFFF     ? nvs_set_u16(h, key, (uint16_t)s) : ESP_ERR_INVALID_ARG;
  if (strcmp(t, "u32") == 0) return s >= 0 && s <= 0xFFFFFFFFLL ? nvs_set_u32(h, key, (uint32_t)s) : ESP_ERR_INVALID_ARG;
  if (strcmp(t, "u64") == 0) return nvs_set_u64(h, key, (uint64_t)u);
  if (strcmp(t, "i8") == 0)  return s >= INT8_MIN && s <= INT8_MAX   ? nvs_set_i8(h, key, (int8_t)s)   : ESP_ERR_INVALID_ARG;
  if (strcmp(t, "i16") == 0) return s >= INT16_MIN && s <= INT16_MAX ? nvs_set_i16(h, key, (int16_t)s) : ESP_ERR_INVALID_ARG;
  if (strcmp(t, "i32") == 0) return s >= INT32_MIN && s <= INT32_MAX ? nvs_set_i32(h, key, (int32_t)s) : ESP_ERR_INVALID_ARG;
  if (strcmp(t, "i64") == 0) return nvs_set_i64(h, key, (int64_t)s);
  return ESP_ERR_INVALID_ARG;
}

void handleBackupRestore() {
  if (!requireAuth()) return;
  if (dispenseJob.active || isSumUpTransactionActive || otaUpdateInProgress) {
    webReply(409, "Kauf/Zahlung läuft gerade – bitte kurz warten.");
    return;
  }
  const String &body = server.arg("plain");
  if (body.length() == 0 || body.length() > BACKUP_MAX_BODY) {
    webReply(400, "FEHLER: Keine gültige Sicherungsdatei.");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, body) != DeserializationError::Ok ||
      doc["hanimat_backup"].as<int>() != BACKUP_FORMAT || !doc["nvs"].is<JsonObjectConst>()) {
    webReply(400, "FEHLER: Keine gültige Sicherungsdatei.");
    return;
  }

  nvs_handle_t h;
  if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h) != ESP_OK) {
    webReply(500, "FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).");
    return;
  }
  int ok = 0, bad = 0, failed = 0;
  String failedKeys;
  for (JsonPairConst kv : doc["nvs"].as<JsonObjectConst>()) {
    const char* key = kv.key().c_str();
    if (strlen(key) == 0 || strlen(key) >= NVS_KEY_NAME_MAX_SIZE) { bad++; continue; }
    if (keyIn(key, BACKUP_SKIP_KEYS)) continue;
    if (!kv.value().is<JsonArrayConst>()) { bad++; continue; }
    esp_err_t err = writeEntry(h, key, kv.value().as<JsonArrayConst>());
    if (err == ESP_OK) ok++;
    else if (err == ESP_ERR_INVALID_ARG) bad++;
    else { failed++; if (failedKeys.length() < 60) { failedKeys += failedKeys.length() ? ", " : ""; failedKeys += key; } }
    feedWatchdog();
  }
  esp_err_t cerr = nvs_commit(h);
  nvs_close(h);

  logEventf("Web: Einstellungen aus Datei (%s) wiederhergestellt: %d Werte, %d ungueltig, %d nicht gespeichert%s%s.",
            doc["firmware"] | "?", ok, bad, failed, failed ? " - " : "", failedKeys.c_str());
  if (cerr != ESP_OK || ok == 0) {
    webReply(500, "FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).");
    return;
  }
  if (failed > 0) {
    webReply(200, "Teilweise wiederhergestellt – %1 Werte nicht gespeichert (NVS-Speicher voll?). Der Automat startet neu.",
             String(failed), "", REPLY_RESTART);
  } else {
    webReply(200, "Einstellungen wiederhergestellt (%1 Werte). Der Automat startet neu.", String(ok), "", REPLY_RESTART);
  }
  delay(500);
  safeRestart("Einstellungen wiederhergestellt (Webif)");
}
