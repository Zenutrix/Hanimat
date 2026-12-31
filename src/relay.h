#pragma once
// =================================================================
//  RELAIS (I2C-Port-Expander, 16 Relais pro Platine ab Adresse 0x20)
// =================================================================
#include <Arduino.h>

void relayInit();                 // I2C starten, alle Relais AUS
/** @brief Nach loadSettings(): beim Start nicht erreichte Platinen der aktiven Faecher erneut ausschalten. */
void relayEnsureOffAfterBoot();
/** @brief Alle Relais aller Platinen AUS (mit Wiederholung), laufende Tests verwerfen - vor Neustarts. */
void relayAllOff();
/** @brief Ist die Relais-Platine erreichbar, auf der das Fach liegt (Fach 1-16 -> 0x20, 17-32 -> 0x21 ...)? */
bool checkRelayBoardOnline(int slot);
/**
 * @brief Schaltet das Relais eines Fachs. AUS wird bis zu 3x versucht und zurueckgelesen;
 *        klappt es nicht, wiederholt processRelayJobs() das Ausschalten im Hintergrund.
 * @return true bei Erfolg.
 */
bool controlSlotRelay(int slot, bool activate);
void processRelayJobs();          // Tests/Sequenzen + Wiederholung fehlgeschlagener AUS-Befehle
/** @brief true, solange ein Relais nicht ausgeschaltet werden konnte - dann keine Verkaeufe. */
bool relayFaultActive();

// --- Wartung (Webif) ---
bool relayTestsActive();
void relayAbortTests();           // laufenden Test/Sequenz abbrechen, Relais aus
bool relayStartSingle(int slot, unsigned long durationMs); // Relais fuer durationMs einschalten
/** @brief Alle (bzw. nur leere) Faecher nacheinander oeffnen, 300 ms AN / 100 ms Pause; skipPickup = ohne Abholfaecher. */
bool relayStartSequence(bool emptyOnly, bool skipPickup = false);
bool relaySequenceActive();
/** @brief Anzahl der in der laufenden/letzten Sequenz eingeschalteten Faecher (Fortschritt). */
int  relaySequenceOpened();
/** @brief Fach der laufenden Sequenz (0-basiert), -1 = keine. */
int  relaySequenceSlot();
/** @brief Sequenz nach dem gerade offenen Fach beenden (statt sofort abzubrechen). */
void relayStopSequenceAfterCurrent();
