#pragma once
// =================================================================
//  GEMEINSAMER LAUFZEIT-ZUSTAND
//  Variablen, die mehrere Module lesen/schreiben. Definiert in state.cpp.
//  Modul-interne Variablen stehen als static in der jeweiligen .cpp-Datei.
//
//  Threading: Fast alles laeuft im Arduino-loop()-Task. Der Netzwerk-Task (network.cpp)
//  liest nur einfache Flags (bool) und nie die String-Variablen hier.
// =================================================================
#include "config.h"
#include "SumUpController.h"

// --- Zeiten (im Webif einstellbar, Millisekunden) ---
extern unsigned long COIN_PROCESSING_DELAY;
extern unsigned long BILL_ISR_DEBOUNCE_MS;
extern unsigned long BILL_GROUP_PROCESSING_TIMEOUT_MS;
extern unsigned long DISPENSE_RELAY_ON_TIME;
extern unsigned long DISPENSE_DISPLAY_TIME; // Anzeigedauer der Ausgabe, unabhaengig von der Relaiszeit
/** @brief Wie lange der Ausgabe-Bildschirm steht: Anzeigedauer, aber nie kuerzer als die Relaiszeit. */
inline unsigned long dispenseShowTimeMs() {
  return DISPENSE_DISPLAY_TIME > DISPENSE_RELAY_ON_TIME ? DISPENSE_DISPLAY_TIME : DISPENSE_RELAY_ON_TIME;
}
extern unsigned long KEYPAD_INPUT_TIMEOUT;
extern unsigned long WEB_TIMEOUT;
extern unsigned long SLOT_SELECTION_TIMEOUT;
extern unsigned long DISPLAY_TIMEOUT;

// --- System ---
extern CurrentSystemState currentSystemState;
extern String installedFsVersion;
extern String deviceHostname; // WLAN-Hostname und mDNS-Name ("<name>.local"), NVS "hostname"
extern bool   otaUpdateInProgress;
extern unsigned long bootTime;
extern unsigned long lastUserInteractionTime;
extern unsigned long lastActivityTimeWeb;
extern bool   displayNeedsUpdate;
extern DrawnMode lastDrawnMode;
extern bool   errorDisplayActive;
extern unsigned long errorDisplayStart;

// --- Absturzprotokoll ---
extern String lastResetReason;
extern bool   wasUnexpectedReset;
extern int    crashCount;
extern bool   pendingCrashTelegram;
extern bool   crashThrottled; // Absturzschleife: Meldung/NVS-Eintrag dieses Starts unterdrueckt

// --- Faecher ---
extern int  activeSlots;
extern int  slotPriceCents[MAX_SLOTS];
extern bool slotAvailable[MAX_SLOTS];
extern bool slotLocked[MAX_SLOTS];
extern int  slotSalesCount[MAX_SLOTS];
// Abholfach-Daten heap-allokiert (Groesse activeSlots), weil der statische RAM knapp ist
extern bool  *slotIsPickup;     // true = Abholfach (kein Preis, PIN-Code statt Kauf)
extern char (*slotPinCode)[7];  // "" = kein Code hinterlegt, sonst 4 Ziffern + Nullterminator
extern int  cashSlotIndex;      // Geldfach, 0-basiert, -1 = keins

/** @brief Abholfach ohne hinterlegten Code = faktisch leer (gemeinsame Definition fuer Keypad und Display). */
inline bool isPickupSlotEmpty(int slot) { return slotIsPickup[slot] && slotPinCode[slot][0] == '\0'; }
/** @brief Geldfach: am Automaten nicht waehlbar, zaehlt nicht zum Bestand, oeffnet nur ueber das Webif. */
inline bool isCashSlot(int slot) { return slot >= 0 && slot == cashSlotIndex; }

// --- Eingabe ---
/** @brief Kleiner fester Eingabepuffer (statt String: kein Heap, keine Fragmentierung). */
template<size_t N> struct InputBuffer {
  char   buf[N + 1] = {0};
  size_t len = 0;
  size_t length() const      { return len; }
  bool   isEmpty() const     { return len == 0; }
  const char* c_str() const  { return buf; }
  int    toInt() const       { return atoi(buf); }
  void   clear()             { len = 0; buf[0] = 0; }
  bool   append(char c)      { if (len >= N) return false; buf[len++] = c; buf[len] = 0; return true; }
  bool   operator==(const char* s) const { return strcmp(buf, s) == 0; }
};
extern InputBuffer<3> keypadInputBuffer; // Fachnummer (1-2 Ziffern, ab 100 Faechern bis 3)
extern unsigned long lastKeypadInputTime;
extern int    selectedSlot;
extern unsigned long slotSelectedTime;
extern InputBuffer<6> pinEntryBuffer; // Abholfach-Code

