"""
PlatformIO Pre-Script: packt die Web-Dateien aus data/ gzip-komprimiert nach data_gz/.

Das LittleFS-Image (pio run -t buildfs / uploadfs) wird aus data_gz/ gebaut (siehe
data_dir in platformio.ini). Die Firmware liefert /index.html, /app.js und /style.css
automatisch aus der .gz-Datei aus (Content-Encoding: gzip).

Grund: Das Dateisystem hat nur 128 KB. Unkomprimiert belegen die Web-Dateien ~100 KB,
dann bleibt zu wenig Platz fuer Ereignis-Log und Verkaufslog. Gepackt sind es ~25 KB.

Bearbeitet wird weiterhin nur data/ - data_gz/ wird bei jedem Build neu erzeugt.
"""
import gzip
import os
import re
import shutil

Import("env")  # noqa: F821 - von PlatformIO bereitgestellt

PROJECT_DIR = env["PROJECT_DIR"]  # noqa: F821
SRC_DIR = os.path.join(PROJECT_DIR, "data")
OUT_DIR = os.path.join(PROJECT_DIR, "data_gz")
COMPRESS_EXT = (".html", ".js", ".css", ".json", ".svg")


def build_gz_dir():
    if os.path.isdir(OUT_DIR):
        shutil.rmtree(OUT_DIR)
    os.makedirs(OUT_DIR)
    total_in = total_out = 0
    for name in sorted(os.listdir(SRC_DIR)):
        src = os.path.join(SRC_DIR, name)
        if not os.path.isfile(src):
            continue
        with open(src, "rb") as f:
            data = f.read()
        if name.lower().endswith(COMPRESS_EXT):
            dst = os.path.join(OUT_DIR, name + ".gz")
            # mtime=0: gleicher Inhalt ergibt immer dieselbe Datei
            with open(dst, "wb") as raw, gzip.GzipFile(fileobj=raw, mode="wb", compresslevel=9, mtime=0) as gz:
                gz.write(data)
        else:
            dst = os.path.join(OUT_DIR, name)
            shutil.copyfile(src, dst)
        total_in += len(data)
        total_out += os.path.getsize(dst)
    # WebIF-Version ins Image: nach einem Datei-Upload liest die Firmware sie aus /fs_version.txt
    # (statt FS_VERSION der gerade laufenden Firmware anzunehmen)
    with open(os.path.join(PROJECT_DIR, "src", "config.h"), encoding="utf-8") as f:
        m = re.search(r'FS_VERSION\s*=\s*"([^"]+)"', f.read())
    if m:
        with open(os.path.join(OUT_DIR, "fs_version.txt"), "w", encoding="ascii", newline="\n") as f:
            f.write(m.group(1) + "\n")
    else:
        print("gzip_data: WARNUNG - FS_VERSION nicht in src/config.h gefunden, kein fs_version.txt")
    # Notseite fuer alte Firmware (<= V1.5.x): kennt nur unkomprimiertes /index.html. Bricht deren
    # Online-Update nach dem WebIF und vor der Firmware ab, kann man das Update damit fortsetzen.
    # Neue Firmware liefert immer index.html.gz aus und sieht diese Datei nie.
    legacy = os.path.join(PROJECT_DIR, "tools", "legacy_index.html")
    if os.path.isfile(legacy) and os.path.isfile(os.path.join(OUT_DIR, "index.html.gz")):
        shutil.copyfile(legacy, os.path.join(OUT_DIR, "index.html"))
        total_out += os.path.getsize(legacy)
    print("gzip_data: data/ %d Bytes -> data_gz/ %d Bytes" % (total_in, total_out))


build_gz_dir()
