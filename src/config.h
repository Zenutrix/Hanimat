#pragma once
// =================================================================
//  KONFIGURATION: Versionen, Pins, Grenzen, gemeinsame Typen
//  Nur Konstanten und Typdefinitionen - keine Variablen (die stehen in state.h).
// =================================================================
#include <Arduino.h>
#include "logic.h" // PaymentMethod + reine Rechenlogik

// --- Firmware-Version ---
constexpr const char* FIRMWARE_VERSION = "V1.6.2";
constexpr const char* FS_VERSION       = "V1.6.2-fs1";

// --- Netzwerkname (WLAN-Hostname und mDNS "<name>.local"), im Webif aenderbar ---
constexpr const char* DEFAULT_HOSTNAME = "hanimat";

// --- Online-Update ---
constexpr const char* UPDATE_VERSION_URL  = "https://www.hanimat.at/DAT/update/version.json";
constexpr const char* UPDATE_FIRMWARE_URL = "https://www.hanimat.at/DAT/update/firmware.bin";
constexpr const char* UPDATE_FS_URL       = "https://www.hanimat.at/DAT/update/littlefs.bin";

// --- Faecher / Relais-Erweiterungen ---
constexpr int     RELAYS_PER_EXPANDER = 16;
constexpr int     NUM_EXPANDERS       = 8;
constexpr int     MAX_SLOTS           = RELAYS_PER_EXPANDER * NUM_EXPANDERS; // 128 Faecher max
constexpr uint8_t RELAY_I2C_ADDRESS   = 0x20; // erste Relais-Platine, weitere folgen mit 0x21, 0x22 ...

// --- Hardware-Pins (Gesamtuebersicht aller belegten GPIOs, ESP32-DevKit / esp32dev) ---
//   GPIO  0  SumUp-Zahlungstaste (SUMUP_BUTTON_PIN, aktiv LOW, zugleich Boot-Taste)
//   GPIO  2  Tastatur Spalte 1   (KEYPAD_COL_PINS)
//   GPIO  4  Display DC          (platformio.ini: TFT_DC)
//   GPIO  5  Muenzpruefer Impuls (COIN_ACCEPTOR_PIN)
//   GPIO 12  Tastatur Zeile 3    (KEYPAD_ROW_PINS)
//   GPIO 13  Tastatur Spalte 3   (KEYPAD_COL_PINS)
//   GPIO 14  Tastatur Zeile 2    (KEYPAD_ROW_PINS)
//   GPIO 15  Tastatur Zeile 1    (KEYPAD_ROW_PINS)
//   GPIO 16  Display RST         (platformio.ini: TFT_RST)
//   GPIO 17  Tastatur Zeile 4    (KEYPAD_ROW_PINS)
//   GPIO 18  Display SCK         (platformio.ini: TFT_SCLK)
//   GPIO 19  Tastatur Spalte 2   (KEYPAD_COL_PINS)
//   GPIO 21  I2C SDA Relais-Platinen (I2C_SDA_PIN)
//   GPIO 22  I2C SCL Relais-Platinen (I2C_SCL_PIN)
//   GPIO 23  Display MOSI        (platformio.ini: TFT_MOSI)
//   GPIO 25  Summer              (BUZZER_PIN)
//   GPIO 26  Display CS          (platformio.ini: TFT_CS)
//   GPIO 27  Offline-Schalter    (OFFLINE_MODE_PIN)
//   GPIO 32  Scheinpruefer Impuls (BILL_ACCEPTOR_PIN)
//   GPIO 33  Scheinpruefer Sperre (BILL_INHIBIT_PIN, HIGH = gesperrt)
//   GPIO 34  WLAN-Reset-Taste    (WIFI_RESET_BUTTON, nur Eingang)
// Die Display-Pins (ILI9341, kein MISO, kein Touch) stehen in platformio.ini, weil TFT_eSPI
// seine Einstellungen nur ueber Compiler-Schalter liest - hier nur zur Uebersicht.
constexpr int COIN_ACCEPTOR_PIN = 5;
constexpr int BILL_ACCEPTOR_PIN = 32;
constexpr int BILL_INHIBIT_PIN  = 33;
constexpr int WIFI_RESET_BUTTON = 34;
constexpr int BUZZER_PIN        = 25;
constexpr int OFFLINE_MODE_PIN  = 27;
constexpr int SUMUP_BUTTON_PIN  = 0;