// --- Guthaben & Statistik (alle Betraege in Cent) ---
extern int  creditCents;
extern int  cardCreditCents;   // Anteil des Guthabens aus Kartenzahlungen (nur RAM)
extern int  manualCreditCents; // Anteil aus manueller Aufladung im Webif (nur RAM)
extern int  maxCreditCents;
extern int  maxTopUpCents;
extern int  lastCreditSavedCents;
extern unsigned long lastCreditChangeTime;
extern int  cashBoxCents;      // Kassenstand: eingeworfenes Bargeld seit dem letzten Leeren
extern int  lastCashBoxSavedCents;
extern int  totalRevenueCents;
extern bool autoCreditResetEnabled;
extern int  autoCreditResetHour;
extern int  autoCreditResetMinute;
extern bool idleCreditResetEnabled;
extern int  idleCreditResetMinutes;

// --- Zahlungskanaele ---
extern int  pulseValues[7];
extern int  billValues[17];
extern bool coinAcceptorEnabled;
extern bool billAcceptorEnabled;
extern volatile unsigned long lastRelayChangeTime; // auch im Scheinpruefer-ISR gelesen
extern DispenseJob dispenseJob;

// --- SumUp ---
extern String sumupApiKey;
extern String sumupMerchantId;
extern String sumupReaderId;
extern bool   sumupEnabled;
extern unsigned long sumupTimeout;
extern SumUpController sumUp;
extern bool   isSumUpTransactionActive;
extern String currentSumUpTxId;
extern int    pendingSumUpAmountCents; // an SumUp geschickter Betrag (bei Erfolg 1:1 gutgeschrieben)
extern int    pendingSumUpPriceCents;  // Fachpreis beim Zahlungsstart (Snapshot fuer den Umsatz)
extern bool   pendingSumUpWasMixed;    // beim Start war schon Bar-Guthaben vorhanden
extern int    pendingSumUpSlot;        // Fach beim Zahlungsstart
extern unsigned long sumUpStartTime;
extern unsigned long lastSumUpCheckTime;
// Nachkontrolle nach Abbruch/Timeout: modul-intern in payment.cpp (sumUpLateCheckPending())

// --- Telegram ---
extern bool   telegramEnabled;
extern String telegramBotToken;
extern String telegramChatId;
extern bool   telegramNotifyOnSale;
extern bool   telegramNotifyAlmostEmpty;
extern bool   telegramNotifyEmpty;
extern bool   telegramNotifyCrash;
extern bool   telegramNotifyBruteForce;
extern bool   telegramNotifyCreditThreshold;
extern int    creditWarnThresholdCents;
extern int    almostEmptyThreshold;
extern bool   statusEnabled;

// --- Display & Ton ---
extern String displaySlogan;
extern String displayFooter;
extern bool   displayWhiteMode;
extern bool   soundEnabled;

// --- Service-Menue am Automaten (Taster S1 kurz druecken, siehe service.h) ---
extern bool   serviceMenuEnabled;     // im Webif eingeschaltet (ab Werk aus)
extern String serviceMenuPin;         // "" = keine PIN, sonst genau 4 Ziffern
extern bool   serviceMenuCashAllowed; // Geldfach im Service-Menue oeffnen erlaubt (ab Werk aus)

// --- Fernzugriff (WireGuard, siehe wg_tunnel.h) ---
// Gelesen nur beim Start des Tunnels (Kopie im Task) - Aenderung im Webif startet den Automaten neu.
extern bool   wgEnabled;
extern String wgAddress;       // eigene Tunnel-IP, z.B. "10.8.0.2"
extern int    wgPrefix;        // Praefixlaenge des VPN-Netzes, z.B. 24
extern String wgPrivateKey;    // eigener privater Schluessel (Base64) - geht nie an den Browser
extern String wgPeerPublicKey; // oeffentlicher Schluessel des Servers (Base64)
extern String wgEndpointHost;  // Server: DNS-Name oder IP
extern int    wgPort;          // UDP-Port des Servers
extern int    wgKeepalive;     // Keepalive in Sekunden (0 = aus)

// --- Weboberflaeche ---
extern String savedPassword;
