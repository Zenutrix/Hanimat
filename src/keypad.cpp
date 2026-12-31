// =================================================================
//  TASTATUR & BEDIENABLAUF (siehe keypad.h)
// =================================================================
#include "keypad.h"
#include "state.h"
#include "log.h"
#include "util.h"
#include "i18n.h"
#include "audio.h"
#include "display.h"
#include "payment.h"
#include "network.h"

// Pins und Groesse der Tastatur-Matrix: config.h (KEYPAD_ROW_PINS / KEYPAD_COL_PINS)
static const char keys[KEYPAD_ROWS][KEYPAD_COLS] = {
  {'1','2','3'},
  {'4','5','6'},
  {'7','8','9'},
  {'*','0','#'}
};
static const uint8_t (&rowPins)[KEYPAD_ROWS] = KEYPAD_ROW_PINS; // GPIO Zeilen
static const uint8_t (&colPins)[KEYPAD_COLS] = KEYPAD_COL_PINS; // GPIO Spalten
static const unsigned long KEYPAD_DEBOUNCE_PERIOD = 50;    // Entprellzeit

static char lastPhysicallyPressedKey = 0;
static char lastReturnedKey = 0;
static unsigned long releaseStartTime = 0; // erste "keine Taste"-Messung, waehrend noch eine gilt (0 = keine)
static unsigned long lastKeyPressTime = 0;

// --- Abholfach-PIN: Sperre nach zu vielen Fehlversuchen (nur RAM) ---
// Nach PIN_MAX_FAILS falschen Codes ist die Code-Eingabe fuer dieses Fach gesperrt:
// 1 min, bei erneuten Fehlversuchen jeweils doppelt so lange, hoechstens 30 min.
// Ein richtiger Code setzt alles zurueck. Ohne Sperre waeren alle 10.000 Codes in wenigen
// Stunden durchprobiert.
static const uint8_t       PIN_MAX_FAILS     = 5;
static const unsigned long PIN_LOCK_BASE_MS  = 60UL * 1000UL;
static const unsigned long PIN_LOCK_MAX_MS   = 30UL * 60UL * 1000UL;
static uint8_t       pinFailCount[MAX_SLOTS];
static uint8_t       pinLockLevel[MAX_SLOTS];  // Anzahl Sperren seit dem letzten richtigen Code
static bool          pinLocked[MAX_SLOTS];
static unsigned long pinLockStart[MAX_SLOTS];

/** @brief Dauer der n-ten Sperre (n >= 1): 1, 2, 4, 8, 16, 30, 30 ... min. */
static unsigned long pinLockDurationMs(uint8_t level) {
  unsigned long ms = PIN_LOCK_BASE_MS;
  for (uint8_t i = 1; i < level && ms < PIN_LOCK_MAX_MS; i++) ms *= 2;
  return ms < PIN_LOCK_MAX_MS ? ms : PIN_LOCK_MAX_MS;
}

/** @brief Restliche Sperrzeit des Fachs in ms (0 = nicht gesperrt). */
static unsigned long pinLockRemainingMs(int slot) {
  if (slot < 0 || slot >= MAX_SLOTS || !pinLocked[slot]) return 0;
  unsigned long elapsed  = millis() - pinLockStart[slot];
  unsigned long duration = pinLockDurationMs(pinLockLevel[slot]);
  if (elapsed >= duration) {
    pinLocked[slot] = false;
    return 0;
  }
  return duration - elapsed;
}

/** @brief Zeigt die Sperre am Display (Restzeit in ganzen Minuten, aufgerundet). */
static void showPinLocked(unsigned long remainingMs) {
  int minutes = (int)((remainingMs + 59999UL) / 60000UL);
  String wait = (minutes == 1) ? String(tr(S_ERR_WAIT_1MIN)) : trf(S_ERR_WAIT_MIN_FMT, minutes);
  displayErrorMessage(tr(S_ERR_CODE_LOCKED), tr(S_ERR_TOO_MANY), trf(S_PICKUP_SLOT_FMT, selectedSlot + 1), wait,
                      MSG_WARN | MSG_LAST_ACCENT, MsgHint::BACK);
}

/** @brief Stellen der Fachnummer: ab 100 Faechern 3, sonst 2. */
static size_t maxSlotDigits() { return activeSlots > 99 ? 3 : 2; }

static void processKeypadSelection(bool finalize = false);
static void processPickupPinKey(char key);

void keypadInit() {
  for (int i = 0; i < KEYPAD_ROWS; i++) {
    pinMode(rowPins[i], OUTPUT);
    digitalWrite(rowPins[i], LOW);
  }
  for (int i = 0; i < KEYPAD_COLS; i++) {
    pinMode(colPins[i], INPUT);
  }
}

