#pragma once
// =================================================================
//  AUDIO: Summer (Tastenton, Muenz-/Schein-Beep, Fehlerton, Kaufmelodie)
//  Alles nicht-blockierend; processAudio() muss in jedem loop()-Durchlauf laufen.
//  Mit soundEnabled = false bleibt der Summer stumm.
// =================================================================
void audioInit();
void processAudio();
void playThankYouMelody();
void startBeep(int freq, int durationMs);
void playErrorSound();
void playKeyPressBeep();
void stopAllSounds();
