// =================================================================
//  SPRACHEN (siehe i18n.h) - Tabellen kommen aus lang_generated.h (tools/gen_lang.py)
// =================================================================
#include "i18n.h"
#include <stdarg.h>
#include "lang_generated.h"

Lang currentLang = 0;

const char* tr(StrId id) {
  Lang l = currentLang < LANG_GEN_COUNT ? currentLang : 0;
  return LANG_GEN_TABLE[l][id];
}

String trf(StrId id, ...) {
  char buf[320];
  va_list args;
  va_start(args, id);
  vsnprintf(buf, sizeof(buf), tr(id), args);
  va_end(args);
  return String(buf);
}

uint8_t     langCount()            { return LANG_GEN_COUNT; }
const char* langCode(Lang lang)    { return LANG_GEN_CODES[lang < LANG_GEN_COUNT ? lang : 0]; }
const char* langName(Lang lang)    { return LANG_GEN_NAMES[lang < LANG_GEN_COUNT ? lang : 0]; }
const char* langWebJson(Lang lang) { return LANG_GEN_WEB[lang < LANG_GEN_COUNT ? lang : 0]; }

Lang langFromCode(const String &code) {
  for (uint8_t i = 0; i < LANG_GEN_COUNT; i++) {
    if (code == LANG_GEN_CODES[i]) return i;
  }
  return 0;
}
