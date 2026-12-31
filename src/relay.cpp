// =================================================================
//  RELAIS (siehe relay.h)
// =================================================================
#include "relay.h"
#include <Wire.h>
#include "state.h"
#include "log.h"
#include "i18n.h"
#include "network.h"

static uint16_t expanderOutputStates[NUM_EXPANDERS]; // Soll-Zustand je Expander (Bit = Relais)

// Expander, deren AUS-Befehl fehlgeschlagen ist (Bitmaske). Solange gesetzt, ist die Relais-Spule
// evtl. noch bestromt -> Wiederholung im Hintergrund, keine Verkaeufe.
static uint8_t       relayOffPending   = 0;
static uint8_t       relayInitFailed   = 0; // Expander, deren AUS beim Start fehlschlug (Bitmaske)
static unsigned long relayFaultSince   = 0;
static unsigned long lastRelayRetry    = 0;
static int           relayRetryRounds  = 0;
static bool          relayFaultReported = false;

// --- Wartungs-Jobs (nicht blockierend) ---
static bool          singleActive   = false;
static int           singleSlot     = -1;
static unsigned long singleStart    = 0;
static unsigned long singleDuration = 1000;

static bool          seqActive     = false;
static int           seqSlot       = 0;
static unsigned long seqPhaseStart = 0;
static bool          seqRelayOn    = false; // true = AN-Phase (300 ms), false = Pause (100 ms)
static bool          seqEmptyOnly  = false;
static bool          seqSkipPickup = false; // Service-Menue: Abholfaecher auslassen
static bool          seqStopAfter  = false; // nach dem laufenden Fach beenden (Service-Menue: Taste *)
static int           seqOpened     = 0;     // in dieser Sequenz bisher eingeschaltete Faecher

static void startI2C() {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN); // Pins siehe config.h (= ESP32-Standard 21/22)
  Wire.setClock(400000L); // Fast-Mode 400 kHz
  Wire.setTimeout(50);    // ms je Uebertragung (frueher 3 s bei haengendem Bus)
}

/**
 * @brief Schreibt beide Ausgangs-Ports eines Expanders, schaltet dann die Pins auf Ausgang und
 *        liest die Ausgaenge zurueck.
 *        Reihenfolge wichtig: Nach einem Reset steht das Ausgangsregister des PCA9555 auf "alle 1".
 *        Wuerde zuerst auf Ausgang geschaltet, zoegen kurz ALLE Relais der Platine an.
 *        Die Konfiguration wird bei jedem Schreiben erneuert: Hatte die Platine einen Spannungseinbruch,
 *        stehen ihre Pins wieder auf Eingang - das Schreiben wuerde sonst "erfolgreich" ins Leere gehen.
 *        Ein Lesefehler allein gilt nicht als Fehler, eine abweichende Rueckmeldung schon.
 */
static bool writeExpanderOutputs(int e) {
  uint8_t addr = RELAY_I2C_ADDRESS + e;
  Wire.beginTransmission(addr);
  Wire.write(0x02); // Ausgangs-Ports 0+1
  Wire.write((uint8_t)(expanderOutputStates[e] & 0xFF));
  Wire.write((uint8_t)(expanderOutputStates[e] >> 8));
  if (Wire.endTransmission() != 0) return false;

  Wire.beginTransmission(addr);
  Wire.write(0x06); // Konfiguration: alle Pins als Ausgang
  Wire.write(0x00);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) return false;

  Wire.beginTransmission(addr);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return true;
  if (Wire.requestFrom((int)addr, 2) != 2) return true;
  uint16_t readBack = Wire.read();
  readBack |= (uint16_t)Wire.read() << 8;
  return readBack == expanderOutputStates[e];
}

void relayInit() {
  startI2C();
  // Alle Relais sofort in definierten AUS-Zustand zwingen. Jede Adresse einzeln: eine fehlende
  // Platine (z.B. Jumper auf 0x22 statt 0x21) darf die folgenden nicht unbenutzbar machen.
  String found;
  for (int e = 0; e < NUM_EXPANDERS; e++) {
    expanderOutputStates[e] = 0x0000;
    if (writeExpanderOutputs(e)) {
      if (found.length() > 0) found += ", ";
      found += String(e + 1) + " (0x" + String(RELAY_I2C_ADDRESS + e, HEX) + ")";
    } else {
      relayInitFailed |= (uint8_t)(1 << e); // ob die Platine benoetigt wird, zeigt erst loadSettings()
    }
  }
  if (found.length() > 0) logf("Relais: Platinen gefunden: %s", found.c_str());
  else                    logMessage("FEHLER: Keine Relais-Platine gefunden!");
}

/** @brief Alle Ausgaenge eines Expanders laut Soll-Zustand schreiben, bis zu 3 Versuche. */
static bool writeExpanderRetry(int e) {
  for (int attempt = 0; attempt < 3; attempt++) {
    lastRelayChangeTime = millis(); // Schaltvorgang -> Scheinpruefer-Stoerfenster
    if (writeExpanderOutputs(e)) {
      lastRelayChangeTime = millis();
      return true;
    }
    delay(2);
  }
  return false;
}

