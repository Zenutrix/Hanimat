"""
PlatformIO Pre-Script: erzeugt src/lang_generated.h aus src/i18n.h und lang/*.json.

  src/i18n.h      Liste aller Display-/Telegram-Texte: X(ID, "Deutsches Original")
  lang/<code>.json  Eine Datei pro Sprache: {"__name": "English", "Deutscher Text": "Translation", ...}
                    Uebersetzt Display, Telegram UND die Weboberflaeche (gleicher Schluessel = deutscher Text).

Deutsch ist die Grundsprache (Code "de") und braucht keine Datei. Fehlende Uebersetzungen werden
beim Build gemeldet und zeigen am Geraet den deutschen Text.

Auch direkt ausfuehrbar:  python tools/gen_lang.py   (prueft und erzeugt, ohne PlatformIO)
"""
import ast
import glob
import json
import os
import re
import sys

try:
    Import("env")  # noqa: F821 - von PlatformIO bereitgestellt
    PROJECT_DIR = env["PROJECT_DIR"]  # noqa: F821
except NameError:
    PROJECT_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

I18N_H = os.path.join(PROJECT_DIR, "src", "i18n.h")
LANG_DIR = os.path.join(PROJECT_DIR, "lang")
OUT_H = os.path.join(PROJECT_DIR, "src", "lang_generated.h")

BS = chr(92)
C_LITERAL = '"(?:[^"' + BS + BS + ']|' + BS + BS + '.)*"'
ENTRY_RE = re.compile(r'X\(\s*([ST]_\w+)\s*,\s*(' + C_LITERAL + r')\s*\)')
# printf-Platzhalter: %%, %s, %d, %lu, %-5.2f ... sowie %1-Stil. Reihenfolge muss gleich bleiben.
PLACEHOLDER_RE = re.compile(r'%%|%[-+ 0#]*[0-9]*(?:\.[0-9]+)?(?:ll|l|h)?[a-zA-Z]|%[0-9]+')


def placeholders(text):
    return PLACEHOLDER_RE.findall(text)


def c_string(text):
    """Python-Text -> C-String-Literal (UTF-8 bleibt erhalten)."""
    out = text.replace(BS, BS + BS).replace('"', BS + '"').replace("\n", BS + "n")
    return '"' + out + '"'


def generate():
    entries = [(m.group(1), ast.literal_eval(m.group(2)))
               for m in ENTRY_RE.finditer(open(I18N_H, encoding="utf-8").read())]
    if not entries:
        sys.exit("gen_lang: keine Eintraege in src/i18n.h gefunden")

    languages = [("de", "Deutsch", None)]
    for path in sorted(glob.glob(os.path.join(LANG_DIR, "*.json"))):
        code = os.path.splitext(os.path.basename(path))[0]
        try:
            data = json.load(open(path, encoding="utf-8"))
        except ValueError as e:
            sys.exit("gen_lang: %s ist kein gueltiges JSON: %s" % (path, e))
        languages.append((code, data.get("__name", code), data))

    problems = []  # sammelt alle Fehler, Build bricht danach ab
    lines = [
        "#pragma once",
        "// AUTOMATISCH ERZEUGT von tools/gen_lang.py aus src/i18n.h und lang/*.json - nicht von Hand aendern!",
        "// Uebersetzen: lang/<sprache>.json bearbeiten, dann neu bauen.",
        "",
        "static const uint8_t LANG_GEN_COUNT = %d;" % len(languages),
        "static const char* const LANG_GEN_CODES[] = { %s };" % ", ".join(c_string(c) for c, _, _ in languages),
        "static const char* const LANG_GEN_NAMES[] = { %s };" % ", ".join(c_string(n) for _, n, _ in languages),
        "",
        "static const char* const LANG_GEN_TABLE[%d][S_COUNT] = {" % len(languages),
    ]
    for code, _, data in languages:
        lines.append("  { // %s" % code)
        for ident, german in entries:
            text = german
            if data is not None:
                if german in data and data[german]:
                    text = data[german]
                    if placeholders(german) != placeholders(text):
                        problems.append("[%s] Platzhalter weichen ab bei '%s': Deutsch %s, Uebersetzung %s"
                                        % (code, german.replace("\n", " / "),
                                           placeholders(german), placeholders(text)))
                else:
                    problems.append("[%s] Uebersetzung fehlt fuer '%s'" % (code, german.replace("\n", " / ")))
            lines.append("    %s, // %s" % (c_string(text), ident))
        lines.append("  },")
    if problems:
        sys.exit("gen_lang: Build abgebrochen - %d Problem(e) in den Uebersetzungen:\n  %s\n"
                 "Bitte lang/<sprache>.json bzw. src/i18n.h korrigieren."
                 % (len(problems), "\n  ".join(problems)))
    lines.append("};")
    lines.append("")

    web_names = []
    for code, _, data in languages:
        if data is None:
            web_names.append("nullptr")
            continue
        web = {k: v for k, v in data.items() if not k.startswith("__") and v}
        body = json.dumps(web, ensure_ascii=False, separators=(",", ":"))
        if ")HJSON" in body:
            sys.exit("gen_lang: Text enthaelt ')HJSON' - bitte umformulieren")
        name = "LANG_GEN_WEB_" + re.sub(r"\W", "_", code).upper()
        lines.append('static const char %s[] PROGMEM = R"HJSON(%s)HJSON";' % (name, body))
        web_names.append(name)
    lines.append("static const char* const LANG_GEN_WEB[] = { %s };" % ", ".join(web_names))
    content = "\n".join(lines) + "\n"

    old = open(OUT_H, encoding="utf-8").read() if os.path.exists(OUT_H) else ""
    if content != old:  # nur bei Aenderung schreiben, sonst baut PlatformIO jedes Mal neu
        open(OUT_H, "w", encoding="utf-8").write(content)
    print("gen_lang: %d Texte, Sprachen: %s" % (len(entries), ", ".join(c for c, _, _ in languages)))


generate()
