// =================================================================
//  WEBOBERFLAECHE: Routen, Anmeldung, Formular-Handler, JSON-API (siehe web.h)
//  Updates (online, Datei-Upload) stehen in web_update.cpp.
// =================================================================
#include "web.h"
#include "backup.h"
#include <LittleFS.h>
#include <WiFi.h>
#include "state.h"
#include "settings.h"
#include "log.h"
#include "util.h"
#include "i18n.h"
#include "audio.h"
#include "display.h"
#include "relay.h"
#include "payment.h"
#include "keypad.h"
#include "status.h"
#include "slots.h"
#include "network.h"
#include "wg_tunnel.h"

WebServer server(80);

// --- Sitzung & Schutz gegen Passwort-Raten ---
static String        activeSessionToken = ""; // leer = niemand angemeldet
static uint32_t      activeSessionIp    = 0;  // IP der aktiven Sitzung (Sperre einer anderen IP beendet sie nicht)

/**
 * @brief Fehlversuche je Client-IP. Eine Sperre gilt nur fuer die IP, von der die Fehlversuche kamen -
 *        sonst koennte jeder im WLAN den Admin aussperren. Kleine Tabelle: ist sie voll, wird der am
 *        laengsten nicht gesehene, nicht gesperrte Eintrag ersetzt.
 */
struct LoginGuard {
  uint32_t      ip;         // 0 = frei
  uint8_t       fails;      // Fehlversuche seit der letzten Sperre
  uint8_t       lockLevel;  // bisherige Sperren -> Dauer verdoppelt sich jedes Mal
  bool          locked;
  unsigned long lockStart;
  unsigned long lockMs;
  unsigned long lastSeen;
};
static const int           LOGIN_GUARD_SLOTS     = 4;
static const unsigned long LOGIN_LOCKOUT_MAX_MS  = 60UL * 60UL * 1000UL;        // laengste Sperre: 1 h
static const unsigned long LOGIN_GUARD_FORGET_MS = 24UL * 60UL * 60UL * 1000UL; // nach 1 Tag Ruhe vergessen
static LoginGuard          loginGuards[LOGIN_GUARD_SLOTS] = {};

// =================================================================
//  GESTUECKELTE ANTWORTEN (gegen Heap-Fragmentierung)
//  Grosse JSON-/Text-Antworten werden in einem Puffer auf dem Stack gesammelt und als
//  HTTP-Chunks gesendet, statt sie als einen grossen String im Heap zusammenzubauen.
//  Viele wiederholte grosse String-Allokationen zerstueckeln den Heap auf Dauer.
// =================================================================
class ChunkedResponse {
public:
  ChunkedResponse(int code, const char* contentType) {
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(code, contentType, "");
  }

  void print(const char* s) {
    while (*s) {
      if (_len == sizeof(_buf)) flush();
      _buf[_len++] = *s++;
    }
  }
  void print(const String &s) { print(s.c_str()); }
  void printNum(long v)       { char tmp[16]; snprintf(tmp, sizeof(tmp), "%ld", v); print(tmp); }
  void printBool(bool b)      { print(b ? "true" : "false"); }

  /** @brief Gibt s als JSON-String in Anfuehrungszeichen aus (escaped Anfuehrungszeichen, Backslash, Zeilenumbruch). */
  void printJsonString(const char* s) {
    print("\"");
    for (; *s; s++) {
      char c = *s;
      if (c == '"')       print("\\\"");
      else if (c == '\\') print("\\\\");
      else if (c == '\n') print("\\n");
      else if ((unsigned char)c < 0x20) continue; // uebrige Steuerzeichen weglassen
      else { char one[2] = { c, 0 }; print(one); }
    }
    print("\"");
  }
  void printJsonString(const String &s) { printJsonString(s.c_str()); }

  /** @brief Rohdaten (z.B. Dateiinhalt) anhaengen. */
  void write(const uint8_t *data, size_t len) {
    while (len > 0) {
      if (_len == sizeof(_buf)) flush();
      size_t n = min(len, sizeof(_buf) - _len);
      memcpy(_buf + _len, data, n);
      _len += n; data += n; len -= n;
    }
  }

  /** @brief Rest senden und Antwort abschliessen (leerer Chunk). Genau einmal aufrufen. */
  void end() {
    flush();
    server.sendContent("");
  }

private:
  void flush() {
    if (_len > 0) { server.sendContent(_buf, _len); _len = 0; }
  }
  char   _buf[1024];
  size_t _len = 0;
};

// =================================================================
//  ANTWORTEN
// =================================================================
String jsonEscape(const String &s) {
  String out;
  out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if      (c == '"')  out += "\\\"";
    else if (c == '\\') out += "\\\\";
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else if (c == '\t') out += "\\t";
    else if ((unsigned char)c < 0x20) {
      char u[8];
      snprintf(u, sizeof(u), "\\u%04x", (unsigned)(unsigned char)c);
      out += u;
    }
    else out += c;
  }
  return out;
}

static String htmlEscape(const String &s) {
  String out;
  out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if      (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else if (c == '&') out += "&amp;";
    else               out += c;
  }
  return out;
}

static bool isAjaxRequest() {
  return server.header("X-Hanimat-Ajax") == "1" || server.uri().startsWith("/api/");
}

/** @brief webReply() mit zweitem Platzhalter "%2" (arg2). */
static void webReply2(int code, const char* msg, const String& arg, const String& arg2,
                      const char* page = "", uint8_t flags = 0) {
  if (isAjaxRequest()) {
    String json = "{\"ok\":";
    json += (code < 400) ? "true" : "false";
    json += ",\"msg\":\"" + jsonEscape(msg) + "\"";
    if (arg.length() > 0)     json += ",\"arg\":\"" + jsonEscape(arg) + "\"";
    if (arg2.length() > 0)    json += ",\"arg2\":\"" + jsonEscape(arg2) + "\"";
    if (flags & REPLY_RESTART) json += ",\"restart\":true";
    if (flags & REPLY_RELOAD)  json += ",\"reload\":true";
    json += "}";
    server.send(code, "application/json", json);
    return;
  }
  // Rueckfallebene (ohne JavaScript / altes WebIF): kurze Seite mit Weiterleitung
  String text = msg;
  text.replace("%1", arg);
  text.replace("%2", arg2);
  int delaySec = (flags & REPLY_RESTART) ? 10 : (code < 400 ? 2 : 5);
  String html =
    "<!DOCTYPE html><html><head><meta charset='UTF-8'>"
    "<meta name='viewport' content='width=device-width, initial-scale=1'>"
    "<meta http-equiv='refresh' content='" + String(delaySec) + ";url=/#" + page + "'>"
    "<style>body{font-family:system-ui,sans-serif;background:#0F1115;color:#fff;display:flex;align-items:center;"
    "justify-content:center;min-height:100vh;margin:0;padding:1rem;box-sizing:border-box}"
    ".box{max-width:420px;text-align:center;padding:2rem;background:#1C1F26;border-radius:16px;border:1px solid #2D3139}"
    "p{color:#9CA3AF}</style></head><body><div class='box'><h2 style='color:" +
    String(code < 400 ? "#FF9F1C" : "#e74c3c") + "'>HANIMAT</h2><p>" + htmlEscape(text) + "</p></div></body></html>";
  server.send(code, "text/html", html);
}

void webReply(int code, const char* msg, const String& arg, const char* page, uint8_t flags) {
  webReply2(code, msg, arg, String(), page, flags);
}

// =================================================================
//  SITZUNG
// =================================================================

/** @brief Liest den HANIMAT_SESSION-Cookie aus dem aktuellen Request ("" wenn keiner da ist). */
static String getSessionCookie() {
  String cookie = server.header("Cookie");
  int idx = cookie.indexOf("HANIMAT_SESSION=");
  if (idx < 0) return "";
  idx += 16; // Laenge von "HANIMAT_SESSION="
  int end = cookie.indexOf(';', idx);
  return (end < 0) ? cookie.substring(idx) : cookie.substring(idx, end);
}

bool isAuth() {
  if (activeSessionToken.length() == 0) return false;
  return getSessionCookie() == activeSessionToken;
}

bool requestFromOwnPage() {
  // Eigener Header: fremde Seiten koennen ihn nur mit CORS-Freigabe setzen, die der Automat nie gibt
  if (server.header("X-Hanimat-Ajax") == "1") return true;
  // Klassisches Formular (z.B. Datei-Upload eines alten WebIF): Browser schicken bei POST den Ursprung mit
  String origin = server.header("Origin");
  String host   = server.hostHeader();
  if (origin.length() == 0 || host.length() == 0) return false;
  return origin.equalsIgnoreCase("http://" + host) || origin.equalsIgnoreCase("https://" + host);
}

bool requireAuth(bool countsAsActivity) {
  if (!isAuth()) {
    webReply(401, "Nicht angemeldet - bitte neu einloggen.");
    return false;
  }
  // CSRF-Schutz: alles ausser GET aendert etwas -> nur von der eigenen Weboberflaeche annehmen
  if (server.method() != HTTP_GET && !requestFromOwnPage()) {
    logf("Web: %s ohne gueltige Herkunft abgelehnt (CSRF-Schutz).", server.uri().c_str());
    webReply(403, "Anfrage abgelehnt (Sicherheitsprüfung). Bitte die Seite neu laden und erneut versuchen.");
    return false;
  }
  if (countsAsActivity) lastActivityTimeWeb = millis();
  return true;
}

/** @brief Zufaelliger Sitzungs-Schluessel (16 Hex-Zeichen) aus dem Hardware-Zufallsgenerator. */
static String generateSessionToken() {
  char buf[17];
  snprintf(buf, sizeof(buf), "%08X%08X", (unsigned int)esp_random(), (unsigned int)esp_random());
  return String(buf);
}

/** @brief IP des aktuellen Anfragenden (0 = unbekannt). */
static uint32_t clientIp() {
  return (uint32_t)server.client().remoteIP();
}

/** @brief Eintrag der Fehlversuch-Tabelle fuer eine IP; mit create=true wird notfalls einer angelegt. */
static LoginGuard* findLoginGuard(uint32_t ip, bool create) {
  unsigned long now = millis();
  for (LoginGuard &g : loginGuards) {
    if (ip == 0 || g.ip != ip) continue;
    // Lange nichts passiert und nicht gesperrt: alte Fehlversuche vergessen
    if (!g.locked && now - g.lastSeen > LOGIN_GUARD_FORGET_MS) { g.fails = 0; g.lockLevel = 0; }
    return &g;
  }
  if (!create) return nullptr;
  LoginGuard *victim = nullptr;
  for (LoginGuard &g : loginGuards) {
    if (g.ip == 0) { victim = &g; break; }
    if (g.locked && now - g.lockStart < g.lockMs) continue; // laufende Sperre nicht verdraengen
    if (!victim || now - g.lastSeen > now - victim->lastSeen) victim = &g;
  }
  if (!victim) { // alle gesperrt: den am laengsten nicht gesehenen ersetzen
    victim = &loginGuards[0];
    for (LoginGuard &g : loginGuards) {
      if (now - g.lastSeen > now - victim->lastSeen) victim = &g;
    }
  }
  *victim = LoginGuard{};
  victim->ip       = ip;
  victim->lastSeen = now;
  return victim;
}

/** @brief Ist diese IP gesperrt? Startzeit + Dauer statt Endzeitpunkt: ueberlaufsicher nach 49,7 Tagen. */
static bool isLoginLocked(uint32_t ip, unsigned long *secsLeft = nullptr) {
  LoginGuard *g = findLoginGuard(ip, false);
  if (!g || !g->locked) return false;
  unsigned long elapsed = millis() - g->lockStart;
  if (elapsed >= g->lockMs) { g->locked = false; return false; }
  if (secsLeft) *secsLeft = (g->lockMs - elapsed + 999UL) / 1000UL;
  return true;
}

/** @brief Richtiges Passwort: Fehlversuche dieser IP vergessen. */
static void clearLoginFailures(uint32_t ip) {
  LoginGuard *g = findLoginGuard(ip, false);
  if (g) { g->fails = 0; g->lockLevel = 0; g->locked = false; }
}