/** @brief AUS-Befehl ist fehlgeschlagen: Wiederholung im Hintergrund, Verkauf gesperrt. */
static void markRelayOffPending(int e) {
  if (relayOffPending == 0) relayFaultSince = millis();
  relayOffPending |= (uint8_t)(1 << e);
}

void relayEnsureOffAfterBoot() {
  for (int e = 0; e < NUM_EXPANDERS && e * RELAYS_PER_EXPANDER < activeSlots; e++) {
    if (!(relayInitFailed & (1 << e))) continue;
    if (writeExpanderRetry(e)) {
      logf("Relais: Platine %d beim zweiten Versuch ausgeschaltet.", e + 1);
    } else {
      markRelayOffPending(e);
      logEventf("RELAIS-FEHLER: Platine %d beim Start nicht erreichbar - AUS wird im Hintergrund wiederholt.", e + 1);
    }
  }
  relayInitFailed = 0;
}

void relayAllOff() {
  singleActive = false;
  seqActive    = false;
  for (int e = 0; e < NUM_EXPANDERS; e++) {
    expanderOutputStates[e] = 0x0000;
    bool needed = e * RELAYS_PER_EXPANDER < activeSlots;
    if (!writeExpanderRetry(e) && needed) {
      logEventf("RELAIS-FEHLER: Platine %d liess sich vor dem Neustart nicht ausschalten.", e + 1);
    }
  }
}

bool checkRelayBoardOnline(int slot) {
  int expander = (slot >= 0 && slot < MAX_SLOTS) ? slot / RELAYS_PER_EXPANDER : 0;
  uint8_t addr = RELAY_I2C_ADDRESS + expander;
  Wire.beginTransmission(addr);
  byte error = Wire.endTransmission();
  if (error != 0) {
    logf("FEHLER: Relais-Platine %d fuer Fach %d nicht erreichbar (Adresse 0x%X, Code %d)",
         expander + 1, slot + 1, addr, error);
  }
  return error == 0;
}

bool controlSlotRelay(int slot, bool activate) {
  if (slot < 0 || slot >= MAX_SLOTS) {
    logf("FEHLER: Ungueltiges Fach fuer Relais: %d", slot);
    return false;
  }
  int      expander = slot / RELAYS_PER_EXPANDER;
  uint16_t bit      = (uint16_t)1 << (slot % RELAYS_PER_EXPANDER);

  // Zeitstempel schon VOR dem Schalten setzen (und danach erneut): Stoerimpulse am
  // Scheinpruefer-Eingang entstehen beim Schaltvorgang selbst, der Scheinpruefer-ISR
  // ignoriert Flanken kurz danach (siehe billAcceptorISR in payment.cpp).
  lastRelayChangeTime = millis();
  if (activate) {
    expanderOutputStates[expander] |= bit;
    if (!writeExpanderOutputs(expander)) {
      // Soll-Bit zuruecknehmen: sonst wuerde der naechste Schaltbefehl auf diesem Expander
      // das Relais unbeabsichtigt einschalten (und niemand schaltet es wieder aus).
      expanderOutputStates[expander] &= ~bit;
      logf("FEHLER: Relais Fach %d liess sich nicht einschalten (Adresse 0x%X).", slot + 1, RELAY_I2C_ADDRESS + expander);
      // Der Chip kann den Befehl trotzdem uebernommen haben (z.B. nur die Quittung gestoert)
      // -> aktiv AUS schreiben, sonst bliebe die Spule bestromt.
      if (!writeExpanderRetry(expander)) {
        markRelayOffPending(expander);
        logEventf("RELAIS-FEHLER: Fach %d nach fehlgeschlagenem Einschalten nicht ausschaltbar - wird im Hintergrund wiederholt.", slot + 1);
      }
      return false;
    }
    logf("Relais Fach %d AN.", slot + 1);
    lastRelayChangeTime = millis();
    return true;
  }

  expanderOutputStates[expander] &= ~bit;
  if (writeExpanderRetry(expander)) {
    logf("Relais Fach %d AUS.", slot + 1);
    return true;
  }
  markRelayOffPending(expander);
  logEventf("RELAIS-FEHLER: Fach %d liess sich nicht ausschalten - wird im Hintergrund wiederholt.", slot + 1);
  return false;
}

bool relayFaultActive() {
  return relayOffPending != 0;
}

