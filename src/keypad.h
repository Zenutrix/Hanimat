#pragma once
// =================================================================
//  TASTATUR & BEDIENABLAUF am Automaten
// =================================================================
void keypadInit();
/** @brief Liest die Tastatur-Matrix entprellt; liefert jede Taste genau einmal, sonst 0. */
char manualGetKeyState();
void processKeypad();
/** @brief Timeouts fuer Teil-Eingabe, Fachauswahl und Display-Ruhezustand. */
void processInputTimeouts();
/** @brief Auswahl/Eingaben verwerfen und Display auf die Standardansicht setzen. */
void resetDisplayToDefault();