/**
 * @brief Zaehlt einen falschen Passwort-Versuch (Login, Geldfach, Passwortwechsel) fuer die IP des
 *        Anfragenden. Nach LOGIN_MAX_FAILS wird nur diese IP gesperrt: 5 Minuten, jede weitere Sperre
 *        doppelt so lang (max. 1 h). Die aktive Sitzung endet nur, wenn sie zu dieser IP gehoert.
 * @return Sperrdauer in Minuten, wenn damit die Sperre ausgeloest wurde, sonst 0.
 */
static unsigned long registerPasswordFailure(const char* where) {
  uint32_t ip = clientIp();
  String ipStr = IPAddress(ip).toString();
  LoginGuard *g = findLoginGuard(ip, true);
  g->lastSeen = millis();
  g->fails++;
  logEventf("Web: %s - falsches Passwort von %s (%d/%d).", where, ipStr.c_str(), g->fails, LOGIN_MAX_FAILS);
  if (g->fails < LOGIN_MAX_FAILS) return 0;

  unsigned long lockMs = LOGIN_LOCKOUT_MS << (g->lockLevel < 4 ? g->lockLevel : 4);
  if (lockMs > LOGIN_LOCKOUT_MAX_MS) lockMs = LOGIN_LOCKOUT_MAX_MS;
  g->fails     = 0;
  if (g->lockLevel < 255) g->lockLevel++;
  g->locked    = true;
  g->lockStart = millis();
  g->lockMs    = lockMs;
  unsigned long minutes = lockMs / 60000UL;
  if (activeSessionToken.length() > 0 && activeSessionIp == ip) {
    activeSessionToken = "";
    activeSessionIp    = 0;
    logEvent("Web: Sitzung wegen Fehlversuchen beendet.");
  }
  logEventf("Web: Zu viele Fehlversuche von %s - Login fuer %lu Minuten gesperrt.", ipStr.c_str(), minutes);
  if (telegramNotifyBruteForce) {
    String detail = String(where) + ", " + ipStr + ", " + String(minutes) + " min";
    sendTelegramMessage(trf(T_BRUTE_FORCE, detail.c_str(), FIRMWARE_VERSION), true);
  }
  return minutes;
}

void webLoop() {
  server.handleClient();
  if (activeSessionToken.length() > 0 && millis() - lastActivityTimeWeb > WEB_TIMEOUT) {
    activeSessionToken = "";
    activeSessionIp    = 0;
    logMessage("Web: Sitzung wegen Inaktivitaet beendet.");
  }
}

// =================================================================
//  EINGABEPRUEFUNG FUER FORMULARE
//  min/max im Browser sind nur Komfort - der ESP prueft jeden Wert selbst.
//  Leere/ungueltige Felder aendern den bisherigen Wert NICHT (frueher: toInt("") = 0).
// =================================================================

/** @brief Liest ein Ganzzahl-Feld. false bei fehlend, leer, nicht numerisch oder ausserhalb [lo, hi]. */
static bool readIntArg(const char* name, long lo, long hi, long &out) {
  if (!server.hasArg(name)) return false;
  String s = server.arg(name);
  s.trim();
  if (s.length() == 0) return false;
  char *end = nullptr;
  long v = strtol(s.c_str(), &end, 10);
  if (*end != '\0' || v < lo || v > hi) return false;
  out = v;
  return true;
}

/** @brief Liest einen Euro-Betrag ("5", "5.50", "5,50", auch negativ) als Cent - siehe parseEuroCents() in logic.h. */
static bool readEuroCentsArg(const char* name, long loCents, long hiCents, long &outCents) {
  if (!server.hasArg(name)) return false;
  return parseEuroCents(server.arg(name).c_str(), loCents, hiCents, outCents);
}

/** @brief Fach-Index aus dem Feld "slot" (0-basiert). false bei fehlend/ungueltig - Antwort ist dann gesendet. */
static bool readSlotArg(int &slot) {
  long v;
  if (!readIntArg("slot", 0, activeSlots - 1, v)) {
    webReply(400, "Ungültiges Fach.");
    return false;
  }
  slot = (int)v;
  return true;
}

static void addRejected(String &list, const char* name) {
  if (list.length() > 0) list += ", ";
  list += name;
}

/**
 * @brief Webif-Formulare tragen ein Feld "cfg_loaded", das app.js erst nach dem Befuellen aus
 *        /api/config auf "1" setzt. Sonst wuerde ein leeres Formular alles ueberschreiben
 *        (Checkboxen als "aus", Zahlen als 0). Fehlt das Feld (alte WebIF-Version), wird normal geprueft.
 * @return true, wenn abgelehnt (Antwort ist bereits gesendet).
 */
static bool rejectUnloadedConfigForm(const char* page) {
  if (!server.hasArg("cfg_loaded") || server.arg("cfg_loaded") == "1") return false;
  logEvent("Web: Speichern abgelehnt - Formular war nicht vollstaendig geladen.");
  webReply(409, "Einstellungen waren nicht vollständig geladen – es wurde NICHTS gespeichert. Bitte Seite neu laden.", "", page);
  return true;
}

/** @brief Antwort nach dem Speichern, ggf. mit Liste der nicht uebernommenen Felder. */
static void sendSaveResult(const String &rejected, const char* page) {
  if (rejected.length() == 0) {
    webReply(200, "Gespeichert.", "", page);
    return;
  }
  logEventf("Web: Leere/ungueltige Eingaben nicht uebernommen: %s", rejected.c_str());
  webReply(200, "Gespeichert – diese Felder waren leer oder ungültig und wurden NICHT übernommen: %1", rejected, page);
}

/** @brief Waehrend eines Kaufs/einer Kartenzahlung keine Fach-Struktur aendern. Sendet 409. */
static bool rejectWhileSelling() {
  if (!dispenseJob.active && !isSumUpTransactionActive) return false;
  webReply(409, "Kauf/Zahlung läuft gerade – bitte kurz warten.");
  return true;
}

/**
 * @brief Liefert eine Web-Datei aus LittleFS. Bevorzugt die gzip-Variante (path + ".gz", wird von
 *        tools/gzip_data.py beim Build erzeugt) - streamFile() setzt dann "Content-Encoding: gzip".
 *        Faellt auf die unkomprimierte Datei zurueck (aeltere WebIF-Images).
 * @return false, wenn keine der beiden Dateien existiert (es wurde noch nichts gesendet).
 */
static bool streamAsset(const char* path, const char* contentType) {
  String gzPath = String(path) + ".gz";
  File f = LittleFS.open(LittleFS.exists(gzPath) ? gzPath.c_str() : path, "r");
  if (!f) return false;
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.streamFile(f, contentType);
  f.close();
  return true;
}

/** @brief Liefert das Dashboard-JavaScript aus LittleFS (/app.js). */
static void handleAppJs() {
  if (!streamAsset("/app.js", "text/javascript; charset=UTF-8")) {
    server.send(404, "text/plain", "app.js not found on LittleFS");
  }
}

static void handleStyleCss() {
  if (!streamAsset("/style.css", "text/css; charset=UTF-8")) {
    server.send(404, "text/plain", "style.css not found on LittleFS");
  }
}

// =================================================================
//  API HANDLER: /api/status — liefert Live-Daten als JSON
// =================================================================
static void handleApiStatus() {
  if (!requireAuth(!server.hasArg("poll"))) return; // ?poll=1: automatische Aktualisierung

  // Uptime berechnen
  unsigned long sec = millis() / 1000;
  unsigned long m = sec / 60; sec %= 60;
  unsigned long h = m / 60; m %= 60;
  unsigned long d = h / 24; h %= 24;
  char uptime[32];
  snprintf(uptime, sizeof(uptime), "%lud %02lu:%02lu:%02lu", d, h, m, sec);

  int totalSalesAll = 0;
  for (int i = 0; i < activeSlots; i++) totalSalesAll += slotSalesCount[i];

  // Gestueckelt senden statt einen grossen String zu bauen (Dashboard fragt regelmaessig ab)
  ChunkedResponse out(200, "application/json");
  out.print("{\"version\":");          out.printJsonString(FIRMWARE_VERSION);
  out.print(",\"fsVersion\":");        out.printJsonString(installedFsVersion);
  out.print(",\"ip\":");               out.printJsonString(WiFi.localIP().toString());
  out.print(",\"hostname\":");         out.printJsonString(deviceHostname); // Webif: http://<name>.local
  out.print(",\"heapKb\":");           out.printNum(ESP.getFreeHeap() / 1024);
  out.print(",\"minHeapKb\":");        out.printNum(ESP.getMinFreeHeap() / 1024);
  out.print(",\"maxBlockKb\":");       out.printNum(ESP.getMaxAllocHeap() / 1024);
  out.print(",\"uptime\":");           out.printJsonString(uptime);
  out.print(",\"creditEur\":");        out.printJsonString(centsToEurStr(creditCents));
  out.print(",\"activeSlots\":");      out.printNum(activeSlots);
  out.print(",\"crashCount\":");       out.printNum(crashCount);
  out.print(",\"unexpectedReset\":");  out.printBool(wasUnexpectedReset);
  out.print(",\"resetReason\":");      out.printJsonString(lastResetReason);
  out.print(",\"cashBoxEur\":");       out.printJsonString(centsToEurStr(cashBoxCents));
  out.print(",\"totalRevenueEur\":");  out.printJsonString(centsToEurStr(totalRevenueCents));
  out.print(",\"totalSales\":");       out.printNum(totalSalesAll);
  int nvsUsed = 0, nvsUsable = 0;
  if (getNvsUsage(nvsUsed, nvsUsable)) {
    out.print(",\"nvsUsed\":");        out.printNum(nvsUsed);
    out.print(",\"nvsUsable\":");      out.printNum(nvsUsable);
  }
  out.print(",\"nvsWriteErrors\":");   out.printNum(nvsWriteErrorCount);
  out.print(",\"cashSlot\":");         out.printNum(cashSlotIndex + 1); // 1-basiert, 0 = keins
  // Hinweis-Balken im Dashboard, solange das Standard-Passwort aktiv ist (kein Zwang)
  out.print(",\"defaultPassword\":");  out.printBool(savedPassword == DEFAULT_PASSWORD);
  // Fernzugriff (WireGuard): nur wenn eingeschaltet - fehlt "wg", zeigt das Webif "Aus"
  if (wgEnabled) {
    static const char* const WG_STATE_NAMES[] = { "off", "wait_wifi", "wait_time", "resolving", "connecting", "up", "error" };
    WgStatus wg = wgTunnelStatus();
    out.print(",\"wg\":{\"state\":"); out.printJsonString(WG_STATE_NAMES[(int)wg.state]);
    out.print(",\"ip\":");          out.printJsonString(wgAddress);
    char buf[32] = "";
    if (wg.endpointIp) snprintf(buf, sizeof(buf), "%s:%u", IPAddress(wg.endpointIp).toString().c_str(), (unsigned)wg.endpointPort);
    out.print(",\"endpoint\":");    out.printJsonString(buf);
    buf[0] = '\0';
    if (wg.upSince > 0) {
      struct tm t;
      localtime_r(&wg.upSince, &t);
      strftime(buf, sizeof(buf), "%d.%m. %H:%M", &t);
    }
    out.print(",\"since\":");       out.printJsonString(buf);
    out.print(",\"err\":");         out.printJsonString(wg.error);
    out.print("}");
  }

  out.print(",\"slots\":[");
  for (int i = 0; i < activeSlots; i++) {
    if (i > 0) out.print(",");
    out.print("{\"price\":");        out.printJsonString(centsToEurStr(slotPriceCents[i]));
    out.print(",\"available\":");    out.printBool(slotAvailable[i]);
    out.print(",\"locked\":");       out.printBool(slotLocked[i]);
    out.print(",\"pickup\":");       out.printBool(slotIsPickup[i]);
    out.print(",\"cash\":");         out.printBool(isCashSlot(i));
    out.print("}");
  }
  out.print("]}");
  out.end();
}

// =================================================================
//  API HANDLER: /api/config — liefert Konfigurationsdaten als JSON
// =================================================================