/** @brief Wiederholt fehlgeschlagene AUS-Befehle alle 250 ms; setzt nach 3 Runden den I2C-Bus neu auf. */
static void processRelayOffRetries() {
  if (relayOffPending == 0) return;
  if (millis() - lastRelayRetry < 250) return;
  lastRelayRetry = millis();

  for (int e = 0; e < NUM_EXPANDERS; e++) {
    if (!(relayOffPending & (1 << e))) continue;
    lastRelayChangeTime = millis(); // Schaltvorgang -> Scheinpruefer-Stoerfenster (siehe controlSlotRelay)
    if (writeExpanderOutputs(e)) {
      relayOffPending &= (uint8_t)~(1 << e);
      lastRelayChangeTime = millis();
      logEventf("Relais: Ausschalten auf Platine %d nach Wiederholung erfolgreich.", e + 1);
    }
  }

  if (relayOffPending == 0) {
    if (relayFaultReported) sendTelegramMessage(trf(T_RELAY_OK), true);
    relayRetryRounds   = 0;
    relayFaultReported = false;
    return;
  }

  if (++relayRetryRounds % 3 == 0) {
    logMessage("Relais: I2C-Bus wird neu gestartet.");
    Wire.end();
    startI2C();
  }
  if (!relayFaultReported && millis() - relayFaultSince > 2000) {
    relayFaultReported = true;
    logEvent("RELAIS-FEHLER: Relais bleibt evtl. eingeschaltet! Verkauf gesperrt, bis es wieder aus ist.");
    sendTelegramMessage(trf(T_RELAY_FAULT), true);
  }
}

/**
 * @brief Naechstes Fach ab 'from' fuer die Relais-Sequenzen. Das Geldfach wird nie angefahren,
 *        bei emptyOnly auch keine vollen/gesperrten Faecher, bei skipPickup keine Abholfaecher.
 * @return Fach-Index oder activeSlots, wenn keines mehr folgt.
 */
static int nextSequenceSlot(int from, bool emptyOnly, bool skipPickup) {
  for (int i = from; i < activeSlots; i++) {
    if (isCashSlot(i)) continue;
    if (skipPickup && slotIsPickup[i]) continue;
    if (emptyOnly && (slotAvailable[i] || slotLocked[i])) continue;
    return i;
  }
  return activeSlots;
}

bool relayTestsActive() {
  return singleActive || seqActive;
}

void relayAbortTests() {
  if (seqActive) {
    controlSlotRelay(seqSlot, false);
    seqActive = false;
    logMessage("Relais: Sequenz abgebrochen.");
  }
  if (singleActive) {
    controlSlotRelay(singleSlot, false);
    singleActive = false;
    logMessage("Relais: Einzeltest abgebrochen.");
  }
}

bool relayStartSingle(int slot, unsigned long durationMs) {
  relayAbortTests(); // ein noch laufender Test wuerde sein Relais sonst nie mehr ausschalten
  if (!controlSlotRelay(slot, true)) return false;
  singleActive   = true;
  singleSlot     = slot;
  singleStart    = millis();
  singleDuration = durationMs;
  return true;
}

bool relayStartSequence(bool emptyOnly, bool skipPickup) {
  relayAbortTests();
  int first = nextSequenceSlot(0, emptyOnly, skipPickup);
  if (first >= activeSlots) return false;
  controlSlotRelay(first, true);
  seqActive     = true;
  seqSlot       = first;
  seqPhaseStart = millis();
  seqRelayOn    = true;
  seqEmptyOnly  = emptyOnly;
  seqSkipPickup = skipPickup;
  seqStopAfter  = false;
  seqOpened     = 1;
  return true;
}

bool relaySequenceActive() {
  return seqActive;
}

int relaySequenceOpened() {
  return seqOpened;
}

int relaySequenceSlot() {
  return seqActive ? seqSlot : -1;
}

void relayStopSequenceAfterCurrent() {
  if (seqActive) seqStopAfter = true;
}

void processRelayJobs() {
  unsigned long now = millis();

  // Einzeltest bzw. Geldfach-Oeffnung: Relais nach Ablauf der Dauer ausschalten
  if (singleActive && now - singleStart >= singleDuration) {
    controlSlotRelay(singleSlot, false);
    singleActive = false;
  }

  // Sequenz: Faecher nacheinander (300 ms AN / 100 ms Pause)
  if (seqActive) {
    if (seqRelayOn) {
      if (now - seqPhaseStart >= 300) {
        controlSlotRelay(seqSlot, false);
        seqRelayOn    = false;
        seqPhaseStart = now;
      }
    } else if (now - seqPhaseStart >= 100) {
      seqSlot = seqStopAfter ? activeSlots : nextSequenceSlot(seqSlot + 1, seqEmptyOnly, seqSkipPickup);
      if (seqSlot >= activeSlots) {
        seqActive = false;
        logMessage(seqStopAfter ? "Relais: Sequenz nach dem laufenden Fach beendet." : "Relais: Sequenz abgeschlossen.");
      } else if (relayFaultActive() || !controlSlotRelay(seqSlot, true)) {
        // Relais-/I2C-Fehler: keine weiteren Faecher schalten
        seqActive = false;
        logEvent("Relais: Sequenz wegen Relais-Fehler abgebrochen.");
      } else {
        seqOpened++;
        seqRelayOn    = true;
        seqPhaseStart = now;
      }
    }
  }

  processRelayOffRetries();
}
