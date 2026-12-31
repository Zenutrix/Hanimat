#pragma once
// =================================================================
//  SERVICE-MENUE AM AUTOMATEN (Taster S1 kurz druecken, im Webif einschaltbar)
//
//  Taster S1 (GPIO 34, WIFI_RESET_BUTTON) kurz druecken -> Service-Menue, wenn im Webif
//  eingeschaltet. 2 s halten bleibt das Reset-Menue (main.cpp). Bedienung nur mit der Tastatur:
//  Faecher auffuellen, oeffnen, sperren/entsperren, Uebersicht, optional Geldfach.
//  Preise und Einstellungen gibt es hier nicht.
//
//  Waehrend des Service: kein Verkauf (Tastatur-Kauf aus, Scheinpruefer gesperrt, SumUp-Taste
//  ignoriert). Muenzen lassen sich nicht sperren - sie werden normal gutgeschrieben.
// =================================================================
#include <Arduino.h>

/** @brief true, solange das Service-Menue (inkl. PIN-Abfrage) offen ist. */
bool serviceMenuActive();
/** @brief Taster S1 kurz gedrueckt (aus processResetButton). */
void serviceButtonShortPress();
/** @brief Im loop() statt processKeypad(), solange serviceMenuActive(). */
void processServiceMenu();

enum class ServiceExit : uint8_t {
  NORMAL,  // "Service beendet" mit Zusammenfassung anzeigen
  SILENT,  // Standardanzeige, kein Abschluss-Screen (z.B. Reset-Menue folgt)
  KEEP     // Anzeige/Systemzustand nicht anfassen (Update laeuft)
};
/** @brief Service beenden (Log, Telegram-Zusammenfassung, Screen freigeben). */
void serviceExit(const char *reason, ServiceExit mode);

// --- Zustand eines Fachs fuer Uebersicht/Zaehler (auch display.cpp) ---
enum class SvcSlot : uint8_t { READY, EMPTY, LOCKED, CASH, PICKUP };
SvcSlot serviceSlotState(int slot);