// I2C-Bus der Relais-Platinen (= ESP32-Standardpins SDA/SCL von esp32dev)
constexpr int I2C_SDA_PIN = 21;
constexpr int I2C_SCL_PIN = 22;

// Tastatur 4x3 (Matrix): Zeilen werden als Ausgang angesteuert, Spalten gelesen
constexpr uint8_t KEYPAD_ROWS = 4;
constexpr uint8_t KEYPAD_COLS = 3;
constexpr uint8_t KEYPAD_ROW_PINS[KEYPAD_ROWS] = {15, 14, 12, 17}; // Zeile 1 (1 2 3) ... Zeile 4 (* 0 #)
constexpr uint8_t KEYPAD_COL_PINS[KEYPAD_COLS] = {2, 19, 13};      // Spalte 1 (1 4 7 *) ... Spalte 3 (3 6 9 #)

// --- Feste Zeiten ---
constexpr unsigned long STARTUP_IGNORE_BILL_TIME = 5000;   // Scheinimpulse beim Start kurz ignorieren
constexpr unsigned long ERROR_DISPLAY_MS         = 4000;   // Dauer einer Fehlermeldung am Display
constexpr unsigned long DISPENSE_BILL_WAIT_MAX_MS = 3000;  // Ausgabe wartet hoechstens so lange auf das Ende einer Schein-Impulsfolge
constexpr unsigned long NVS_SAVE_DELAY           = 3000;   // Guthaben spaetestens 3 s nach der ersten ungesicherten Muenze sichern (Scheine sofort)
constexpr uint32_t      LOOP_WDT_TIMEOUT_S       = 30;     // Arduino-Standard waeren 5 s - zu kurz fuer HTTPS
constexpr unsigned long TLS_HANDSHAKE_TIMEOUT_S  = 10;     // WiFiClientSecure-Standard: 120 s
constexpr int           LOGIN_MAX_FAILS          = 5;
constexpr unsigned long LOGIN_LOCKOUT_MS         = 5UL * 60UL * 1000UL;
constexpr int           SLOGAN_MAX_LENGTH        = 24;

// --- Sicherheit ---
constexpr const char* DEFAULT_PASSWORD = "admin"; // Standard-Passwort fuer die Weboberflaeche
constexpr const char* SETUP_AP_PASSWORD = "Honig1234"; // WLAN-Setup- und Offline-Hotspot

// --- Gueltige Wertebereiche fuer Einstellungen ---
// Gilt beim Laden aus dem NVS (ungueltig -> Standardwert) UND beim Speichern im Webif
// (leer/ungueltig -> bisheriger Wert bleibt). min/max in data/index.html passend halten.
struct SettingRange { long lo; long hi; long def; };
constexpr int DEFAULT_SLOT_PRICE_CENTS = 500; // 5,00 EUR fuer Faecher ohne gespeicherten Preis

