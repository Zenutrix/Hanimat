#pragma once
// =================================================================
//  ZAHLUNG: Guthaben, Muenzen/Scheine, Warenausgabe, Verkaufslog, SumUp
// =================================================================
#include <Arduino.h>
#include "config.h"

// --- Guthaben ---
/**
 * @brief Haelt creditCents in [0, maxCreditCents + cardCreditCents] (Kartenzahlungen werden nie
 *        gekappt). Nach JEDER Aenderung von creditCents aufrufen.
 */
void enforceCreditCap();
/** @brief Zentrale Stelle fuer jede Guthaben-Erhoehung (Muenze, Schein, Karte, manuell). */
void addCredit(int amountCents);
/** @brief Setzt das Guthaben auf 0, sichert sofort und protokolliert den Grund. */
void resetCredit(const String &reason);
/**
 * @brief Sichert Guthaben und Kassenstand im NVS (nur bei Aenderung, ausser force).
 * @return false, wenn ein Wert nicht geschrieben werden konnte (wird dann spaeter wiederholt).
 */
bool saveCreditToNVS(bool force = false);
/** @brief Guthaben/Kassenstand sichern (spaetestens NVS_SAVE_DELAY nach der ersten Aenderung), Auto-/Idle-Reset, Telegram-Warnschwelle. */
void processCreditHousekeeping();

// --- Bargeld ---
void paymentInitInputs();          // Pins + Interrupts fuer Muenz- und Scheinpruefer
void processAcceptedCoin();
void processBillAcceptorPulses();
/** @brief true, solange der Scheinpruefer wegen der Guthaben-Obergrenze gesperrt ist (Hinweis am Display). */
bool billBlockedByCreditCap();

// --- Warenausgabe ---
void scheduleDispense(int slot, PaymentMethod method);
void processDispenseJob();

// --- Verkaufslog (Ringpuffer, persistent auf LittleFS) ---
struct SaleLogEntry {
  char time[20];     // "dd.MM. HH:mm:ss" oder "NNNs" (Fallback)
  int  slot;         // 0-basiert
  int  priceCents;
  PaymentMethod method;
};
constexpr int SALE_LOG_SIZE = 50;
constexpr const char* SALE_LOG_FILE = "/salelog.bin"; // auch fuer die Sicherung beim WebIF-Update
extern SaleLogEntry saleLog[SALE_LOG_SIZE];
extern int saleLogCount;
extern int saleLogNext;
void loadSaleLog();  // erwartet eine offene preferences-Session (Umzug alter NVS-Daten)
void clearSaleLog();

// --- SumUp-Kartenzahlung ---
void processSumUp();  // Taste, Statusabfrage, Timeout, Nachkontrolle - in jedem loop()-Durchlauf
/**
 * @brief Beim Start (nach loadSettings): offene bzw. noch nachzupruefende Kartenzahlungen aus dem
 *        NVS uebernehmen - sie werden nachkontrolliert, sobald WLAN da ist (bezahlt -> Guthaben).
 */
void sumUpRestorePending();
/** @brief true, solange noch eine abgebrochene Kartenzahlung nachkontrolliert wird. */
bool sumUpLateCheckPending();
/**
 * @brief true, solange ein Kartenzahlungs-Stand nur im RAM liegt (Nachkontroll-Liste nicht im NVS
 *        gesichert oder Gutschrift-Vormerkung noch nicht abgeschlossen) - dann nicht neu starten.
 *        Gesicherte Nachkontrollen laufen nach einem Neustart weiter (sumUpRestorePending).
 */
bool sumUpNvsUnsaved();
/**
 * @brief Netzwerk-Task antwortet nicht: laufende Kartenzahlung abbrechen. Eine evtl. doch bezahlte
 *        Transaktion wird wie nach jedem Abbruch nachkontrolliert.
 */
void sumUpAbortStuck();