// Zugangsdaten (Telegram-Token, SumUp-API-Key) gehen nie im Klartext an den Browser, sondern als
// "••••" + letzte 4 Zeichen. Kommt beim Speichern das leere Feld oder die Maske zurueck, bleibt der Wert.
static const char SECRET_MASK[] = "\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2"; // "••••" (UTF-8)

static bool isSecretSetting(const SettingDef &d) {
  return d.value == &telegramBotToken || d.value == &sumupApiKey || d.value == &serviceMenuPin;
}

static String maskSecret(const String &s) {
  if (s.length() == 0) return "";
  if (s.length() <= 8) return SECRET_MASK; // kurz: gar nichts verraten
  return String(SECRET_MASK) + s.substring(s.length() - 4);
}

static void handleApiConfig() {
  if (!requireAuth()) return;

  // Netzwerk (aus NVS) vorab lesen - keine NVS-Session waehrend der Ausgabe offen halten
  preferences.begin("hanimat", true);
  String sip = preferences.getString("static_ip", "");
  String gw  = preferences.getString("gateway",   "");
  String sn  = preferences.getString("subnet",    "");
  String d1  = preferences.getString("dns1",      "8.8.8.8");
  preferences.end();

  // Gestueckelt senden statt einen grossen String zu bauen (bei 128 Faechern mehrere KB)
  ChunkedResponse out(200, "application/json");
  bool first = true;
  auto field = [&](const char* name) {
    out.print(first ? "{\"" : ",\"");
    first = false;
    out.print(name);
    out.print("\":");
  };

  // --- Alle Werte aus der Einstellungs-Tabelle (settings.cpp) ---
  for (size_t i = 0; i < SETTINGS_COUNT; i++) {
    const SettingDef &d = SETTINGS[i];
    if (!d.jsonKey) continue;
    field(d.jsonKey);
    switch (d.type) {
      case SetType::MS:      out.printNum((long)*(unsigned long*)d.value); break;
      case SetType::SECONDS: out.printNum((long)(*(unsigned long*)d.value / 1000UL)); break;
      case SetType::INT:     out.printNum(*(int*)d.value); break;
      case SetType::EURO:    out.print(centsToEurStr(*(int*)d.value)); break;
      case SetType::BOOL:    out.printBool(*(bool*)d.value); break;
      case SetType::TEXT:
        if (isSecretSetting(d)) out.printJsonString(maskSecret(*(String*)d.value));
        else                    out.printJsonString(*(String*)d.value);
        break;
    }
  }
  field("hostname");                  out.printJsonString(deviceHostname);
  field("tg_token_set");              out.printBool(telegramBotToken.length() > 0);
  field("sumup_apiKey_set");          out.printBool(sumupApiKey.length() > 0);
  field("svc_pin_set");               out.printBool(serviceMenuPin.length() > 0);
  // Fernzugriff: privater Schluessel nie (auch nicht teilweise) - nur ob einer gespeichert ist
  field("wg_privkey");                out.printJsonString(wgPrivateKey.length() > 0 ? SECRET_MASK : "");
  field("wg_privkey_set");            out.printBool(wgPrivateKey.length() > 0);
  field("wg_pubkey");                 out.printJsonString(wgTunnelPublicKey());
  // --- Sonderfelder ---
  {
    char acrTimeBuf[6];
    snprintf(acrTimeBuf, sizeof(acrTimeBuf), "%02d:%02d", autoCreditResetHour, autoCreditResetMinute);
    field("autocredit_time");         out.printJsonString(acrTimeBuf);
  }
  field("lang");                      out.printJsonString(langCode(currentLang));
  field("langs");                     // verfuegbare Sprachen fuer die Auswahl im Webif
  out.print("[");
  for (uint8_t i = 0; i < langCount(); i++) {
    if (i > 0) out.print(",");
    out.print("{\"code\":"); out.printJsonString(langCode(i));
    out.print(",\"name\":"); out.printJsonString(langName(i));
    out.print("}");
  }
  out.print("]");
  field("cashSlot");                  out.printNum(cashSlotIndex + 1); // 1-basiert, 0 = keins

  // --- Netzwerk ---
  field("static_ip");                 out.printJsonString(sip);
  field("gateway");                   out.printJsonString(gw);
  field("subnet");                    out.printJsonString(sn);
  field("dns1");                      out.printJsonString(d1);

  // --- Zahlungs-Pulse (je Nennwert) ---
  const int  cDenoms[] = {1,2,5,10,20,50,100,200};
  const char* cKeys[]  = {"coin_1","coin_2","coin_5","coin_10","coin_20","coin_50","coin_100","coin_200"};
  for (int dn = 0; dn < 8; dn++) {
    int fp = 0;
    for (int p = 1; p <= 6; p++) { if (pulseValues[p] == cDenoms[dn]) { fp = p; break; } }
    field(cKeys[dn]);                 out.printNum(fp);
  }
  const int  bDenoms[] = {5,10,20,50,100};
  const char* bKeys[]  = {"bill_5","bill_10","bill_20","bill_50","bill_100"};
  for (int dn = 0; dn < 5; dn++) {
    int fp = 0;
    for (int p = 1; p <= 16; p++) { if (billValues[p] == bDenoms[dn]) { fp = p; break; } }
    field(bKeys[dn]);                 out.printNum(fp);
  }

  // --- Slots ---
  field("activeSlots");               out.printNum(activeSlots);
  field("slotPrices");
  out.print("[");
  for (int i = 0; i < activeSlots; i++) { if (i > 0) out.print(","); out.printNum(slotPriceCents[i]); }
  out.print("]");
  field("slotPickup");
  out.print("[");
  for (int i = 0; i < activeSlots; i++) { if (i > 0) out.print(","); out.printBool(slotIsPickup[i]); }
  out.print("]");
  field("slotPin");
  out.print("[");
  for (int i = 0; i < activeSlots; i++) { if (i > 0) out.print(","); out.printJsonString(slotPinCode[i]); }
  out.print("]}");
  out.end();
}


// =================================================================
//  EINSTELLUNGS-FORMULARE (Tabelle in settings.cpp)
// =================================================================

/**
 * @brief Uebernimmt alle Tabellen-Felder einer Seite aus dem Formular. Leere/ungueltige Zahlen
 *        aendern den bisherigen Wert nicht und landen in 'rejected'. Speichert noch nicht.
 */
static void applySettingsForm(const char* page, String &rejected) {
  for (size_t i = 0; i < SETTINGS_COUNT; i++) {
    const SettingDef &d = SETTINGS[i];
    if (!d.formKey || strcmp(d.page, page) != 0) continue;
    long v;
    switch (d.type) {
      case SetType::MS:
        if (readIntArg(d.formKey, d.range.lo, d.range.hi, v)) *(unsigned long*)d.value = (unsigned long)v;
        else addRejected(rejected, d.formKey);
        break;
      case SetType::SECONDS:
        if (readIntArg(d.formKey, d.range.lo / 1000, d.range.hi / 1000, v)) *(unsigned long*)d.value = (unsigned long)v * 1000UL;
        else addRejected(rejected, d.formKey);
        break;
      case SetType::INT:
        if (readIntArg(d.formKey, d.range.lo, d.range.hi, v)) *(int*)d.value = (int)v;
        else addRejected(rejected, d.formKey);
        break;
      case SetType::EURO:
        if (readEuroCentsArg(d.formKey, d.range.lo, d.range.hi, v)) *(int*)d.value = (int)v;
        else addRejected(rejected, d.formKey);
        break;
      case SetType::BOOL:
        *(bool*)d.value = server.hasArg(d.formKey); // Checkbox: nur vorhanden, wenn angehakt
        break;
      case SetType::TEXT: {
        String text = server.arg(d.formKey);
        // Leerzeichen/Zeilenumbrueche am Rand entfernen (vor der Laengenbegrenzung): beim Kopieren
        // aus dem SumUp-Portal/Telegram mitgenommene Leerzeichen fuehrten zu HTTP 403.
        // Betrifft nur TEXT-Felder (SumUp, Telegram, Slogan, Footer) - Passwoerter laufen nicht hier.
        text.trim();
        if (isSecretSetting(d)) {
          // Zugangsdaten kommen nur maskiert an: leer oder Maske = unveraendert, "-" = loeschen
          if (text.length() == 0 || text.startsWith(SECRET_MASK)) break;
          if (text == "-") text = "";
        }
        // Display-Texte: nur Zeichen, die die Display-Schrift hat (Umlaute ja, Emojis nein)
        bool displayText = (d.value == &displaySlogan || d.value == &displayFooter);
        if (displayText) text = toDisplayAscii(text);
        if ((long)text.length() > d.range.hi) {
          size_t cut = d.range.hi;
          // nicht mitten in einem UTF-8-Zeichen (Umlaut = 2 Bytes) abschneiden
          while (displayText && cut > 0 && (((uint8_t)text[cut]) & 0xC0) == 0x80) cut--;
          text = text.substring(0, cut);
        }
        *(String*)d.value = text;
        break;
      }
    }
  }
}

/** @brief Speichert eine Seite und antwortet (inkl. Liste nicht uebernommener Felder). */
static void saveSettingsPageAndReply(const char* page, const String &rejected) {
  if (!settingsSavePage(page)) {
    webReply(500, "FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).", "", page);
    return;
  }
  sendSaveResult(rejected, page);
}

// =================================================================
//  ANMELDUNG
// =================================================================

static void showLoginPage();
static void showDashboard();

static void handleRoot() {
  if (!isAuth()) {
    showLoginPage();
  } else {
    lastActivityTimeWeb = millis();
    showDashboard();
  }
}

static void handleLogin() {
  uint32_t ip = clientIp();
  unsigned long secsLeft = 0;
  if (isLoginLocked(ip, &secsLeft)) {
    logEventf("Web: Login von %s gesperrt - noch %lu s.", IPAddress(ip).toString().c_str(), secsLeft);
    server.send(429, "text/plain; charset=UTF-8", "Zu viele Fehlversuche. Bitte " + String(secsLeft) + " Sekunden warten.");
    return;
  }

  if (server.hasArg("password") && server.arg("password") == savedPassword) {
    clearLoginFailures(ip);
    activeSessionToken  = generateSessionToken();
    activeSessionIp     = ip;
    lastActivityTimeWeb = millis();
    // Sitzungs-Schluessel NICHT ins Log (das Ereignis-Log ist im Webif lesbar)
    logEventf("Web: Login erfolgreich von %s.", IPAddress(ip).toString().c_str());
    // SameSite=Strict: der Browser schickt das Cookie nie bei Anfragen, die von fremden Seiten ausgehen
    server.sendHeader("Set-Cookie", "HANIMAT_SESSION=" + activeSessionToken + "; HttpOnly; SameSite=Strict; Path=/");
    server.sendHeader("Location", "/", true);
    server.send(302, "text/plain", "");
    return;
  }

  unsigned long lockMinutes = registerPasswordFailure("Login");
  if (lockMinutes > 0) {
    server.send(429, "text/plain; charset=UTF-8", "Zu viele Fehlversuche. Gesperrt für " + String(lockMinutes) + " Minuten.");
  } else {
    showLoginPage();
  }
}

static void handleLogout() {
  activeSessionToken = "";
  activeSessionIp    = 0;
  server.sendHeader("Set-Cookie", "HANIMAT_SESSION=deleted; HttpOnly; SameSite=Strict; Path=/; Max-Age=0");
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
  logMessage("Web: Abgemeldet.");
}

static void handleChangePasswordWeb() {
  if (!requireAuth()) return;
  uint32_t ip = clientIp();
  if (isLoginLocked(ip)) {
    webReply(429, "Zu viele Fehlversuche – bitte später erneut versuchen.", "", "password-config");
    return;
  }
  // Altes Passwort verlangen: ein offen gelassener Browser reicht nicht, um das Passwort zu aendern
  if (server.arg("oldPassword") != savedPassword) {
    unsigned long lockMinutes = registerPasswordFailure("Passwortwechsel");
    if (lockMinutes > 0) webReply(403, "Zu viele Fehlversuche – Sitzung beendet, Login %1 Minuten gesperrt.", String(lockMinutes));
    else                 webReply(403, "Aktuelles Passwort falsch – Passwort wurde nicht geändert.", "", "password-config");
    return;
  }
  clearLoginFailures(ip);
  String newPass = server.arg("newPassword");
  if (newPass.length() < 4) {
    webReply(400, "Passwort zu kurz (mindestens 4 Zeichen).", "", "password-config");
    return;
  }
  savedPassword = newPass;
  preferences.begin(NVS_NAMESPACE, false);
  bool saved = preferences.putString("password", savedPassword) > 0;
  preferences.end();
  logEvent("Web: Admin-Passwort geaendert.");
  if (!saved) { webReply(500, "FEHLER: Passwort konnte nicht gespeichert werden (NVS-Speicher voll)."); return; }
  webReply(200, "Passwort geändert.");
}

