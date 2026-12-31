#include "util.h"
#include "config.h"
#include "log.h"
#include "relay.h"
#include "payment.h"
#include "i18n.h"
#include <esp_task_wdt.h>

static bool loopWdtActive = false;

String centsToEurStr(int cents) {
  char buf[12];
  if (cents < 0) snprintf(buf, sizeof(buf), "-%d.%02d", (-cents) / 100, (-cents) % 100);
  else           snprintf(buf, sizeof(buf), "%d.%02d", cents / 100, cents % 100);
  return String(buf);
}

String moneyStr(int cents) {
  char buf[24];
  int a = cents < 0 ? -cents : cents;
  snprintf(buf, sizeof(buf), tr(S_MONEY_FMT), a / 100, a % 100);
  return cents < 0 ? String("-") + buf : String(buf);
}

/** @brief Zeichen ausserhalb ASCII, die die Display-Schriften enthalten (tools/gen_fonts.py). */
static bool displayFontHas(uint32_t cp) {
  switch (cp) {
    case 0xC4: case 0xD6: case 0xDC: case 0xE4: case 0xF6: case 0xFC: case 0xDF:
    case 0xE8: case 0xE9: case 0xEB: case 0xEF: case 0xB0: case 0xB7:
    case 0x2013: case 0x201C: case 0x201E: case 0x2026: case 0x2192: case 0x20AC:
      return true;
    default:
      return false;
  }
}

String toDisplayAscii(const String &in) {
  // Latin-1 0xC0..0xFF -> naechstes ASCII-Zeichen (fuer Zeichen, die nicht im Font sind)
  static const char LATIN1[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  String out;
  out.reserve(in.length() + 4);
  const uint8_t *s = (const uint8_t *)in.c_str();
  size_t n = in.length();
  for (size_t i = 0; i < n;) {
    uint8_t c = s[i];
    if (c < 0x80) { // ASCII: Steuerzeichen entfernen
      if (c >= 0x20 && c < 0x7F) out += (char)c;
      i++;
      continue;
    }
    // UTF-8 dekodieren (2-4 Bytes); kaputte Folgen ueberspringen
    size_t len = (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
    if (len == 1 || i + len > n) { i++; continue; }
    uint32_t cp = c & (0xFF >> (len + 1));
    bool ok = true;
    for (size_t k = 1; k < len; k++) {
      if ((s[i + k] & 0xC0) != 0x80) { ok = false; break; }
      cp = (cp << 6) | (s[i + k] & 0x3F);
    }
    if (!ok) { i++; continue; }
    if (displayFontHas(cp)) {
      for (size_t k = 0; k < len; k++) out += (char)s[i + k];
    } else if (cp >= 0xC0 && cp <= 0xFF) {
      out += LATIN1[cp - 0xC0];
    } else if (cp == 0xA0) {
      out += ' ';
    } else if (cp == 0x2018 || cp == 0x2019 || cp == 0x201A) {
      out += '\'';
    } else if (cp == 0x201D) {
      out += '"';
    } else if (cp == 0x2014) {
      out += "\xE2\x80\x93"; // Geviertstrich -> Halbgeviertstrich
    }
    // alles andere (Emojis, andere Schriften) faellt weg
    i += len;
  }
  return out;
}

void feedWatchdog() {
  if (loopWdtActive) esp_task_wdt_reset();
}

/**
 * @brief Loop-Watchdog scharf schalten: Blockiert loop() laenger als LOOP_WDT_TIMEOUT_S
 *        (haengende Verbindung, I2C-Bus ...), startet der ESP neu, statt bis zum Stromtrennen
 *        stehen zu bleiben. Der Reset-Grund landet im Absturzzaehler und per Telegram.
 */
void enableLoopWatchdog() {
  esp_task_wdt_init(LOOP_WDT_TIMEOUT_S, true); // TWDT auf 30 s umkonfigurieren, bei Ablauf Neustart
  enableLoopWDT();                              // Arduino-Core setzt ihn nach jedem loop()-Durchlauf zurueck
  loopWdtActive = true;
}

void safeRestart(const char* reason, bool saveCredit) {
  relayAllOff();
  if (saveCredit && !saveCreditToNVS(true)) logMessage("FEHLER: Guthaben vor dem Neustart nicht gesichert.");
  logEventf("System: Neustart - %s", reason);
  delay(300); // Log-Task Zeit zum Schreiben geben
  ESP.restart();
  for (;;) {}
}
