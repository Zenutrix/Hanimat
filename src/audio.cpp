// =================================================================
//  AUDIO (siehe audio.h)
// =================================================================
#include "audio.h"
#include "state.h"

static const int BUZZER_CHANNEL = 0;

// Kaufmelodie: aufsteigendes C-Dur Arpeggio
//                                C4   E4   G4   C5    E5    G5
static const int MELODY_NOTES[]     = {  262,  330,  392,  523,  659,  784 };
static const int MELODY_DURATIONS[] = {   80,   80,   80,  100,  100,  600 };
static const int MELODY_LENGTH      = 6;
static const int MELODY_NOTE_GAP    = 25; // ms Pause zwischen zwei Noten

static bool          melodyActive      = false;
static int           melodyNoteIndex   = 0;
static unsigned long melodyNoteStart   = 0;
static bool          melodyNotePlaying = false; // true = Ton laeuft, false = Pause

// Einzel-Beep mit optionaler zweiter Stufe (Fehlerklang 2500 Hz -> 2000 Hz).
// Start + Dauer statt Endzeitpunkt: bleibt beim millis()-Ueberlauf nach 49,7 Tagen korrekt.
static bool          beepActive       = false;
static unsigned long beepStart        = 0;
static unsigned long beepDuration     = 0;
static bool          beepHasNextTone  = false;
static int           beepNextFreq     = 0;
static unsigned long beepNextDuration = 0;

void audioInit() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  ledcSetup(BUZZER_CHANNEL, 2000, 8);
  ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);
}

void playThankYouMelody() {
  if (!soundEnabled) return;
  beepActive        = false;
  melodyActive      = true;
  melodyNoteIndex   = 0;
  melodyNotePlaying = true;
  melodyNoteStart   = millis();
  ledcWriteTone(BUZZER_CHANNEL, MELODY_NOTES[0]);
}

static void processMelody() {
  if (!melodyActive) return;
  unsigned long now = millis();

  if (melodyNotePlaying) {
    if (now - melodyNoteStart >= (unsigned long)MELODY_DURATIONS[melodyNoteIndex]) {
      ledcWriteTone(BUZZER_CHANNEL, 0);
      melodyNotePlaying = false;
      melodyNoteStart   = now;
    }
  } else if (now - melodyNoteStart >= (unsigned long)MELODY_NOTE_GAP) {
    melodyNoteIndex++;
    if (melodyNoteIndex >= MELODY_LENGTH) {
      melodyActive    = false;
      melodyNoteIndex = 0;
    } else {
      ledcWriteTone(BUZZER_CHANNEL, MELODY_NOTES[melodyNoteIndex]);
      melodyNotePlaying = true;
      melodyNoteStart   = now;
    }
  }
}

static void processSingleBeep() {
  if (!beepActive) return;
  if (millis() - beepStart < beepDuration) return;
  if (beepHasNextTone) {
    ledcWriteTone(BUZZER_CHANNEL, beepNextFreq);
    beepStart       = millis();
    beepDuration    = beepNextDuration;
    beepHasNextTone = false;
  } else {
    ledcWriteTone(BUZZER_CHANNEL, 0);
    beepActive = false;
  }
}

void processAudio() {
  processMelody();
  processSingleBeep();
}

void startBeep(int freq, int durationMs) {
  if (!soundEnabled) return;
  melodyActive    = false; // laufende Melodie stoppen
  beepActive      = true;
  beepStart       = millis();
  beepDuration    = durationMs;
  beepHasNextTone = false;
  ledcWriteTone(BUZZER_CHANNEL, freq);
}

void playErrorSound() {
  if (!soundEnabled) return;
  startBeep(2500, 150);
  beepHasNextTone  = true;
  beepNextFreq     = 2000;
  beepNextDuration = 250;
}

void playKeyPressBeep() {
  startBeep(2800, 50);
}

void stopAllSounds() {
  melodyActive = false;
  beepActive   = false;
  ledcWriteTone(BUZZER_CHANNEL, 0);
}