// =================================================================
//  UEBERSICHT: Guthaben, Kasse, Statistik
// =================================================================

static void handleResetCrashCount() {
  if (!requireAuth()) return;
  crashCount         = 0;
  wasUnexpectedReset = false;
  lastResetReason    = "Zurückgesetzt";
  preferences.begin(NVS_NAMESPACE, false);
  preferences.putInt("crashCount", 0);
  preferences.end();
  logMessage("Web: Absturzzaehler zurueckgesetzt.");
  webReply(200, "Absturzzähler zurückgesetzt.");
}

static void handleResetSalesStats() {
  if (!requireAuth()) return;
  totalRevenueCents = 0;
  for (int i = 0; i < MAX_SLOTS; i++) slotSalesCount[i] = 0;
  preferences.begin(NVS_NAMESPACE, false);
  preferences.putInt("totalRev", 0);
  preferences.end();
  saveSlotData();
  clearSaleLog();
  logEvent("Web: Umsatz- und Verkaufsstatistik zurueckgesetzt.");
  webReply(200, "Statistik zurückgesetzt.", "", "saleslog-section");
}

/** @brief Kasse geleert: Kassenstand (eingeworfenes Bargeld) auf 0 setzen. */
static void handleResetCashBox() {
  if (!requireAuth()) return;
  logEventf("Web: Kassenstand zurueckgesetzt (war %s EUR).", centsToEurStr(cashBoxCents).c_str());
  cashBoxCents = 0;
  saveCreditToNVS(true);
  webReply(200, "Kassenstand zurückgesetzt.", "", "saleslog-section");
}

/**
 * @brief Guthaben manuell aendern (z.B. Kulanz). Max. maxTopUpCents pro Vorgang; die
 *        Obergrenze maxCreditCents gilt zusaetzlich. Zaehlt NICHT zum Kassenstand.
 */
static void handleAddCreditWeb() {
  if (!requireAuth()) return;
  long amountCents;
  if (!readEuroCentsArg("amount", -maxTopUpCents, maxTopUpCents, amountCents) || amountCents == 0) {
    webReply(400, "Ungültiger Betrag (höchstens %1 € pro Vorgang).", centsToEurStr(maxTopUpCents));
    return;
  }
  addCredit((int)amountCents);
  // Als Gutschrift merken (Verkaufsliste "Gutschrift"); Abzuege verringern zuerst die Gutschrift
  manualCreditCents = max(0, manualCreditCents + (int)amountCents);
  enforceCreditCap();
  saveCreditToNVS(true);
  logEventf("Web: Guthaben manuell um %s EUR geaendert, neu %s EUR.",
            centsToEurStr(amountCents).c_str(), centsToEurStr(creditCents).c_str());
  webReply(200, "Guthaben angepasst.");
}

static void handleResetCreditWeb() {
  if (!requireAuth()) return;
  resetCredit("Web-Interface");
  webReply(200, "Guthaben zurückgesetzt.");
}

// =================================================================
//  FAECHER
// =================================================================

static void handleRefillWeb() {
  if (!requireAuth()) return;
  int slot;
  if (!readSlotArg(slot)) return;
  switch (slotRefill(slot)) {
    case RefillResult::CASH_SLOT:
      webReply(400, "Das Geldfach kann nicht aufgefüllt werden.");
      break;
    case RefillResult::PICKUP_NO_CODE:
      webReply(400, "Fach %1 ist ein Abholfach – bitte in der Slot-Konfiguration einen neuen Code setzen.", String(slot + 1));
      break;
    case RefillResult::LOCKED:
      webReply(400, "Fach %1 ist gesperrt.", String(slot + 1));
      break;
    case RefillResult::OK:
      logEventf("Web: Fach %d aufgefuellt.", slot + 1);
      webReply(200, "Fach %1 aufgefüllt.", String(slot + 1));
      break;
  }
}

static void handleRefillAllWeb() {
  if (!requireAuth()) return;
  int skippedPickups = 0;
  slotRefillAll(true, skippedPickups);
  logEventf("Web: Alle Faecher aufgefuellt (%d Abholfaecher ohne Code uebersprungen).", skippedPickups);
  webReply(200, "Alle Fächer aufgefüllt.");
}

static void handleToggleSlotLockWeb() {
  if (!requireAuth()) return;
  int slot;
  if (!readSlotArg(slot)) return;
  if (!slotToggleLock(slot)) { webReply(400, "Das Geldfach kann nicht gesperrt werden."); return; }
  logEventf("Web: Fach %d %s.", slot + 1, slotLocked[slot] ? "gesperrt" : "entsperrt");
  webReply(200, slotLocked[slot] ? "Fach %1 gesperrt." : "Fach %1 entsperrt.", String(slot + 1));
}

/**
 * @brief Hoechster Preis aller verkaeuflichen Faecher (ohne Geld- und Abholfaecher). Das max.
 *        Guthaben darf nie darunter liegen - sonst koennte dieses Fach bar nie bezahlt werden.
 */
static int highestSalePriceCents() {
  int highest = 0;
  for (int i = 0; i < activeSlots; i++) {
    if (isCashSlot(i) || slotIsPickup[i]) continue;
    if (slotPriceCents[i] > highest) highest = slotPriceCents[i];
  }
  return highest;
}

/** @brief Hoechster zugeordnete Schein (Euro) eines Mappings (billValues-Layout); 0 = keiner. */
static int largestMappedBillEuros(const int *values) {
  int highest = 0;
  for (int p = 1; p <= 16; p++) {
    if (values[p] > highest) highest = values[p];
  }
  return highest;
}

/**
 * @brief Ein zugeordneter Schein ueber dem max. Guthaben sperrt den Scheinpruefer dauerhaft
 *        (Guthaben + Schein > Limit) - beim Speichern ablehnen. Sendet dann 400.
 * @return true, wenn abgelehnt.
 */
static bool rejectBillAboveMaxCredit(int billEuros, int maxCredit, const char* page) {
  if (billEuros <= 0 || (long)billEuros * 100L <= (long)maxCredit) return false;
  logEventf("Web: Schein %d EUR groesser als max. Guthaben %s EUR - NICHT gespeichert.",
            billEuros, centsToEurStr(maxCredit).c_str());
  webReply2(400, "Schein %1 € ist größer als das max. Guthaben %2 € – Schein deaktivieren oder Guthaben erhöhen.",
            String(billEuros), centsToEurStr(maxCredit), page);
  return true;
}

/**
 * @brief Speichert Preise, Abholfach-Schalter und Abholcodes aller Faecher.
 *        Erwartet price_N, pickup_N (Checkbox), code_N.
 */
static void handleUpdatePriceWeb() {
  if (!requireAuth()) return;
  if (rejectUnloadedConfigForm("slots-config")) return;

  int changed = 0;
  String rejected;
  String tooHigh; // Preise ueber dem max. Guthaben (nicht uebernommen)
  char argName[16];

  for (int i = 0; i < activeSlots; i++) {
    if (isCashSlot(i)) continue; // Geldfach hat weder Preis noch Abholcode
    snprintf(argName, sizeof(argName), "price_%d", i);
    // Fach nicht im Formular: nichts aendern - sonst gilt die fehlende Abholfach-Checkbox
    // als "aus" und der hinterlegte Code wuerde geloescht.
    if (!server.hasArg(argName)) continue;

    long priceCents = 0;
    snprintf(argName, sizeof(argName), "pickup_%d", i);
    bool formIsPickup = server.hasArg(argName);
    snprintf(argName, sizeof(argName), "price_%d", i);
    if (!readEuroCentsArg(argName, RANGE_SLOT_PRICE_CENTS.lo, RANGE_SLOT_PRICE_CENTS.hi, priceCents)) {
      addRejected(rejected, argName); // leer/ungueltig -> Preis bleibt (frueher: 0 = gratis)
    } else if (!formIsPickup && priceCents > maxCreditCents && slotPriceCents[i] != priceCents) {
      // Hoeher als das max. Guthaben: bar nie bezahlbar -> Preis bleibt
      if (tooHigh.length() > 0) tooHigh += ", ";
      tooHigh += String(i + 1);
    } else if (slotPriceCents[i] != priceCents) {
      slotPriceCents[i] = (int)priceCents;
      logf("Web: Preis Fach %d -> %s EUR", i + 1, centsToEurStr(priceCents).c_str());
      changed++;
    }

    snprintf(argName, sizeof(argName), "pickup_%d", i);
    bool newIsPickup = server.hasArg(argName); // Checkbox: nur vorhanden, wenn angehakt
    if (newIsPickup != slotIsPickup[i]) {
      slotIsPickup[i] = newIsPickup;
      if (!newIsPickup) slotPinCode[i][0] = '\0'; // verwaisten Code entfernen
      logf("Web: Fach %d Abholfach %s.", i + 1, newIsPickup ? "an" : "aus");
      changed++;
    }

    snprintf(argName, sizeof(argName), "code_%d", i);
    if (newIsPickup && server.hasArg(argName)) {
      String newCode = server.arg(argName);
      bool validCode = (newCode.length() == 4);
      for (size_t c = 0; validCode && c < newCode.length(); c++) {
        if (!isdigit(newCode[c])) validCode = false;
      }
      if (validCode && newCode != slotPinCode[i]) {
        strlcpy(slotPinCode[i], newCode.c_str(), sizeof(slotPinCode[i]));
        slotAvailable[i] = true; // neuer Code = frisch befuellt
        logf("Web: Neuer Abholcode fuer Fach %d, Fach wieder verfuegbar.", i + 1);
        changed++;
      }
    }
  }

  if (changed > 0) {
    if (!saveSlotData()) {
      webReply(500, "FEHLER: Fächer konnten nicht gespeichert werden (NVS-Speicher voll).", "", "slots-config");
      return;
    }
    logEventf("Web: Slot-Konfiguration gespeichert (%d Aenderungen).", changed);
  }
  displayNeedsUpdate = true;
  if (tooHigh.length() > 0) {
    logEventf("Web: Preise ueber dem max. Guthaben (%s EUR) nicht uebernommen: Fach %s",
              centsToEurStr(maxCreditCents).c_str(), tooHigh.c_str());
    webReply(400, "Preis NICHT übernommen für Fach %1 – höher als das max. Guthaben (Einstellungen → Maximales Guthaben). "
                  "Die übrigen Änderungen wurden gespeichert.", tooHigh, "slots-config");
    return;
  }
  sendSaveResult(rejected, "slots-config");
}