void processInputTimeouts() {
  // Waehrend der Ausgabe nichts zuruecksetzen ("VIELEN DANK" bleibt stehen)
  if (dispenseJob.active) return;
  // Inaktivitaet: Display auf Standardansicht zuruecksetzen
  if (millis() - lastUserInteractionTime > DISPLAY_TIMEOUT && currentSystemState != CurrentSystemState::IDLE) {
    logMessage("Display: Zeit abgelaufen, zurueck zur Startansicht.");
    resetDisplayToDefault();
  }
  // Teil-Eingabe im Puffer (z.B. "1" bei 16 Faechern wartet auf die 2. Ziffer).
  // Auch bei schon gewaehltem Fach leeren (die Auswahl bleibt), sonst haengt sich die
  // naechste Ziffer an die alte an.
  if (keypadInputBuffer.length() > 0 &&
      millis() - lastKeypadInputTime > KEYPAD_INPUT_TIMEOUT) {
    logf("Tastatur: Eingabe-Timeout, Eingabe '%s' verworfen.", keypadInputBuffer.c_str());
    keypadInputBuffer.clear();
    displayNeedsUpdate = true;
  }
  // Fachauswahl
  if (selectedSlot != -1 && millis() - slotSelectedTime > SLOT_SELECTION_TIMEOUT) {
    logMessage("Tastatur: Fachauswahl abgelaufen.");
    resetDisplayToDefault();
  }
}

void resetDisplayToDefault() {
  selectedSlot = -1;
  keypadInputBuffer.clear();
  pinEntryBuffer.clear();
  // Eine laufende Ausgabe behaelt ihren Zustand (z.B. bei Display-Timeout waehrend der Ausgabe)
  currentSystemState = dispenseJob.active ? CurrentSystemState::DISPENSING : CurrentSystemState::IDLE;
  displayNeedsUpdate = true;
  lastUserInteractionTime = millis();
}

void processKeypad() {
  char key = manualGetKeyState();
  if (key == 0) return; // Kein neuer Tastendruck

  // Waehrend der Warenausgabe keine Bedienung: die Tastatur soll den Zustand DISPENSING
  // (Display "VIELEN DANK", Ablauf der Ausgabe) nicht zuruecksetzen.
  if (dispenseJob.active) {
    logf("Tastatur: Taste '%c' ignoriert (Ausgabe laeuft).", key);
    return;
  }

  playKeyPressBeep();
  logf("Tastatur: Taste '%c'.", key);
  lastUserInteractionTime = millis();

  if (currentSystemState == CurrentSystemState::PICKUP_PIN_ENTRY) {
    processPickupPinKey(key);
    return;
  }

  currentSystemState = CurrentSystemState::USER_INTERACTION;

  if (isdigit(key)) {
    lastKeypadInputTime = millis();

    // Logik fuer 1- bis 2-stellige (ab 100 Faechern bis 3-stellige) Fachnummern
    if (keypadInputBuffer.length() >= maxSlotDigits()) {
      keypadInputBuffer.clear(); // Buffer voll -> zuruecksetzen
    }
    keypadInputBuffer.append(key);
    logf("Tastatur: Eingabe '%s'.", keypadInputBuffer.c_str());
    processKeypadSelection();

  } else if (key == '#') { // Auswahl bestaetigen oder Kauf ausloesen
    if (keypadInputBuffer.length() > 0) {
      logf("Tastatur: # bestaetigt Eingabe '%s'.", keypadInputBuffer.c_str());
      processKeypadSelection(true);
    }
      
    if (selectedSlot != -1) {
      bool pickupEmpty = isPickupSlotEmpty(selectedSlot);
      if (slotLocked[selectedSlot]) {
        displayErrorMessage(tr(S_LOCKED), tr(S_LOCKED_INFO), trf(S_SLOT_FMT, selectedSlot + 1), "",
                            MSG_WARN, MsgHint::OTHER_SLOT);
      } else if (!slotAvailable[selectedSlot] || pickupEmpty) {
        displayErrorMessage(tr(S_EMPTY), tr(S_EMPTY_INFO), trf(S_SLOT_FMT, selectedSlot + 1),
                            creditCents > 0 ? tr(S_CREDIT_KEPT) : "", MSG_WARN, MsgHint::OTHER_SLOT);
      } else if (slotIsPickup[selectedSlot] && pinLockRemainingMs(selectedSlot) > 0) {
        logf("Abholfach: Fach %d - Code-Eingabe noch gesperrt.", selectedSlot + 1);
        showPinLocked(pinLockRemainingMs(selectedSlot));
      } else if (slotIsPickup[selectedSlot]) {
        logf("Abholfach: Fach %d ausgewaehlt, wechsle zu PIN-Eingabe.", selectedSlot + 1);
        pinEntryBuffer.clear(); // Kunde tippt den kompletten Code selbst, inkl. der eigenen fuehrenden "0"
        slotSelectedTime = millis(); // Timer fuer SLOT_SELECTION_TIMEOUT neu starten (PIN-Eingabe braucht mehr Zeit)
        currentSystemState = CurrentSystemState::PICKUP_PIN_ENTRY;
        displayNeedsUpdate = true;
      } else if (creditCents >= slotPriceCents[selectedSlot]) {
        logf("Kauf: Fach %d, Guthaben %s EUR, Preis %s EUR.", selectedSlot + 1, centsToEurStr(creditCents).c_str(), centsToEurStr(slotPriceCents[selectedSlot]).c_str());
        scheduleDispense(selectedSlot, PaymentMethod::CASH);
      } else {
        int missingCents = slotPriceCents[selectedSlot] - creditCents;
        displayErrorMessage(trf(S_ERR_MISSING_FMT, moneyStr(missingCents).c_str()), tr(S_ERR_INSERT),
                            trf(S_SLOT_FMT, selectedSlot + 1), "", MSG_ACCENT);
      }
    } else {
      // Nicht ueberschreiben, falls processKeypadSelection() gerade schon einen Fehler zeigt
      if (!errorDisplayActive) displayErrorMessage(tr(S_ERR_NO_SLOT), tr(S_ERR_PLEASE_CHOOSE), "", "",
                                                   MSG_WARN, MsgHint::CHOOSE_SLOT);
    }
    keypadInputBuffer.clear(); // Buffer nach '#' leeren
    
} else if (key == '*') { // Abbrechen/zuruecksetzen
    logMessage("Tastatur: * - Auswahl zurueckgesetzt.");
    resetDisplayToDefault();
}
  displayNeedsUpdate = true;
}

