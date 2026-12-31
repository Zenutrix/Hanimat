#pragma once
// =================================================================
//  EINSTELLUNGEN (NVS / Preferences)
// =================================================================
#include <Preferences.h>
#include "config.h"

// Die NVS-Partition ist nur 20 KB gross. Ist sie voll, schlagen put*() still fehl: Werte
// aendern sich nur im RAM und sind nach dem Neustart wieder alt. Daher jeden Schreibvorgang pruefen.
extern int  nvsWriteErrorCount;   // fehlgeschlagene NVS-Schreibvorgaenge seit Boot
extern char nvsLastErrorKey[16];  // Key des letzten Fehlschlags (Log/Webif)

/**
 * @brief Preferences mit Fehlerpruefung: zaehlt fehlgeschlagene put*()-Aufrufe und
 *        meldet sie beim end() gesammelt im Ereignis-Log (ein Eintrag pro Session statt Spam).
 */
class CheckedPreferences : public Preferences {
public:
  size_t putBool(const char* key, bool value)      { return _check(key, Preferences::putBool(key, value) > 0); }
  size_t putInt(const char* key, int32_t value)    { return _check(key, Preferences::putInt(key, value) > 0); }
  size_t putULong(const char* key, uint32_t value) { return _check(key, Preferences::putULong(key, value) > 0); }
  size_t putBytes(const char* key, const void* value, size_t len) {
    return _check(key, Preferences::putBytes(key, value, len) > 0);
  }
  size_t putString(const char* key, const char* value);
  size_t putString(const char* key, const String &value) { return putString(key, value.c_str()); }
  void end();

private:
  int _sessionFails = 0;
  size_t _check(const char* key, bool ok);
};

extern CheckedPreferences preferences;
constexpr const char* NVS_NAMESPACE = "hanimat";

// --- Einstellungs-Tabelle (settings.cpp) ---
enum class SetType : uint8_t {
  MS,       // unsigned long, Millisekunden (Formular/JSON in ms)
  SECONDS,  // unsigned long, intern ms, Formular/JSON in Sekunden
  INT,      // int
  EURO,     // int Cent, Formular/JSON als Euro-Betrag "5.50"
  BOOL,     // bool, Formular: Checkbox
  TEXT      // String, range.hi = maximale Laenge
};
struct SettingDef {
  const char*  formKey;     // Name im Formular (nullptr = nicht direkt im Formular)
  const char*  jsonKey;     // Name in /api/config (nullptr = nicht ausgeben)
  const char*  nvsKey;
  SetType      type;
  void*        value;
  SettingRange range;       // gueltiger Bereich + Standardwert (bei MS/SECONDS in ms)
  const char*  page;        // Webif-Seite / Formular, z.B. "timing-config"
  const char*  textDefault; // Standard fuer TEXT
};
extern const SettingDef SETTINGS[];
extern const size_t     SETTINGS_COUNT;
/** @brief Speichert alle Tabellen-Einstellungen einer Seite. false bei NVS-Schreibfehler. */
bool settingsSavePage(const char* page);

/** @brief Laedt alle Einstellungen, Faecher und Statistiken aus dem NVS und prueft sie (setup()). */
void loadSettings();

/**
 * @brief Version des WebIF-Images im (gemounteten) LittleFS: Inhalt von /fs_version.txt (ab V1.6.2
 *        im Image). Ohne diese Datei und ohne /index.html.gz ist es ein altes, unkomprimiertes WebIF
 *        (<= V1.5.x) oder gar keins -> "" (unbekannt; das Online-Update bietet dann das WebIF an).
 *        Sonst (gz-Image ohne Versionsdatei, V1.6.0/1.6.1) gilt fallback.
 */
String detectFsImageVersion(const String &fallback);

/**
 * @brief Speichert die Daten aller aktiven Faecher (Preis, Verkaeufe, verfuegbar/gesperrt,
 *        Abholfach + Code) als EINEN Block im NVS. Oeffnet die NVS-Session selbst -
 *        nicht innerhalb einer offenen preferences-Session aufrufen.
 * @return false, wenn der Block nicht gespeichert werden konnte (NVS voll).
 */
bool saveSlotData();

/** @brief Setzt Fach-RAM-Werte ab firstSlot auf Standard (Preis 5 EUR, verfuegbar, nicht gesperrt). */
void resetSlotsFrom(int firstSlot);

/** @brief Vergroessert die heap-allokierten Abholfach-Arrays (Inhalt bleibt erhalten). */
void growPickupArrays(int oldCount, int newCount);