/** @brief Aendert die Anzahl der aktiven Faecher. */
static void handleUpdateSlotsWeb() {
  if (!requireAuth()) return;
  long newNumSlots;
  if (!readIntArg("maxSlots", 1, MAX_SLOTS, newNumSlots)) {
    webReply(400, "Ungültige Anzahl Fächer (1–%1).", String(MAX_SLOTS), "slots-config");
    return;
  }
  // Waehrend Kauf/Kartenzahlung koennten selectedSlot bzw. der Ausgabe-Job auf ein entferntes Fach zeigen
  if (rejectWhileSelling()) return;
  int oldNumSlots = activeSlots;
  if (newNumSlots == oldNumSlots) {
    webReply(200, "Anzahl Fächer unverändert.", "", "slots-config");
    return;
  }

  // Erst die Anzahl speichern - schlaegt das fehl, bleibt alles wie es war
  preferences.begin(NVS_NAMESPACE, false);
  bool saved = preferences.putInt("activeSlots", (int)newNumSlots) > 0;
  preferences.end();
  if (!saved) {
    webReply(500, "FEHLER: Fächer-Anzahl konnte nicht gespeichert werden (NVS-Speicher voll). "
                  "Bitte Werksreset durchführen (Reset-Knopf 2 s halten, dann 2 und #).", "", "slots-config");
    return;
  }

  if (newNumSlots < oldNumSlots) {
    resetSlotsFrom((int)newNumSlots);
    // Abholfach-Arrays bleiben oldNumSlots gross (beim Verkleinern nicht neu angelegt)
    for (int i = newNumSlots; i < oldNumSlots; i++) {
      slotIsPickup[i]   = false;
      slotPinCode[i][0] = '\0';
    }
  } else {
    growPickupArrays(oldNumSlots, (int)newNumSlots);
  }
  activeSlots = (int)newNumSlots;
  saveSlotData();

  if (selectedSlot >= activeSlots) resetDisplayToDefault();
  if (cashSlotIndex >= activeSlots) {
    cashSlotIndex = -1; // Geldfach lag in einem entfernten Fach
    preferences.begin(NVS_NAMESPACE, false);
    preferences.putInt("cashSlot", -1);
    preferences.end();
    logEvent("Web: Geldfach-Zuordnung entfernt (Fach existiert nicht mehr).");
  }
  logEventf("Web: Anzahl aktiver Faecher %d -> %d.", oldNumSlots, activeSlots);
  checkOverallStockLevel();
  displayNeedsUpdate = true;
  webReply(200, "Anzahl Fächer aktualisiert.", "", "slots-config");
}

// =================================================================
//  RELAIS-WARTUNG
// =================================================================

static bool rejectWhileDispensing() {
  if (relayFaultActive()) {
    webReply(409, "Relais-Fehler – Verkauf gesperrt, Relais-Test nicht möglich.");
    return true;
  }
  if (!dispenseJob.active) return false;
  webReply(409, "Ausgabe läuft gerade – bitte warten.");
  return true;
}

static void handleTriggerRelayWeb() {
  if (!requireAuth()) return;
  if (rejectWhileDispensing()) return;
  int slot;
  if (!readSlotArg(slot)) return;
  if (isCashSlot(slot)) { webReply(403, "Geldfach: nur über „Geldfach öffnen“ mit Passwort."); return; }
  logf("Web: Relais-Test Fach %d.", slot + 1);
  if (!relayStartSingle(slot, 1000)) { webReply(500, "Relais-Fehler – Fach %1 wurde nicht geöffnet.", String(slot + 1)); return; }
  webReply(200, "Relais Fach %1 ausgelöst.", String(slot + 1));
}

static void handleTriggerAllRelaysWeb() {
  if (!requireAuth()) return;
  if (rejectWhileDispensing()) return;
  if (!relayStartSequence(false)) { webReply(200, "Keine Fächer vorhanden."); return; }
  logMessage("Web: Relais-Sequenz (alle Faecher) gestartet.");
  webReply(200, "Alle Fächer werden nacheinander geöffnet.");
}

static void handleOpenEmptySlotsWeb() {
  if (!requireAuth()) return;
  if (rejectWhileDispensing()) return;
  if (!relayStartSequence(true)) { webReply(200, "Keine leeren Fächer vorhanden."); return; }
  logMessage("Web: Relais-Sequenz (nur leere Faecher) gestartet.");
  webReply(200, "Leere Fächer werden nacheinander geöffnet.");
}

// =================================================================
//  GELDFACH
// =================================================================

/** @brief Legt fest, welches Fach das Geldfach ist (Formularwert 1-basiert, 0 = keins). */
static void handleSetCashSlotWeb() {
  if (!requireAuth()) return;
  if (rejectUnloadedConfigForm("slots-config")) return;
  long slotNumber;
  if (!readIntArg("cashSlot", 0, activeSlots, slotNumber)) {
    webReply(400, "Ungültige Fachnummer (0–%1, 0 = kein Geldfach).", String(activeSlots), "slots-config");
    return;
  }
  if (rejectWhileSelling()) return;

  int newIndex = (int)slotNumber - 1;
  if (newIndex != cashSlotIndex) {
    preferences.begin(NVS_NAMESPACE, false);
    bool saved = preferences.putInt("cashSlot", newIndex) > 0;
    preferences.end();
    if (!saved) {
      webReply(500, "FEHLER: Geldfach konnte nicht gespeichert werden (NVS-Speicher voll).", "", "slots-config");
      return;
    }
    if (newIndex >= 0 && slotIsPickup[newIndex]) {
      // Ein Geldfach kann nicht gleichzeitig Abholfach sein
      slotIsPickup[newIndex]   = false;
      slotPinCode[newIndex][0] = '\0';
      saveSlotData();
    }
    cashSlotIndex = newIndex;
    if (selectedSlot == cashSlotIndex) resetDisplayToDefault();
    if (cashSlotIndex >= 0) logEventf("Web: Fach %d ist jetzt das Geldfach.", cashSlotIndex + 1);
    else                    logEvent("Web: Geldfach deaktiviert.");
    checkOverallStockLevel();
    displayNeedsUpdate = true;
  }
  webReply(200, "Gespeichert.", "", "slots-config");
}

/**
 * @brief Oeffnet das Geldfach. Zusaetzlich zur Sitzung muss das Admin-Passwort erneut
 *        eingegeben werden (Schutz bei offen gelassenem Browser); mit dem Standard-Passwort
 *        bleibt es zu. Fehlversuche zaehlen wie falsche Logins.
 */
static void handleOpenCashSlotWeb() {
  if (!requireAuth()) return;
  if (cashSlotIndex < 0) { webReply(400, "Kein Geldfach konfiguriert."); return; }
  if (savedPassword == DEFAULT_PASSWORD) {
    webReply(403, "Bitte zuerst das Standard-Passwort ändern (Sicherheit) – vorher bleibt das Geldfach zu.");
    return;
  }
  uint32_t ip = clientIp();
  if (isLoginLocked(ip)) { webReply(429, "Zu viele Fehlversuche – bitte später erneut versuchen."); return; }
  if (server.arg("password") != savedPassword) {
    unsigned long lockMinutes = registerPasswordFailure("Geldfach");
    if (lockMinutes > 0) webReply(403, "Zu viele Fehlversuche – Sitzung beendet, Login %1 Minuten gesperrt.", String(lockMinutes));
    else                 webReply(403, "Falsches Passwort – Geldfach bleibt zu.");
    return;
  }
  clearLoginFailures(ip);

  if (dispenseJob.active || isSumUpTransactionActive || relayTestsActive()) {
    webReply(409, "Automat ist gerade beschäftigt – bitte kurz warten.");
    return;
  }
  if (!relayStartSingle(cashSlotIndex, DISPENSE_RELAY_ON_TIME)) {
    logEventf("Web: Geldfach (Fach %d) konnte nicht geoeffnet werden - Relais-Fehler.", cashSlotIndex + 1);
    webReply(500, "Relais-Fehler – Geldfach wurde nicht geöffnet.");
    return;
  }
  logEventf("Web: Geldfach (Fach %d) geoeffnet. Kassenstand: %s EUR.",
            cashSlotIndex + 1, centsToEurStr(cashBoxCents).c_str());
  sendTelegramMessage(trf(T_CASH_OPENED, centsToEurStr(cashBoxCents).c_str()), true);
  webReply(200, "Geldfach geöffnet.");
}

// =================================================================
//  EINSTELLUNGEN
// =================================================================

static void handleSaveTimingConfig() {
  if (!requireAuth()) return;
  if (rejectUnloadedConfigForm("timing-config")) return;

  String rejected;
  int oldMaxCreditCents = maxCreditCents;
  applySettingsForm("timing-config", rejected);

  // Max. Guthaben nie unter dem hoechsten Fachpreis (sonst ist das Fach bar nicht bezahlbar)
  int highestPrice = highestSalePriceCents();
  bool maxCreditTooLow = (maxCreditCents < highestPrice);
  if (maxCreditTooLow) {
    logEventf("Web: Max. Guthaben %s EUR abgelehnt - hoechster Fachpreis ist %s EUR.",
              centsToEurStr(maxCreditCents).c_str(), centsToEurStr(highestPrice).c_str());
    maxCreditCents = oldMaxCreditCents;
  }
  // Max. Guthaben nie unter dem groessten zugeordneten Schein (sonst bleibt der Scheinpruefer zu)
  int largestBill = largestMappedBillEuros(billValues);
  int newMaxCredit = maxCreditCents;
  bool maxCreditBelowBill = !maxCreditTooLow && (long)largestBill * 100L > (long)newMaxCredit &&
                            newMaxCredit != oldMaxCreditCents;
  if (maxCreditBelowBill) maxCreditCents = oldMaxCreditCents;

  // Uhrzeit des automatischen Guthaben-Resets: ein Formularfeld "HH:MM" fuer zwei Werte
  String acrTime = server.arg("autocredit_time");
  int colonPos = acrTime.indexOf(':');
  bool acrTimeOk = false;
  if (colonPos > 0) {
    int h = acrTime.substring(0, colonPos).toInt();
    int m = acrTime.substring(colonPos + 1).toInt();
    if (h >= 0 && h <= 23 && m >= 0 && m <= 59) {
      autoCreditResetHour   = h;
      autoCreditResetMinute = m;
      acrTimeOk = true;
    }
  }
  if (!acrTimeOk) addRejected(rejected, "autocredit_time");
  logEventf("Web: Zeiteinstellungen gespeichert. Guthaben max. %s EUR, Aufladung max. %s EUR, "
            "Uhrzeit-Reset %s %02d:%02d, Inaktivitaets-Reset %s %d min.",
            centsToEurStr(maxCreditCents).c_str(), centsToEurStr(maxTopUpCents).c_str(),
            autoCreditResetEnabled ? "an" : "aus", autoCreditResetHour, autoCreditResetMinute,
            idleCreditResetEnabled ? "an" : "aus", idleCreditResetMinutes);
  if (maxCreditTooLow) {
    if (!settingsSavePage("timing-config")) {
      webReply(500, "FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).", "", "timing-config");
      return;
    }
    webReply(400, "Max. Guthaben NICHT übernommen – es muss mindestens so hoch sein wie der höchste Fachpreis (%1 €). "
                  "Die übrigen Einstellungen wurden gespeichert.", centsToEurStr(highestPrice), "timing-config");
    return;
  }
  if (maxCreditBelowBill) {
    if (!settingsSavePage("timing-config")) {
      webReply(500, "FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).", "", "timing-config");
      return;
    }
    rejectBillAboveMaxCredit(largestBill, newMaxCredit, "timing-config");
    return;
  }
  saveSettingsPageAndReply("timing-config", rejected);
}

static void handleSaveTelegramConfig() {
  if (!requireAuth()) return;
  if (rejectUnloadedConfigForm("telegram-config")) return;
  String rejected;
  applySettingsForm("telegram-config", rejected);
  networkSetTelegramConfig(telegramBotToken, telegramChatId);
  logEventf("Web: Telegram-Einstellungen gespeichert (Telegram %s, Guthaben-Warnung %s bei %s EUR).",
            telegramEnabled ? "an" : "aus", telegramNotifyCreditThreshold ? "an" : "aus",
            centsToEurStr(creditWarnThresholdCents).c_str());
  saveSettingsPageAndReply("telegram-config", rejected);
}

/**
 * @brief Service-Menue am Automaten (Karte auf der Seite Einstellungen): Ein/Aus, Geldfach erlaubt,
 *        Service-PIN. Die PIN kommt wie andere Zugangsdaten nur maskiert zum Browser:
 *        leer oder Maske = unveraendert, "-" = loeschen, sonst genau 4 Ziffern.
 */
