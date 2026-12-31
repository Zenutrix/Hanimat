#pragma once
// =================================================================
//  WEBOBERFLAECHE
// =================================================================
#include <WebServer.h>

extern WebServer server;

void setupWebServer();
/** @brief Anfragen bedienen und abgelaufene Sitzung beenden (in jedem loop()-Durchlauf). */
void webLoop();

// --- Fuer die Handler (web.cpp, web_update.cpp) ---
bool isAuth();
/**
 * @brief Prueft die Anmeldung; sendet sonst 401 und liefert false.
 * @param countsAsActivity false fuer automatische Abfragen (Dashboard-Aktualisierung): die sollen
 *        weder die Sitzung verlaengern noch den Wartungs-Neustart blockieren.
 */
bool requireAuth(bool countsAsActivity = true);
/**
 * @brief CSRF-Schutz: Stammt die Anfrage von der eigenen Weboberflaeche? Ja, wenn app.js den
 *        Header X-Hanimat-Ajax mitschickt (fremde Seiten koennen ihn nicht setzen) oder der
 *        Browser-Header Origin auf diesen Automaten zeigt (klassische Formulare alter WebIFs).
 *        requireAuth() prueft das fuer alle Nicht-GET-Anfragen selbst.
 */
bool requestFromOwnPage();
/** @brief Text fuer einen JSON-String (ohne Anfuehrungszeichen): escaped ", Backslash und alle Steuerzeichen. */
String jsonEscape(const String &s);

constexpr uint8_t REPLY_RELOAD  = 1; // Dashboard soll die Seite neu laden (z.B. Sprache geaendert)
constexpr uint8_t REPLY_RESTART = 2; // Automat startet gleich neu
/**
 * @brief Einheitliche Antwort auf Formulare. Das Dashboard (app.js, Header X-Hanimat-Ajax) bekommt
 *        JSON {ok, msg, arg} und zeigt die Meldung an, ohne die Seite zu verlassen. Ohne JavaScript
 *        bzw. mit einem alten WebIF gibt es eine kurze Seite mit automatischer Weiterleitung.
 * @param msg  Deutscher Text, "%1" wird durch arg ersetzt. Dient im Browser als Uebersetzungs-Schluessel.
 * @param page Dashboard-Seite fuer die Weiterleitung (z.B. "slots-config"), "" = Uebersicht.
 */
void webReply(int code, const char* msg, const String& arg = String(), const char* page = "", uint8_t flags = 0);

// web_update.cpp
void handleCheckOnlineUpdate();
void handleStartFullUpdate();
void handleOTAUpdatePage();
void handleOTAFileUpload();
void handleOTAFileUploadFs();
void handleOTAUploadDone();