constexpr SettingRange RANGE_COIN_DELAY_MS       = {    50,     2000,    150 };
constexpr SettingRange RANGE_BILL_DEBOUNCE_MS    = {     5,      500,     75 };
constexpr SettingRange RANGE_BILL_GROUP_MS       = {   100,    10000,   1500 };
constexpr SettingRange RANGE_DISPENSE_MS         = {   500,    30000,   5000 };
// Anzeigedauer "Fach offen / bitte entnehmen": unabhaengig von der Relaiszeit; mind. so lang wie das Relais
constexpr SettingRange RANGE_DISPENSE_SHOW_MS    = {  1000,    30000,   5000 };
constexpr SettingRange RANGE_KEYPAD_TIMEOUT_MS   = {   500,    15000,   3000 };
constexpr SettingRange RANGE_SLOT_SEL_MS         = {  2000,    60000,  10000 };
constexpr SettingRange RANGE_DISPLAY_TIMEOUT_MS  = {  5000,   300000,  20000 };
constexpr SettingRange RANGE_WEB_TIMEOUT_MS      = { 30000, 86400000, 600000 };
constexpr SettingRange RANGE_SUMUP_TIMEOUT_MS    = { 10000,   300000,  80000 };
constexpr SettingRange RANGE_ACTIVE_SLOTS        = {     1, MAX_SLOTS,    16 };
constexpr SettingRange RANGE_ALMOST_EMPTY        = {     0, MAX_SLOTS,     5 };
constexpr SettingRange RANGE_ACR_HOUR            = {     0,       23,      3 };
constexpr SettingRange RANGE_ACR_MINUTE          = {     0,       59,      0 };
constexpr SettingRange RANGE_IDLE_RESET_MIN      = {     1,      120,     10 };
constexpr SettingRange RANGE_MAX_CREDIT_CENTS    = {   100,   100000,  10000 };
constexpr SettingRange RANGE_MAX_TOPUP_CENTS     = {   100,   100000,   5000 };
constexpr SettingRange RANGE_CREDIT_WARN_CENTS   = {     0,   100000,   5000 };
constexpr SettingRange RANGE_WG_PREFIX           = {     8,       30,     24 }; // Fernzugriff: VPN-Netz /8 bis /30
constexpr SettingRange RANGE_WG_PORT             = {     1,    65535,  51820 };
constexpr SettingRange RANGE_WG_KEEPALIVE_S      = {     0,      300,     25 };
constexpr SettingRange RANGE_SLOT_PRICE_CENTS    = {     0,   100000, DEFAULT_SLOT_PRICE_CENTS };

// --- Zahlungs-Mapping (Index = Pulsanzahl) ---
constexpr int DEFAULT_PULSE_VALUES[7] = {0, 0, 10, 20, 50, 100, 200}; // Muenzen in Cent
constexpr int DEFAULT_BILL_VALUES[17] = {
//Impulse: 0, 1, 2, 3, 4, 5, 6, 7, 8,  9, 10, 11, 12, 13, 14, 15, 16
           0, 0, 0, 0, 5, 0, 0, 0, 10, 0,  0,  0,  0,  0,  0,  0,  20   // Scheine in Euro
};

// --- System-Zustand ---
enum class CurrentSystemState {
  IDLE,             // Grundzustand, wartet auf Benutzerinteraktion
  USER_INTERACTION, // Benutzer interagiert ueber Tastatur oder Zahlung
  ERROR_DISPLAY,    // Fehlermeldung wird angezeigt
  OTA_UPDATE,       // OTA-Update laeuft
  SUMUP_PENDING,    // Wartet auf SumUp-Zahlung
  DISPENSING,       // Relais aktiv, Ausgabe laeuft - Display zeigt VIELEN DANK
  PICKUP_PIN_ENTRY  // Abholfach gewaehlt, wartet auf PIN-Code-Eingabe
};


// Welcher Screen-Modus ist gerade auf dem Display?
enum class DrawnMode { NONE, NORMAL, DISPENSING };

struct DispenseJob {
  bool active;
  int slot;
  unsigned long startTime;
  bool relayActivated;
  bool relayReleased;  // Relais nach DISPENSE_RELAY_ON_TIME schon aus, Anzeige laeuft noch
  PaymentMethod method;
  int priceCents;      // Preis beim Einplanen (Snapshot) - ein spaeter geaenderter Fachpreis gilt nicht
};