static void handleSaveServiceConfig() {
  const char* page = "timing-config"; // Karte steht auf der Seite Einstellungen
  if (!requireAuth()) return;
  if (rejectUnloadedConfigForm(page)) return;
  String pin = server.arg("svc_pin");
  pin.trim();
  String newPin = serviceMenuPin;
  if (pin == "-") {
    newPin = "";
  } else if (pin.length() > 0 && !pin.startsWith(SECRET_MASK)) {
    if (!isValidServicePin(pin.c_str())) {
      webReply(400, "Die Service-PIN muss genau 4 Ziffern haben – es wurde NICHTS gespeichert.", "", page);
      return;
    }
    newPin = pin;
  }
  String rejected;
  applySettingsForm("service-config", rejected);
  serviceMenuPin = newPin;
  logEventf("Web: Service-Menue %s (PIN %s, Geldfach %s).", serviceMenuEnabled ? "an" : "aus",
            serviceMenuPin.length() ? "gesetzt" : "keine", serviceMenuCashAllowed ? "erlaubt" : "nicht erlaubt");
  if (!settingsSavePage("service-config")) {
    webReply(500, "FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).", "", page);
    return;
  }
  sendSaveResult(rejected, page);
}

static void handleSendTestTelegram() {
  if (!requireAuth()) return;
  if (!telegramEnabled || telegramBotToken.length() == 0 || telegramChatId.length() == 0) {
    webReply(400, "Telegram ist nicht aktiviert oder nicht vollständig eingerichtet.", "", "telegram-config");
    return;
  }
  sendTelegramMessage(trf(T_TEST, FIRMWARE_VERSION));
  webReply(200, "Testnachricht wird gesendet – bitte Telegram-Chat prüfen.", "", "telegram-config");
}

static void handleSaveDisplayConfig() {
  if (!requireAuth()) return;
  if (rejectUnloadedConfigForm("display-config")) return;

  String rejected;
  applySettingsForm("display-config", rejected);
  if (!soundEnabled) stopAllSounds();
  Lang oldLang = currentLang;
  if (server.hasArg("lang")) currentLang = langFromCode(server.arg("lang"));
  bool saved = settingsSavePage("display-config");
  preferences.begin(NVS_NAMESPACE, false);
  if (preferences.putString("lang", langCode(currentLang)) == 0) saved = false;
  preferences.end();

  applyLVGLTheme();
  applyLanguage();
  lastDrawnMode = DrawnMode::NONE;
  displayNeedsUpdate = true;
  logEventf("Web: Anzeige gespeichert (Ton %s, Sprache %s).", soundEnabled ? "an" : "aus", langCode(currentLang));
  // Neue Sprache: Dashboard laedt neu, damit auch die Weboberflaeche sie uebernimmt
  if (!saved) { webReply(500, "FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).", "", "display-config"); return; }
  webReply(200, "Gespeichert.", "", "display-config", currentLang != oldLang ? REPLY_RELOAD : 0);
}

static void handleSavePaymentConfig() {
  if (!requireAuth()) return;
  if (rejectUnloadedConfigForm("payment-config")) return;

  // Erst in lokale Kopien einlesen und pruefen - bei Fehlern bleibt das aktive Mapping unveraendert.
  // Leeres Feld oder 0 = Nennwert deaktiviert.
  int newPulseValues[7] = {0};
  int newBillValues[17] = {0};
  String rejected;
  auto readMapping = [&](const char* field, int denom, int *target, long maxPulses) {
    String s = server.arg(field);
    s.trim();
    if (s.length() == 0 || s == "0") return;
    long pulses;
    if (!readIntArg(field, 1, maxPulses, pulses) || target[pulses] != 0) { // ungueltig oder Impulszahl doppelt
      addRejected(rejected, field);
      return;
    }
    target[pulses] = denom;
  };
  const int   coinDenoms[] = {1, 2, 5, 10, 20, 50, 100, 200};
  const char* coinFields[] = {"coin_1","coin_2","coin_5","coin_10","coin_20","coin_50","coin_100","coin_200"};
  for (int d = 0; d < 8; d++) readMapping(coinFields[d], coinDenoms[d], newPulseValues, 6);
  const int   billDenoms[] = {5, 10, 20, 50, 100};
  const char* billFields[] = {"bill_5", "bill_10", "bill_20", "bill_50", "bill_100"};
  for (int d = 0; d < 5; d++) readMapping(billFields[d], billDenoms[d], newBillValues, 16);

  if (rejected.length() > 0) {
    logEventf("Web: Zahlungs-Mapping NICHT gespeichert (ungueltig/doppelt: %s).", rejected.c_str());
    webReply(400, "NICHT gespeichert – ungültige oder doppelt vergebene Impulszahl bei: %1", rejected, "payment-config");
    return;
  }
  // Schein ueber dem max. Guthaben wuerde den Scheinpruefer dauerhaft sperren
  if (rejectBillAboveMaxCredit(largestMappedBillEuros(newBillValues), maxCreditCents, "payment-config")) return;
  memcpy(pulseValues, newPulseValues, sizeof(pulseValues));
  memcpy(billValues,  newBillValues,  sizeof(billValues));
  String noRejects;
  applySettingsForm("payment-config", noRejects); // Muenz-/Scheinpruefer an/aus
  digitalWrite(BILL_INHIBIT_PIN, billAcceptorEnabled ? LOW : HIGH); // Scheinpruefer-Sperre sofort anwenden
  bool saved = settingsSavePage("payment-config");
  preferences.begin(NVS_NAMESPACE, false);
  if (preferences.putBytes("coinPulses", pulseValues, sizeof(pulseValues)) == 0) saved = false;
  if (preferences.putBytes("billPulses", billValues,  sizeof(billValues)) == 0)  saved = false;
  preferences.end();
  if (!saved) { webReply(500, "FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).", "", "payment-config"); return; }
  logEvent("Web: Zahlungs-Impulszuordnung gespeichert.");
  webReply(200, "Gespeichert.", "", "payment-config");
}

// =================================================================
//  NETZWERK (Aenderungen werden nach einem Neustart wirksam)
// =================================================================

static void handleSetWifi() {
  if (!requireAuth()) return;
  if (rejectWhileSelling()) return; // Neustart nicht mitten in einem Kauf
  String newSsid = server.arg("ssid");
  String newPass = server.arg("pass");
  if (newSsid.length() == 0) { webReply(400, "SSID darf nicht leer sein.", "", "network-config"); return; }
  preferences.begin(NVS_NAMESPACE, false);
  preferences.putString("wifi_ssid", newSsid);
  preferences.putString("wifi_pass", newPass);
  preferences.end();
  logEventf("Web: WLAN-Wechsel auf '%s' gespeichert, Neustart.", newSsid.c_str());
  webReply(200, "WLAN wird gewechselt zu „%1“. Der Automat startet neu. Ist das Netz nicht erreichbar, "
                "öffnet er den Setup-Hotspot HANIMAT-Setup.", newSsid, "", REPLY_RESTART);
  delay(500);
  safeRestart("WLAN-Wechsel (Webif)");
}

/** @brief Subnetzmaske gueltig? Nur fuehrende Einsen (255.255.255.0 ja, 255.0.255.0 nein), /1 bis /30. */
static bool isValidSubnetMask(const IPAddress &m) {
  uint32_t v = ((uint32_t)m[0] << 24) | ((uint32_t)m[1] << 16) | ((uint32_t)m[2] << 8) | (uint32_t)m[3];
  if (v == 0 || v == 0xFFFFFFFFUL || v == 0xFFFFFFFEUL) return false;
  uint32_t inv = ~v;
  return (inv & (inv + 1)) == 0;
}

/**
 * @brief Prueft die statische IP-Konfiguration, bevor sie gespeichert wird - ein Tippfehler macht den
 *        Automaten nach dem Neustart unerreichbar. Leere Felder bekommen vorher ihren Standardwert.
 * @return true, wenn alles passt; sonst ist die 400-Antwort bereits gesendet.
 */
static bool validateStaticIpForm(const String &ip, const String &gw, const String &sn, const String &dns) {
  IPAddress ipA, gwA, snA, dnsA;
  if (!ipA.fromString(ip) || (uint32_t)ipA == 0) {
    webReply(400, "Ungültige IP-Adresse: %1", ip, "network-config");
    return false;
  }
  if (!snA.fromString(sn) || !isValidSubnetMask(snA)) {
    webReply(400, "Ungültige Subnetzmaske: %1 (z.B. 255.255.255.0)", sn, "network-config");
    return false;
  }
  if (!gwA.fromString(gw) || (uint32_t)gwA == 0) {
    webReply(400, "Ungültiges Gateway: %1", gw, "network-config");
    return false;
  }
  if (!dnsA.fromString(dns) || (uint32_t)dnsA == 0) {
    webReply(400, "Ungültiger DNS-Server: %1", dns, "network-config");
    return false;
  }
  uint32_t mask = (uint32_t)snA;
  uint32_t host = (uint32_t)ipA & ~mask;
  if (host == 0 || host == ~mask) { // Netz- oder Broadcast-Adresse
    webReply(400, "Ungültige IP-Adresse: %1", ip, "network-config");
    return false;
  }
  if (((uint32_t)ipA & mask) != ((uint32_t)gwA & mask) || (uint32_t)gwA == (uint32_t)ipA) {
    webReply(400, "Gateway %1 liegt nicht im Netz der IP-Adresse – bitte IP, Gateway und Subnetzmaske prüfen.", gw, "network-config");
    return false;
  }
  return true;
}

static void handleSetStaticIPWeb() {
  if (!requireAuth()) return;
  if (rejectWhileSelling()) return; // Neustart nicht mitten in einem Kauf
  String ip  = server.arg("static_ip");
  String gw  = server.arg("gateway");
  String sn  = server.arg("subnet");
  String dns = server.arg("dns1");
  ip.trim(); gw.trim(); sn.trim(); dns.trim();
  if (ip.length() > 0) {
    if (gw.length()  == 0) gw  = "192.168.1.1";
    if (sn.length()  == 0) sn  = "255.255.255.0";
    if (dns.length() == 0) dns = "8.8.8.8";
    if (!validateStaticIpForm(ip, gw, sn, dns)) {
      logEventf("Web: Statische IP NICHT gespeichert (ungueltig: IP %s, Gateway %s, Maske %s, DNS %s).",
                ip.c_str(), gw.c_str(), sn.c_str(), dns.c_str());
      return;
    }
  }

  preferences.begin(NVS_NAMESPACE, false);
  if (ip.length() == 0) {
    // Leeres IP-Feld -> DHCP: statische Eintraege loeschen
    preferences.remove("static_ip");
    preferences.remove("gateway");
    preferences.remove("subnet");
    preferences.remove("dns1");
    logEvent("Web: Netzwerk auf DHCP umgestellt, Neustart.");
  } else {
    preferences.putString("static_ip", ip);
    preferences.putString("gateway",   gw);
    preferences.putString("subnet",    sn);
    preferences.putString("dns1",      dns);
    logEventf("Web: Statische IP %s / Gateway %s gespeichert, Neustart.", ip.c_str(), gw.c_str());
  }
  preferences.end();

  webReply(200, "Netzwerkeinstellungen gespeichert. Der Automat startet neu.", "", "", REPLY_RESTART);
  delay(500);
  safeRestart("Netzwerkeinstellungen (Webif)");
}

/**
 * @brief Netzwerkname (WLAN-Hostname + mDNS "<name>.local"). Wird beim WLAN-Start gesetzt,
 *        deshalb wie die uebrigen Netzwerkeinstellungen: speichern und neu starten.
 */
static void handleSetHostname() {
  if (!requireAuth()) return;
  String raw = server.arg("hostname");
  char host[33];
  if (!normalizeHostname(raw.c_str(), host, sizeof(host))) {
    raw.trim();
    webReply(400, "Ungültiger Netzwerkname „%1“ – erlaubt sind 1–32 Zeichen: a–z, 0–9 und „-“ (nicht am Anfang oder Ende).",
             raw, "network-config");
    return;
  }
  if (deviceHostname == host) {
    webReply(200, "Netzwerkname unverändert.", "", "network-config");
    return;
  }
  if (rejectWhileSelling()) return; // Neustart nicht mitten in einem Kauf
  preferences.begin(NVS_NAMESPACE, false);
  bool saved = preferences.putString("hostname", host) > 0;
  preferences.end();
  if (!saved) { webReply(500, "FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).", "", "network-config"); return; }
  logEventf("Web: Netzwerkname '%s' -> '%s' gespeichert, Neustart.", deviceHostname.c_str(), host);
  webReply(200, "Netzwerkname gespeichert. Der Automat startet neu und ist danach unter http://%1.local erreichbar.",
           String(host), "", REPLY_RESTART);
  delay(500);
  safeRestart("Netzwerkname (Webif)");
}

