#pragma once
// =================================================================
//  DISPLAY (LVGL-Oberflaeche am Automaten)
// =================================================================
#include <Arduino.h>

class WiFiManager;

void initDisplay();      // TFT + LVGL starten, alle Screens anlegen
void displayTick();      // LVGL-Timer (in jedem loop()-Durchlauf)
void applyLVGLTheme();   // nach Aenderung von displayWhiteMode (true = heller Modus)
void applyLanguage();    // nach Aenderung von currentLang
void updateDisplayScreen();

void displayStartupScreen();
void displayOfflineModeScreen(const String &ip);
void displayWifiConnectedScreen(const String &ip, const String &version);
void displayResetScreen(int mode); // 0 Menue, 1/2 Bestaetigen WLAN/Werksreset, 3/4 laeuft
void configModeCallback(WiFiManager *myWiFiManager);
/** @brief WLAN-Setup-Status (Verbinden/Fehler) im Setup-Screen; error = rote Ueberschrift. */
void displayWifiSetupStatus(const char *title, const char *l1, const char *l2, const char *l3, bool error);
void displayOTAMessageTFT(const String &line1, const String &line2 = "", const String &line3 = "");
void displayOTAProgressTFT(int pct);
void displayCardPaymentScreen(const String &line1, const String &line2);
// Meldungs-Screen: Farbe des seitlichen Balkens (+ MSG_LAST_ACCENT: letzte Zeile in Honig)
enum : uint8_t { MSG_WARN = 0, MSG_OK = 1, MSG_MUTED = 2, MSG_ACCENT = 3, MSG_TEXT = 4, MSG_LAST_ACCENT = 0x10 };
// Fusszeile des Meldungs-Screens
enum class MsgHint : uint8_t { NONE, OTHER_SLOT, CHOOSE_SLOT, BACK, OPERATOR };
/**
 * @brief Meldung fuer ERROR_DISPLAY_MS; danach setzt loop() die Anzeige zurueck.
 * @param title  grosse Ueberschrift (frueher Zeile 1)
 * @param line1  erste Textzeile (frueher Zeile 2)
 * @param kicker kleine Zeile ueber dem Titel ("" = "Hinweis")
 * @param line2  zweite Textzeile
 */
/** @brief Stoerung (Relais/Relais-Platine): "Automat - Stoerung", Guthaben-Hinweis, Fusszeile "Betreiber informieren". */
void displayFaultMessage();
void displayErrorMessage(const String &title, const String &line1 = "", const String &kicker = "",
                         const String &line2 = "", uint8_t style = MSG_WARN, MsgHint hint = MsgHint::NONE);

// ─── Service-Menue (Aufrufe aus service.cpp) ───
// style-Parameter: MSG_WARN / MSG_OK / MSG_MUTED / MSG_ACCENT / MSG_TEXT (Textfarbe)
/** @brief Hinweis "Service-Menue ist aus" fuer ERROR_DISPLAY_MS. */
void displayServiceDisabled();
/** @brief Hinweis "PIN gesperrt, wieder moeglich in n Minuten" fuer ERROR_DISPLAY_MS. */
void displayServicePinLocked(int minutes);
void displayServicePin(int entered, const char *caption, bool warn);
void displayServiceMenu(bool cashItem);
void displayServiceInput(const char *kicker, const char *digits, const char *status, uint8_t style,
                         const char *action, bool hasDigits);
void displayServiceDone(const char *title, const char *line1, uint8_t style1, const char *line2,
                        const char *k1, const char *l1, const char *k2 = nullptr, const char *l2 = nullptr);
void displayServiceCode(const char *kicker, const char *title, const char *digits, int active,
                        const char *line1, uint8_t style1, const char *line2,
                        const char *k1, const char *l1, const char *k2 = nullptr, const char *l2 = nullptr);
void displayServiceMessage(const char *kicker, const char *title, const String &body, const char *accent,
                           const char *small, uint8_t style, const char *k1, const char *l1,
                           const char *k2 = nullptr, const char *l2 = nullptr);
/** @brief Fach wird geoeffnet: multi = "Leere Faecher oeffnen" (Titel + Fortschritt, * bricht ab). */
void displayServiceOpen(const char *kicker, const char *big, bool multi, const char *line, const char *caption);
void displayServiceProgress(int permille, const char *line, const char *big = nullptr);
void displayServiceLock(int slot);
/** @brief Uebersicht: bis 16 Faecher grosse Kacheln (page 0), sonst Seite 'page' mit 32 kleinen Kacheln. */
void displayServiceTiles(int page);
/** @brief Uebersicht ab 17 Faechern: Liste der leeren und gesperrten Faecher. */
void displayServiceProblems();
/** @brief "Service beendet" + Zusammenfassung fuer ERROR_DISPLAY_MS, gibt den Service-Screen frei. */
void displayServiceEnded(const String &body);
/** @brief Service-Screen freigeben (LVGL-Speicher), ohne etwas anzuzeigen. */
void displayServiceClose();

/** @brief LVGL-Speicher: belegt jetzt, Spitzenwert seit Start und Gesamtgroesse (Bytes). */
void displayMemUsage(uint32_t &used, uint32_t &peak, uint32_t &total);
