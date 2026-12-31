#pragma once
// =================================================================
//  NETZWERK-TASK
//  Telegram-Versand und Status-Heartbeat laufen in einem eigenen FreeRTOS-Task auf Kern 0.
//  Vorher blockierte jeder Versand loop() fuer Sekunden (TLS-Handshake, bis zu 8 s Wartezeit
//  auf Telegram) - Tastatur, Muenzpruefer-Auswertung und Display standen so lange still.
//  Auch alle SumUp-Aufrufe der Kartenzahlung laufen hier (siehe unten).
// =================================================================
#include <Arduino.h>

void networkBegin();  // Task starten (nach dem WLAN-Setup)

/**
 * @brief Reiht eine Telegram-Nachricht ein (nicht blockierend, max. 6 in der Warteschlange).
 *        Sie bleibt, bis der Versand geklappt hat (Wiederholung mit wachsender Pause, begrenzt durch
 *        Anzahl Versuche und Alter).
 * @param important true = bei voller Warteschlange werden zuerst unwichtige Nachrichten verworfen.
 */
void sendTelegramMessage(const String& message, bool important = false);

/** @brief Telegram-Zugangsdaten an den Task uebergeben (nach Laden/Speichern der Einstellungen). */
void networkSetTelegramConfig(const String& token, const String& chatId);

/**
 * @brief true, wenn gerade nichts gesendet wird und nichts mehr zu senden ist (bzw. der Versand
 *        mehrfach gescheitert ist - das soll einen Wartungs-Neustart nicht aufhalten).
 */
bool networkIdle();

/** @brief true, wenn WLAN verbunden ist (und nicht im Offline-Modus). */
bool networkOnline();

// -----------------------------------------------------------------
//  SUMUP-AUFRUFE IM NETZWERK-TASK
//  payment.cpp gibt einen Auftrag ab und holt das Ergebnis spaeter ab - der loop() wartet nie
//  auf SumUp. Es laeuft immer nur ein Auftrag gleichzeitig.
// -----------------------------------------------------------------
enum class SumUpOp : uint8_t { START, STATUS, CANCEL_AND_STATUS };
struct SumUpResult {
  SumUpOp op;
  bool    ok;          // START: Checkout angelegt
  char    txId[64];    // START: neue Transaktions-ID
  char    status[16];  // STATUS/CANCEL_AND_STATUS: "SUCCESSFUL", "FAILED", "PENDING", "ERROR", "UNKNOWN"
  bool    cancelOk;    // CANCEL_AND_STATUS: SumUp hat den Abbruch am Terminal bestaetigt
  int16_t httpCode;    // START: HTTP-Code von SumUp (422 = Terminal offline/nicht bereit, <= 0 = Netz/Timeout)
};
/** @brief Auftrag abgeben. false, wenn noch ein Auftrag laeuft oder der Task fehlt. */
bool netSumUpSubmit(SumUpOp op, int amountCents, const String& txId);
/** @brief true + Ergebnis, sobald der Auftrag fertig ist. */
bool netSumUpTakeResult(SumUpResult& out);
/** @brief true, solange ein Auftrag abgegeben, aber das Ergebnis noch nicht abgeholt ist. */
bool netSumUpBusy();
/**
 * @brief Exklusiver Zugriff auf das sumUp-Objekt fuer direkte Aufrufe ausserhalb des Tasks
 *        (Webif: Koppeln, Pruefen, Einstellungen). Kann dauern, bis ein laufender Aufruf fertig ist.
 */
bool sumUpLock(uint32_t timeoutMs); // false = nach timeoutMs immer noch belegt (fuettert den Watchdog)
void sumUpUnlock();

// --- Ueberwachung des Tasks (siehe checkNetworkTask in status.cpp) ---
/** @brief Millisekunden seit dem letzten Lebenszeichen des Tasks (0, wenn es keinen Task gibt). */
unsigned long netTaskStallMs();
/** @brief Alter des laufenden SumUp-Auftrags in ms (0, wenn keiner offen ist). */
unsigned long netSumUpAgeMs();