// =================================================================
//  FERNZUGRIFF (WIREGUARD)
//  Wie der Netzwerkname: speichern und neu starten (kein Abbau des Tunnels zur Laufzeit).
// =================================================================

static void handleSaveWireGuard() {
  if (!requireAuth()) return;
  if (rejectUnloadedConfigForm("network-config")) return;
  const char* page = "network-config";

  bool   enabled = server.hasArg("wg_enabled");
  String addr    = server.arg("wg_addr");     addr.trim();
  String host    = server.arg("wg_host");     host.trim();
  String peerPub = server.arg("wg_peer_pub"); peerPub.trim();
  String priv    = server.arg("wg_privkey");  priv.trim();
  long prefix, port, keepalive;

  // Jeder ausgefuellte Wert muss stimmen; vollstaendig muss es nur sein, wenn eingeschaltet
  if (!readIntArg("wg_prefix", RANGE_WG_PREFIX.lo, RANGE_WG_PREFIX.hi, prefix)) {
    webReply(400, "Ungültiges Präfix – erlaubt ist %1.", "8–30", page);
    return;
  }
  if (!readIntArg("wg_port", RANGE_WG_PORT.lo, RANGE_WG_PORT.hi, port)) {
    webReply(400, "Ungültiger Port – erlaubt ist %1.", "1–65535", page);
    return;
  }
  if (!readIntArg("wg_keepalive", RANGE_WG_KEEPALIVE_S.lo, RANGE_WG_KEEPALIVE_S.hi, keepalive)) {
    webReply(400, "Ungültiger Keepalive – erlaubt sind %1 Sekunden.", "0–300", page);
    return;
  }
  if ((addr.length() > 0 || enabled) && !wgIsValidAddress(addr, (int)prefix)) {
    webReply(400, "Ungültige Tunnel-IP: %1 (z. B. 10.8.0.2, nicht Netz- oder Broadcast-Adresse)", addr, page);
    return;
  }
  if ((host.length() > 0 || enabled) && !wgIsValidHost(host)) {
    webReply(400, "Ungültiger Server: %1 (DNS-Name oder IP, erlaubt sind A–Z, 0–9, „.“ und „-“)", host, page);
    return;
  }
  if ((peerPub.length() > 0 || enabled) && !wgIsValidKey(peerPub)) {
    webReply(400, "Ungültiger Server-Public-Key – erwartet werden 44 Zeichen Base64 (32 Byte).", "", page);
    return;
  }
  // Privater Schluessel: leer oder Maske = unveraendert, "-" = loeschen, sonst neuer Schluessel
  String newPriv = wgPrivateKey;
  if (priv == "-") newPriv = "";
  else if (priv.length() > 0 && !priv.startsWith(SECRET_MASK)) {
    if (!wgIsValidKey(priv)) {
      webReply(400, "Ungültiger privater Schlüssel – erwartet werden 44 Zeichen Base64 (32 Byte).", "", page);
      return;
    }
    newPriv = priv;
  }
  if (enabled && !wgIsValidKey(newPriv)) {
    webReply(400, "Kein privater Schlüssel gespeichert – bitte zuerst ein Schlüsselpaar erzeugen.", "", page);
    return;
  }

  bool changed = enabled != wgEnabled || addr != wgAddress || prefix != wgPrefix || host != wgEndpointHost ||
                 port != wgPort || peerPub != wgPeerPublicKey || keepalive != wgKeepalive || newPriv != wgPrivateKey;
  if (!changed) {
    webReply(200, "Fernzugriff unverändert.", "", page);
    return;
  }
  if (rejectWhileSelling()) return; // Neustart nicht mitten in einem Kauf

  wgEnabled       = enabled;
  wgAddress       = addr;
  wgPrefix        = (int)prefix;
  wgEndpointHost  = host;
  wgPort          = (int)port;
  wgPeerPublicKey = peerPub;
  wgKeepalive     = (int)keepalive;
  wgPrivateKey    = newPriv;
  wgTunnelKeyChanged();
  if (!settingsSavePage("wg-config")) {
    webReply(500, "FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).", "", page);
    return;
  }
  // Schluessel nicht ins Log (das Ereignis-Log ist im Webif lesbar)
  logEventf("Web: Fernzugriff (WireGuard) %s, Tunnel-IP %s/%ld, Server %s:%ld gespeichert, Neustart.",
            enabled ? "an" : "aus", addr.c_str(), prefix, host.c_str(), port);
  webReply(200, "Fernzugriff gespeichert. Der Automat startet neu.", "", "", REPLY_RESTART);
  delay(500);
  safeRestart("Fernzugriff (Webif)");
}

/**
 * @brief Neues Schluesselpaar: der private Schluessel entsteht auf dem Automaten und verlaesst ihn nie.
 *        Wirksam beim naechsten Start - ein laufender Tunnel bleibt bis dahin mit dem alten Schluessel.
 */
static void handleWgGenKey() {
  if (!requireAuth()) return;
  String key = wgGeneratePrivateKey();
  if (!wgIsValidKey(key)) {
    webReply(500, "Schlüssel konnte nicht erzeugt werden.", "", "network-config");
    return;
  }
  preferences.begin(NVS_NAMESPACE, false);
  bool saved = preferences.putString("wgPrivKey", key) > 0;
  preferences.end();
  if (!saved) {
    webReply(500, "FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).", "", "network-config");
    return;
  }
  wgPrivateKey = key;
  wgTunnelKeyChanged();
  logEvent("Web: Neues WireGuard-Schluesselpaar erzeugt.");
  webReply(200, "Neues Schlüsselpaar gespeichert. Öffentlichen Schlüssel beim Server eintragen – wirksam nach dem nächsten Neustart.",
           "", "network-config");
}

// =================================================================
//  SUMUP-EINRICHTUNG
// =================================================================

/** @brief Webif-Aktionen am Terminal nicht waehrend einer Kartenzahlung. */
static bool rejectWhileCardPayment() {
  if (!isSumUpTransactionActive) return false;
  webReply(409, "Kartenzahlung läuft gerade – bitte warten.", "", "sumup-config");
  return true;
}

/** @brief Blockierende SumUp-Abfragen nicht waehrend einer Ausgabe (loop() muss das Relais abschalten). */
static bool rejectSumUpWhileDispensing() {
  if (!dispenseJob.active) return false;
  webReply(409, "Ausgabe läuft gerade – bitte gleich erneut versuchen.", "", "sumup-config");
  return true;
}

// Wartezeit auf den Netzwerk-Task. Zusammen mit dem eigenen API-Aufruf bleibt ein Handler bei ca. 20 s.
static const uint32_t SUMUP_WEB_LOCK_TIMEOUT_MS = 3000;

/** @brief SumUp-Zugriff holen; ist der Netzwerk-Task beschaeftigt, mit 409 ablehnen. */
static bool lockSumUpOrReject() {
  if (sumUpLock(SUMUP_WEB_LOCK_TIMEOUT_MS)) return true;
  webReply(409, "SumUp gerade beschäftigt, bitte gleich erneut versuchen.", "", "sumup-config");
  return false;
}

static void handleSaveSumUp() {
  if (!requireAuth()) return;
  if (rejectUnloadedConfigForm("sumup-config")) return;
  // Der Controller wird unten neu erzeugt - nicht mitten in einer laufenden Kartenzahlung
  if (rejectWhileCardPayment()) return;
  String rejected;
  if (!lockSumUpOrReject()) return; // Netzwerk-Task koennte eine Nachkontrolle machen - Strings erst danach aendern
  applySettingsForm("sumup-config", rejected);
  sumUp = SumUpController(sumupApiKey, sumupMerchantId, sumupReaderId);
  sumUpUnlock();
  logEventf("Web: SumUp-Einstellungen gespeichert (SumUp %s, Timeout %lu s).",
            sumupEnabled ? "an" : "aus", sumupTimeout / 1000UL);
  saveSettingsPageAndReply("sumup-config", rejected);
}

static void handlePairSumUp() {
  if (!requireAuth()) return;
  if (rejectWhileCardPayment()) return;
  if (rejectSumUpWhileDispensing()) return;
  String code = server.arg("code");
  code.trim(); // Leerzeichen aus dem Abtippen/Kopieren -> SumUp lehnt den Code sonst ab
  logf("Web: SumUp-Kopplung mit Code %s gestartet.", code.c_str());
  feedWatchdog();
  if (!lockSumUpOrReject()) return;
  String newId = sumUp.pairReader(code);
  sumUpUnlock();
  if (newId.length() == 0) {
    logEvent("Web: SumUp-Kopplung fehlgeschlagen.");
    webReply(400, "Kopplung fehlgeschlagen – bitte Code prüfen.", "", "sumup-config");
    return;
  }
  sumupReaderId = newId;
  preferences.begin(NVS_NAMESPACE, false);
  preferences.putString("suRid", newId);
  preferences.end();
  logEventf("Web: SumUp-Kopplung erfolgreich, Reader-ID %s.", newId.c_str());
  webReply(200, "Terminal gekoppelt. Reader-ID: %1", newId, "sumup-config");
}

static void handleDisconnectSumUp() {
  if (!requireAuth()) return;
  if (rejectWhileCardPayment()) return;
  feedWatchdog();
  if (!lockSumUpOrReject()) return;
  bool apiSuccess = sumUp.unpairReader();
  // Lokal immer entfernen - sonst steckt man bei API-Fehlern fest
  sumUp.setReaderId("");
  sumUpUnlock();
  sumupReaderId = "";
  preferences.begin(NVS_NAMESPACE, false);
  preferences.putString("suRid", "");
  preferences.end();
  if (apiSuccess) {
    logEvent("Web: SumUp-Terminal entkoppelt.");
    webReply(200, "Terminal entkoppelt.", "", "sumup-config");
  } else {
    logEvent("Web: SumUp-Terminal lokal entfernt (SumUp-API nicht erreichbar).");
    webReply(200, "Terminal lokal entfernt (SumUp-API hat nicht geantwortet).", "", "sumup-config");
  }
}

static void handleCheckSumUp() {
  if (!requireAuth()) return;
  if (rejectWhileCardPayment()) return;
  if (rejectSumUpWhileDispensing()) return;
  feedWatchdog();
  unsigned long start = millis();
  if (!lockSumUpOrReject()) return;
  bool readerOk = sumUp.checkReader();
  // Zusaetzlich Online-Status/Akku abfragen (gekoppelt heisst nicht erreichbar: HTTP 422 beim Zahlen)
  int online = -1, battery = -1;
  // Zweiter Aufruf nur, wenn der erste zuegig war - sonst blockiert der Handler zu lange
  if (readerOk && millis() - start < 6000) {
    feedWatchdog();
    online = sumUp.readerOnlineStatus(battery);
  }
  sumUpUnlock();
  if (!readerOk) {
    webReply(404, "Terminal nicht gefunden – bitte neu koppeln. Reader-ID war: %1", sumupReaderId, "sumup-config");
  } else if (online == 1 && battery >= 0) {
    webReply(200, "Terminal OK – Reader ist online, Akku %1 %.", String(battery), "sumup-config");
  } else if (online == 1) {
    webReply(200, "Terminal OK – Reader %1 ist online.", sumupReaderId, "sumup-config");
  } else if (online == 0) {
    webReply(409, "Terminal gekoppelt, aber offline – bitte einschalten und Netz prüfen. Reader-ID: %1", sumupReaderId, "sumup-config");
  } else {
    // Status-Endpunkt nicht erreichbar/unbekannt: Ergebnis wie bisher
    webReply(200, "Terminal OK – Reader %1 ist aktiv.", sumupReaderId, "sumup-config");
  }
}

// =================================================================
//  LOGS (Text fuer app.js)
// =================================================================

static void sendLogLine(const char* line, void* ctx) {
  ChunkedResponse *out = (ChunkedResponse*)ctx;
  out->print(line);
  out->print("\n");
}

