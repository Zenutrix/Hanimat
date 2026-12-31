#pragma once
// =================================================================
//  KLEINE HILFSFUNKTIONEN
// =================================================================
#include <Arduino.h>

/**
 * @brief Text fuer das Display vorbereiten: Zeichen, die die Display-Schriften haben (ASCII, Umlaute,
 *        Euro ... siehe tools/gen_fonts.py), bleiben erhalten; andere Latin-1-Buchstaben werden zum
 *        naechsten ASCII-Zeichen (z.B. a mit Akzent -> a), alles uebrige faellt weg.
 */
String toDisplayAscii(const String &in);

/** @brief Cent -> Geldbetrag mit Waehrung in der aktuellen Sprache, z.B. "5,00 \u20ac" (de) bzw. "\u20ac5.00" (en). */
String moneyStr(int cents);

/** @brief Cent -> "X.YY" (ohne Einheit), z.B. 510 -> "5.10". */
String centsToEurStr(int cents);

/**
 * @brief Setzt den Loop-Watchdog zurueck. In jeder Operation aufrufen, die (auch zusammen mit
 *        anderen im selben Loop-Durchlauf) laenger blockieren kann: Netzwerk, OTA, Uploads.
 *        Tut nichts, solange der Watchdog noch nicht aktiv ist (Setup).
 */
void feedWatchdog();
void enableLoopWatchdog();

/**
 * @brief Kontrollierter Neustart: alle Relais AUS, Guthaben sichern, Grund ins Ereignis-Log.
 * @param saveCredit false nur beim Werksreset (sonst wuerde das Guthaben wieder ins geloeschte NVS geschrieben).
 */
[[noreturn]] void safeRestart(const char* reason, bool saveCredit = true);

/** @brief true, sobald seit 'since' mindestens 'ms' vergangen sind (ueberlaufsicher nach 49,7 Tagen). */
inline bool elapsedSince(unsigned long since, unsigned long ms) { return millis() - since >= ms; }
