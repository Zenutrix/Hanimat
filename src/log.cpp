// =================================================================
//  LOGGING-SYSTEM (siehe log.h)
// =================================================================
#include "log.h"
#include <LittleFS.h>
#include <stdarg.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/queue.h>
#include <esp_system.h>

#define MAX_LOG_LINES    48
#define MAX_LOG_LINE_LEN 160  // Zeichen pro Eintrag (inkl. Zeitstempel); 48 x 160 = 7,5 KB RAM

// Fixes char-Array statt String-Array: kein Heap-Overhead, keine Fragmentierung
static char logBuffer[MAX_LOG_LINES][MAX_LOG_LINE_LEN];
static int  logIndex = 0;

// Seit dem Netzwerk-Task schreiben zwei Tasks ins Log -> Ringpuffer und Ereignis-Datei schuetzen
static SemaphoreHandle_t logMutex   = nullptr;
static SemaphoreHandle_t eventMutex = nullptr;

static const size_t EVENT_LOG_MAX_FILE_SIZE  = 8192; // 8 KB je Datei (aktuell + alt = max. ~16 KB)
static const size_t EVENT_LOG_MIN_FREE_SPACE = 8192; // Reserve - Dateisystem nie volllaufen lassen

// Das Ereignis-Log schreibt ein eigener Task: ein Dateizugriff dauert 10-30 ms, die sonst den
// loop() (Tasten, Muenzen, Ausgabe) aufhalten. Der Zeitstempel wird schon beim Aufruf gesetzt.
struct EventLine { char text[224]; };
static const int     EVENT_QUEUE_LEN  = 10;
static QueueHandle_t eventQueue       = nullptr;
static volatile bool fileWritesPaused = false;

void logInit() {
  memset(logBuffer, 0, sizeof(logBuffer));
  if (!logMutex)   logMutex   = xSemaphoreCreateMutex();
  if (!eventMutex) eventMutex = xSemaphoreCreateMutex();
}

static void lock(SemaphoreHandle_t m)   { if (m) xSemaphoreTake(m, portMAX_DELAY); }
static void unlock(SemaphoreHandle_t m) { if (m) xSemaphoreGive(m); }

void formatLogTimestamp(char* out, size_t outSize) {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 0)) {  // 0 ms Timeout - nicht blockierend
    strftime(out, outSize, "%d.%m. %H:%M:%S", &timeinfo);
  } else {
    snprintf(out, outSize, "%lus", millis() / 1000UL);
  }
}

/** @brief Kernfunktion: Zeitstempel + Nachricht in den Ringpuffer und auf Serial. */
static void logWrite(const char* msg) {
  char timeString[20];
  formatLogTimestamp(timeString, sizeof(timeString));
  lock(logMutex);
  snprintf(logBuffer[logIndex], MAX_LOG_LINE_LEN, "[%s] %s", timeString, msg);
  Serial.println(logBuffer[logIndex]);
  logIndex = (logIndex + 1) % MAX_LOG_LINES;
  unlock(logMutex);
}

void logMessage(const String& msg) {
  logWrite(msg.c_str());
}

void logf(const char* fmt, ...) {
  char buf[MAX_LOG_LINE_LEN - 25]; // Platz fuer den Zeitstempel lassen
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  logWrite(buf);
}

void logForEachLine(void (*fn)(const char* line, void* ctx), void* ctx) {
  // Unter dem Mutex nur kopieren, nicht senden (Senden kann dauern). Kopie auf dem Heap:
  // nur kurz gebraucht, der statische RAM ist knapp.
  char (*copy)[MAX_LOG_LINE_LEN] = (char (*)[MAX_LOG_LINE_LEN])malloc(sizeof(logBuffer));
  if (!copy) return;
  lock(logMutex);
  memcpy(copy, logBuffer, sizeof(logBuffer));
  int start = logIndex;
  unlock(logMutex);
  for (int i = 0; i < MAX_LOG_LINES; i++) {
    const char* line = copy[(start + i) % MAX_LOG_LINES];
    if (line[0] != '\0') fn(line, ctx);
  }
  free(copy);
}

static void persistEventLine(const char* line);