/**
 * @brief Verarbeitet den Tastatur-Eingabepuffer zur Fachauswahl.
 */
static void processKeypadSelection(bool finalize) {
  if (keypadInputBuffer.isEmpty()) return;

  int slotNum = keypadInputBuffer.toInt();

  // Geldfach ist am Automaten nicht waehlbar (oeffnet nur ueber das Web-Interface)
  if (slotNum >= 1 && slotNum <= activeSlots && isCashSlot(slotNum - 1)) {
    selectedSlot = -1;
    // "1" kann noch der Anfang von "12" sein -> erst bei '#' oder fertiger Eingabe ablehnen
    bool mayContinue = !finalize && keypadInputBuffer.length() < maxSlotDigits() &&
                       slotNum * 10 <= activeSlots;
    if (!mayContinue) {
      displayErrorMessage(tr(S_ERR_INVALID), trf(S_ERR_INVALID_INFO_FMT, activeSlots),
                          trf(S_ERR_SLOT_FMT, keypadInputBuffer.c_str()), "", MSG_WARN, MsgHint::CHOOSE_SLOT);
      keypadInputBuffer.clear();
    }
    displayNeedsUpdate = true;
    return;
  }

  if (slotNum >= 1 && slotNum <= activeSlots) {
    selectedSlot = slotNum - 1;
    logf("Tastatur: Fach %d gewaehlt.", selectedSlot + 1);
    slotSelectedTime = millis();
    currentSystemState = CurrentSystemState::USER_INTERACTION;

    // Final, wenn die Stellen voll sind oder keine groessere Fachnummer mit diesen Ziffern beginnt
    bool isFinal = keypadInputBuffer.length() >= maxSlotDigits() || slotNum * 10 > activeSlots;
      
    if (isFinal) {
      keypadInputBuffer.clear();
    } else {
      logMessage("Tastatur: Warte auf weitere Ziffer oder #.");
    }

  } else {
    if (keypadInputBuffer.length() >= 2) {
      // Mehrstellige Eingabe komplett ungültig
      displayErrorMessage(tr(S_ERR_INVALID), trf(S_ERR_INVALID_INFO_FMT, activeSlots),
                          trf(S_ERR_SLOT_FMT, keypadInputBuffer.c_str()), "", MSG_WARN, MsgHint::CHOOSE_SLOT);
      selectedSlot = -1;
      keypadInputBuffer.clear();
    } else {
      // 1-stellige Eingabe ungültig (z.B. "0") — sofort leeren, kein Haengenbleiben
      logf("Tastatur: Ungueltige Ziffer '%s' verworfen.", keypadInputBuffer.c_str());
      keypadInputBuffer.clear();
      selectedSlot = -1;
    }
  }
  displayNeedsUpdate = true;
}

/**
 * @brief Verarbeitet einen Tastendruck waehrend der PIN-Eingabe fuer ein Abholfach.
 *        Wird von processKeypad() aufgerufen, solange currentSystemState == PICKUP_PIN_ENTRY.
 */