/** @brief RAM-Log als Text (wird von der Log-Seite alle 3 s abgefragt). */
static void handleLogDataRequest() {
  if (!requireAuth()) return;
  ChunkedResponse out(200, "text/plain; charset=UTF-8");
  logForEachLine(sendLogLine, &out);
  out.end();
}

/**
 * @brief Liefert das persistente Ereignis-Log (Zahlungen, Preisaenderungen,
 *        Fehler, Admin-Aktionen — ca. 3 Tage zurueckverfolgbar) als Text.
 */
static void handleEventLogDataRequest() {
  if (!requireAuth()) return;

  // Dateien blockweise durchreichen statt beide (bis 16 KB) per readString() in den Heap zu laden
  ChunkedResponse out(200, "text/plain; charset=UTF-8");
  const char* files[] = { EVENT_LOG_FILE_OLD, EVENT_LOG_FILE };
  uint8_t fileBuf[256];
  bool any = false;
  for (const char* path : files) {
    if (!LittleFS.exists(path)) continue;
    File f = LittleFS.open(path, "r");
    if (!f) continue;
    size_t n;
    while ((n = f.read(fileBuf, sizeof(fileBuf))) > 0) {
      out.write(fileBuf, n);
      any = true;
    }
    f.close();
  }
  if (!any) out.print("Noch keine Ereignisse aufgezeichnet.");
  out.end();
}

/**
 * @brief Liefert den RAM-Ringpuffer der Verkäufe als JSON-Array.
 *        Ältester Eintrag zuerst (chronologische Reihenfolge).
 *        Format: [{"time":"dd.MM. HH:mm:ss","slot":1,"price":"1.50","method":"CASH"}, ...]
 */
static void handleSalesLog() {
  if (!requireAuth()) return;

  ChunkedResponse out(200, "application/json");
  out.print("[");
  // Ringpuffer in chronologischer Reihenfolge ausgeben
  int startIdx = (saleLogCount < SALE_LOG_SIZE) ? 0 : saleLogNext;
  for (int i = 0; i < saleLogCount; i++) {
    int idx = (startIdx + i) % SALE_LOG_SIZE;
    const SaleLogEntry& e = saleLog[idx];
    if (i > 0) out.print(",");
    out.print("{\"time\":");     out.printJsonString(e.time);
    out.print(",\"slot\":");     out.printNum(e.slot + 1);
    out.print(",\"price\":");    out.printJsonString(centsToEurStr(e.priceCents));
    out.print(",\"method\":\"");
    if      (e.method == PaymentMethod::SUMUP)  out.print("SUMUP");
    else if (e.method == PaymentMethod::PICKUP) out.print("PICKUP");
    else if (e.method == PaymentMethod::MIXED)  out.print("MIXED");
    else if (e.method == PaymentMethod::MANUAL) out.print("MANUAL");
    else                                        out.print("CASH");
    out.print("\"}");
  }
  out.print("]");
  out.end();
}


/** @brief Erzeugt und sendet das HTML für die Login-Seite. */
static void showLoginPage() {
  // Direkt aus dem Flash senden statt jedes Mal ~3 KB String im Heap anzulegen
  static const char LOGIN_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html><html lang='de'><head><title>Login | HANIMAT</title>
<meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no'>
<style>
@import url('https://fonts.googleapis.com/css2?family=Inter:wght@300;400;600;800&display=swap');
:root { --brand: #FF9F1C; --bg: #0F1115; --panel: #181A20; --text: #FFFFFF; --border: #2A2D35; }
body { height: 100vh; display: flex; flex-direction: column; align-items: center; justify-content: center; font-family: system-ui, sans-serif; background: var(--bg); color: var(--text); margin: 0; padding: 20px; box-sizing: border-box; }
.login-wrap { width: 100%; max-width: 340px; text-align: center; }
.logo-area { margin-bottom: 2.5rem; }
.brand-name { font-size: 2.8rem; font-weight: 800; color: var(--text); letter-spacing: -1px; margin: 0; line-height: 1; }
.brand-name span { color: var(--brand); }
.brand-sub { font-size: 0.9rem; color: #666; font-weight: 500; margin-top: 5px; letter-spacing: 0.5px; }
.card { background: var(--panel); padding: 2.5rem; border-radius: 20px; border: 1px solid var(--border); box-shadow: 0 20px 40px rgba(0,0,0,0.4); }
input { width: 100%; padding: 1.1rem; margin-bottom: 1.5rem; background: #08090B; border: 1px solid var(--border); border-radius: 12px; color: white; font-size: 1.1rem; text-align: center; outline: none; transition: 0.2s; box-sizing: border-box; }
input:focus { border-color: var(--brand); box-shadow: 0 0 0 3px rgba(255, 159, 28, 0.15); }
button { width: 100%; padding: 1.1rem; background: var(--brand); color: #000; border: none; border-radius: 12px; font-size: 1.1rem; font-weight: 700; cursor: pointer; transition: 0.2s; }
button:hover { transform: translateY(-2px); box-shadow: 0 10px 20px rgba(255, 159, 28, 0.2); }
.copy { margin-top: 2rem; font-size: 0.75rem; color: #444; }
.copy a { color: #555; text-decoration: none; }
</style></head><body>
<div class='login-wrap'>
  <div class='logo-area'>
    <h1 class='brand-name'>HANI<span>MAT</span></h1>
    <div class='brand-sub'>Thomas Schöpf</div>
  </div>
  <div class='card'>
    <form action='/login' method='post'>
      <input type='password' name='password' placeholder='Passwort' required autofocus>
      <button type='submit'>Anmelden</button>
    </form>
  </div>
  <div class='copy'>&copy; 2026 Thomas Schöpf (Hanimat Projekt)<br><a href='https://www.hanimat.at'>www.hanimat.at</a></div>
</div>
</body></html>
)HTML";
  server.send_P(200, "text/html", LOGIN_HTML);
}

/**
 * @brief Serviert index.html direkt aus LittleFS via streamFile (gepuffert, schnell).
 *        Konfigurationsdaten werden per /api/config und /api/status nachgeladen (app.js).
 */
static void showDashboard() {
  if (!streamAsset("/index.html", "text/html; charset=UTF-8")) {
    server.send(500, "text/plain; charset=UTF-8",
      "Web-Interface fehlt! LittleFS nicht geflasht? "
      "Bitte 'Upload Filesystem Image' ausführen.");
  }
}

/** @brief Liefert das Woerterbuch der Weboberflaeche fuer die eingestellte Sprache ({} = Deutsch). */
static void handleLangJson() {
  server.sendHeader("Cache-Control", "no-cache");
  const char* dict = langWebJson(currentLang); // Uebersetzungen aus lang/<sprache>.json
  if (dict) server.send_P(200, "application/json; charset=UTF-8", dict);
  else      server.send(200, "application/json", "{}"); // Deutsch = Originaltexte
}

// =================================================================
//  ROUTEN
// =================================================================

/** @brief Alte Adressen der Einstellungsseiten -> Dashboard-Seite (Inhalt laedt app.js). */
static void redirectTo(const char* hash) {
  server.sendHeader("Location", String("/#") + hash, true);
  server.send(302, "text/plain", "");
}

void setupWebServer() {
  // Cookie (Sitzung), X-Hanimat-Ajax (Antwort als JSON, CSRF-Schutz) und Origin (CSRF-Schutz
  // fuer klassische Formulare) werden in den Handlern gelesen. Host liest der WebServer immer.
  const char* headerKeys[] = { "Cookie", "X-Hanimat-Ajax", "Origin" };
  server.collectHeaders(headerKeys, 3);

  server.on("/",          HTTP_GET, handleRoot);
  server.on("/app.js",    HTTP_GET, handleAppJs);
  server.on("/style.css", HTTP_GET, handleStyleCss);
  server.on("/lang.json", HTTP_GET, handleLangJson);
  server.on("/login",     HTTP_POST, handleLogin);
  server.on("/logout",    HTTP_GET,  handleLogout);

  // Uebersicht
  server.on("/resetcrashcount", HTTP_POST, handleResetCrashCount);
  server.on("/resetsalesstats", HTTP_POST, handleResetSalesStats);
  server.on("/resetcashbox",    HTTP_POST, handleResetCashBox);
  server.on("/addcredit",       HTTP_POST, handleAddCreditWeb);
  server.on("/resetcredit",     HTTP_POST, handleResetCreditWeb);
  server.on("/opencashslot",    HTTP_POST, handleOpenCashSlotWeb);

  // Faecher & Relais
  server.on("/refill",           HTTP_POST, handleRefillWeb);
  server.on("/refillall",        HTTP_POST, handleRefillAllWeb);
  server.on("/toggleslotlock",   HTTP_POST, handleToggleSlotLockWeb);
  server.on("/updateprice",      HTTP_POST, handleUpdatePriceWeb);
  server.on("/updateslots",      HTTP_POST, handleUpdateSlotsWeb);
  server.on("/setcashslot",      HTTP_POST, handleSetCashSlotWeb);
  server.on("/triggerrelay",     HTTP_POST, handleTriggerRelayWeb);
  server.on("/triggerallrelays", HTTP_POST, handleTriggerAllRelaysWeb);
  server.on("/openemptyslots",   HTTP_POST, handleOpenEmptySlotsWeb);

  // Einstellungen
  server.on("/savetimingconfig",   HTTP_POST, handleSaveTimingConfig);
  server.on("/savetelegramconfig", HTTP_POST, handleSaveTelegramConfig);
  server.on("/sendtesttelegram",   HTTP_POST, handleSendTestTelegram);
  server.on("/saveserviceconfig",  HTTP_POST, handleSaveServiceConfig);
  server.on("/savedisplayconfig",  HTTP_POST, handleSaveDisplayConfig);
  server.on("/savepaymentconfig",  HTTP_POST, handleSavePaymentConfig);
  server.on("/changepassword",     HTTP_POST, handleChangePasswordWeb);
  server.on("/setwifi",            HTTP_POST, handleSetWifi);
  server.on("/setstaticip",        HTTP_POST, handleSetStaticIPWeb);
  server.on("/sethostname",        HTTP_POST, handleSetHostname);
  server.on("/savewireguard",      HTTP_POST, handleSaveWireGuard);
  server.on("/wggenkey",           HTTP_POST, handleWgGenKey);
  server.on("/savesumup",          HTTP_POST, handleSaveSumUp);
  server.on("/pairsumup",          HTTP_POST, handlePairSumUp);
  server.on("/disconnectsumup",    HTTP_POST, handleDisconnectSumUp);
  server.on("/checksumup",         HTTP_GET,  handleCheckSumUp);
  server.on("/timingconfig",   HTTP_GET, []() { redirectTo("timing-config"); });
  server.on("/telegramconfig", HTTP_GET, []() { redirectTo("telegram-config"); });
  server.on("/displayconfig",  HTTP_GET, []() { redirectTo("display-config"); });
  server.on("/paymentconfig",  HTTP_GET, []() { redirectTo("payment-config"); });

  // Daten fuer app.js
  server.on("/api/status",   HTTP_GET, handleApiStatus);
  server.on("/api/config",   HTTP_GET, handleApiConfig);
  server.on("/logdata",      HTTP_GET, handleLogDataRequest);
  server.on("/eventlogdata", HTTP_GET, handleEventLogDataRequest);
  server.on("/saleslog",     HTTP_GET, handleSalesLog);

  // Einstellungen sichern / wiederherstellen (backup.cpp)
  server.on("/api/backup",  HTTP_GET,  handleBackupDownload);
  server.on("/api/restore", HTTP_POST, handleBackupRestore);

  // Updates (web_update.cpp)
  server.on("/otaupdate",           HTTP_GET,  handleOTAUpdatePage);
  server.on("/check-online-update", HTTP_GET,  handleCheckOnlineUpdate);
  server.on("/start-full-update",   HTTP_POST, handleStartFullUpdate);
  server.on("/ota-upload",          HTTP_POST, handleOTAUploadDone, handleOTAFileUpload);
  server.on("/ota-upload-fs",       HTTP_POST, handleOTAUploadDone, handleOTAFileUploadFs);

  server.onNotFound([]() {
    server.send(404, "text/plain", "Seite nicht gefunden.");
    logf("Web: 404 %s", server.uri().c_str());
  });

  server.begin();
}
