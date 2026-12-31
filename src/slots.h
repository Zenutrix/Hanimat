#pragma once
// =================================================================
//  FACH-AKTIONEN (Auffuellen, Sperren) - gemeinsam fuer Webif und Service-Menue
//  Speichern im NVS, Bestandspruefung (Telegram) und Display-Aktualisierung passieren hier;
//  das Ereignis-Log schreibt der Aufrufer (mit eigenem Praefix "Web:" bzw. "Service:").
// =================================================================

enum class RefillResult : unsigned char { OK, CASH_SLOT, PICKUP_NO_CODE, LOCKED };

/** @brief Fach als aufgefuellt markieren (wie Webif /refill): Geldfach, Abholfach ohne Code und gesperrte Faecher nicht. */
RefillResult slotRefill(int slot);
/**
 * @brief Alle Faecher auffuellen (gesperrte bleiben, Geldfach nie).
 * @param includePickups true (Webif): Abholfaecher mit Code werden mit aufgefuellt, ohne Code uebersprungen;
 *                       false (Service-Menue): Abholfaecher werden gar nicht angefasst.
 * @param skippedPickups Abholfaecher ohne Code (nur bei includePickups)
 * @return Anzahl der Faecher, die vorher leer waren.
 */
int slotRefillAll(bool includePickups, int &skippedPickups);
/** @brief Sperre umschalten. false beim Geldfach (bleibt unveraendert). */
bool slotToggleLock(int slot);
