#pragma once
// =================================================================
//  LOGGING
//  logMessage()/logf(): Ringpuffer im RAM (Webif "Logs", geht beim Neustart verloren).
//  logEvent()/logEventf(): zusaetzlich dauerhaft im Ereignis-Log auf LittleFS (ca. 3 Tage).
//  Alle Funktionen sind aus jedem Task aufrufbar (Mutex-geschuetzt).
//  Log-Sprache ist einheitlich Deutsch.
// =================================================================
#include <Arduino.h>

constexpr const char* EVENT_LOG_FILE     = "/eventlog.txt";
constexpr const char* EVENT_LOG_FILE_OLD = "/eventlog_old.txt";

void logInit();  // ganz am Anfang von setup() aufrufen
/** @brief Startet den Schreib-Task fuer das Ereignis-Log (nach LittleFS.begin()). */
void logStartEventWriter();
/**
 * @brief Ereignis-Log-Dateizugriffe anhalten/fortsetzen - zwingend vor LittleFS.end()
 *        (Webif-Update), sonst koennte der Schreib-Task mitten in die Partition schreiben.
 */
void logSuspendFileWrites();
void logResumeFileWrites();
void logMessage(const String& msg);
void logf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void logEvent(const String& msg);
void logEventf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

/** @brief Ruft fn fuer jede Zeile des RAM-Logs auf (aelteste zuerst). */
void logForEachLine(void (*fn)(const char* line, void* ctx), void* ctx);

/** @brief Zeitstempel "dd.mm. HH:MM:SS" bzw. Sekunden seit Boot, falls die Uhrzeit fehlt. */
void formatLogTimestamp(char* out, size_t outSize);