static void processPickupPinKey(char key) {
  if (isdigit(key)) {
    if (pinEntryBuffer.length() < 4) {
      pinEntryBuffer.append(key);
      slotSelectedTime = millis(); // Aktive Eingabe verlaengert das Zeitfenster
      logf("Abholfach: PIN-Eingabe %u/%u Ziffern.", (unsigned)pinEntryBuffer.length(), (unsigned)strlen(slotPinCode[selectedSlot]));
    }
  } else if (key == '#') {
    unsigned long lockLeft = pinLockRemainingMs(selectedSlot);
    if (lockLeft > 0) {
      // Sicherheitsnetz: gesperrt (z.B. Sperre waehrend der Eingabe ausgeloest) -> nicht pruefen
      showPinLocked(lockLeft);
    } else if (pinEntryBuffer == slotPinCode[selectedSlot]) {
      logf("Abholfach: PIN korrekt fuer Fach %d.", selectedSlot + 1);
      pinFailCount[selectedSlot] = 0;
      pinLockLevel[selectedSlot] = 0;
      scheduleDispense(selectedSlot, PaymentMethod::PICKUP);
    } else {
      int slot = selectedSlot;
      if (pinFailCount[slot] < 255) pinFailCount[slot]++;
      logf("Abholfach: PIN falsch fuer Fach %d (%d/%d).", slot + 1, pinFailCount[slot], PIN_MAX_FAILS);
      if (pinFailCount[slot] >= PIN_MAX_FAILS) {
        pinFailCount[slot] = 0;
        if (pinLockLevel[slot] < 255) pinLockLevel[slot]++;
        pinLocked[slot]    = true;
        pinLockStart[slot] = millis();
        int minutes = (int)(pinLockDurationMs(pinLockLevel[slot]) / 60000UL);
        logEventf("SICHERHEIT: Abholfach %d nach %d falschen Codes fuer %d min gesperrt (Sperre Nr. %d).",
                  slot + 1, PIN_MAX_FAILS, minutes, pinLockLevel[slot]);
        if (telegramNotifyBruteForce) {
          sendTelegramMessage(trf(T_PIN_LOCKED, slot + 1, PIN_MAX_FAILS, minutes), true);
        }
        showPinLocked(pinLockRemainingMs(slot));
      } else {
        displayErrorMessage(tr(S_ERR_CODE_WRONG), tr(S_ERR_TRY_AGAIN), trf(S_PICKUP_SLOT_FMT, slot + 1));
      }
    }
    pinEntryBuffer.clear();
  } else if (key == '*') {
    logMessage("Abholfach: PIN-Eingabe abgebrochen.");
    resetDisplayToDefault();
  }
  displayNeedsUpdate = true;
}

char manualGetKeyState() {
  char currentPhysicalKey = 0;

  // Zeilen durchlaufen
  for (int r = 0; r < KEYPAD_ROWS; r++) {
    digitalWrite(rowPins[r], HIGH); // Eine Zeile aktivieren
    // Alle Spalten dieser Zeile pruefen
    for (int c = 0; c < KEYPAD_COLS; c++) {
      if (digitalRead(colPins[c]) == HIGH) {
        currentPhysicalKey = keys[r][c];
        break;
      }
    }
    digitalWrite(rowPins[r], LOW); // Zeile deaktivieren
    if (currentPhysicalKey != 0) {
      break;
    }
  }

  unsigned long now = millis();

  // Loslassen entprellen: eine einzelne 0-Messung bei gehaltener Taste zaehlt nicht, sonst
  // wuerde dieselbe Taste doppelt gemeldet. Erst 50 ms stabil "keine Taste" gilt.
  if (currentPhysicalKey == 0 && lastPhysicallyPressedKey != 0) {
    if (releaseStartTime == 0) releaseStartTime = now;
    if (now - releaseStartTime < KEYPAD_DEBOUNCE_PERIOD) return 0;
  }
  releaseStartTime = 0;

  // Entprell-Logik
  if (currentPhysicalKey != lastPhysicallyPressedKey) {
    lastKeyPressTime = now;
    lastPhysicallyPressedKey = currentPhysicalKey;
    if (currentPhysicalKey == 0) {
        lastReturnedKey = 0; // Zurueckgegebene Taste beim Loslassen zuruecksetzen
    }
    return 0; // Bei erstem Druck/Loslassen nichts zurueckgeben
  }

  // Wenn Taste laenger als die Entprellzeit gehalten wird, einmal zurueckgeben
  if (currentPhysicalKey != 0 && (now - lastKeyPressTime > KEYPAD_DEBOUNCE_PERIOD)) {
    if (currentPhysicalKey != lastReturnedKey) {
      lastReturnedKey = currentPhysicalKey;
      return currentPhysicalKey;
    }
  }
   
  return 0; // Kein gueltiger Tastendruck
}