/** @brief Zeile mit Zeitstempel versehen und an den Schreib-Task geben (oder direkt schreiben). */
static void persistEventLog(const char* msg) {
  EventLine ev;
  char timeString[20];
  formatLogTimestamp(timeString, sizeof(timeString));
  snprintf(ev.text, sizeof(ev.text), "[%s] %s\n", timeString, msg);
  if (eventQueue && xQueueSend(eventQueue, &ev, 0) == pdTRUE) return;
  // Kein Task (frueher Start) oder Warteschlange voll: direkt schreiben - ausser waehrend eines
  // Webif-Updates, dann bleibt die Zeile nur im RAM-Log
  if (!fileWritesPaused) persistEventLine(ev.text);
}

/**
 * @brief Haengt eine fertige Zeile ans Ereignis-Log an, mit Groessen-Rotation und
 *        Speicherplatz-Absicherung (opfert noetigenfalls die aelteste Datei).
 */
static void persistEventLine(const char* line) {
  lock(eventMutex);
  if (fileWritesPaused) { unlock(eventMutex); return; }
  size_t freeSpace = LittleFS.totalBytes() - LittleFS.usedBytes();
  if (freeSpace < EVENT_LOG_MIN_FREE_SPACE && LittleFS.exists(EVENT_LOG_FILE_OLD)) {
    LittleFS.remove(EVENT_LOG_FILE_OLD); // Selbstheilung: aeltestes Log freigeben
    freeSpace = LittleFS.totalBytes() - LittleFS.usedBytes();
  }
  if (freeSpace >= EVENT_LOG_MIN_FREE_SPACE) {
    size_t currentSize = 0;
    File check = LittleFS.open(EVENT_LOG_FILE, "r");
    if (check) { currentSize = check.size(); check.close(); }

    if (currentSize + strlen(line) > EVENT_LOG_MAX_FILE_SIZE) {
      if (LittleFS.exists(EVENT_LOG_FILE_OLD)) LittleFS.remove(EVENT_LOG_FILE_OLD);
      if (LittleFS.exists(EVENT_LOG_FILE))     LittleFS.rename(EVENT_LOG_FILE, EVENT_LOG_FILE_OLD);
    }

    File f = LittleFS.open(EVENT_LOG_FILE, "a");
    if (f) { f.print(line); f.close(); }
  }
  unlock(eventMutex);
}

void logEvent(const String& msg) {
  logWrite(msg.c_str());
  persistEventLog(msg.c_str());
}

void logEventf(const char* fmt, ...) {
  // Eigener, groesserer Puffer (200 Zeichen) - lange Meldungen werden sonst abgeschnitten
  char buf[200];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);
  logWrite(buf);
  persistEventLog(buf);
}

// -----------------------------------------------------------------
//  Schreib-Task fuer das Ereignis-Log
// -----------------------------------------------------------------
static void eventWriterTask(void*) {
  EventLine ev;
  for (;;) {
    if (xQueueReceive(eventQueue, &ev, portMAX_DELAY) == pdTRUE) {
      while (fileWritesPaused) vTaskDelay(pdMS_TO_TICKS(100)); // Webif-Update: Zeile zurueckhalten
      persistEventLine(ev.text);
    }
  }
}

/** @brief Vor jedem ESP.restart(): noch wartende Zeilen schreiben (sonst fehlen die letzten Ereignisse). */
static void flushEventQueueOnShutdown() {
  if (!eventQueue || fileWritesPaused) return;
  EventLine ev;
  while (xQueueReceive(eventQueue, &ev, 0) == pdTRUE) persistEventLine(ev.text);
}

void logStartEventWriter() {
  if (eventQueue) return;
  eventQueue = xQueueCreate(EVENT_QUEUE_LEN, sizeof(EventLine));
  if (!eventQueue) return;
  if (xTaskCreatePinnedToCore(eventWriterTask, "evlog", 4096, nullptr, 1, nullptr, 0) != pdPASS) {
    vQueueDelete(eventQueue);
    eventQueue = nullptr;
    return;
  }
  esp_register_shutdown_handler(flushEventQueueOnShutdown);
}

void logSuspendFileWrites() {
  fileWritesPaused = true;
  lock(eventMutex);   // wartet, bis ein laufender Schreibvorgang fertig ist
  unlock(eventMutex);
}

void logResumeFileWrites() {
  fileWritesPaused = false;
}
