<p align="center">
  <img src="https://www.hanimat.at/img/Automat.jpg" alt="HANIMAT Automat" width="480"/>
</p>

<h1 align="center">🍯 HANIMAT</h1>
<h3 align="center">Der Open-Source Verkaufsautomat für Imker & Direktvermarkter</h3>

<p align="center">
  <a href="https://www.hanimat.at"><img src="https://img.shields.io/badge/Website-hanimat.at-orange?style=flat-square&logo=firefoxbrowser&logoColor=white" /></a>
  <a href="https://www.hanimat.at/installer/"><img src="https://img.shields.io/badge/⚡_Web--Installer-Jetzt_flashen-success?style=flat-square" /></a>
  <a href="https://t.me/+igwol5kmQGpiYWFk"><img src="https://img.shields.io/badge/Community-Telegram-2CA5E0?style=flat-square&logo=telegram&logoColor=white" /></a>
  <a href="https://status.hanimat.at"><img src="https://img.shields.io/badge/Live_Status-status.hanimat.at-brightgreen?style=flat-square" /></a>
  <img src="https://img.shields.io/badge/Firmware-V1.6.2-informational?style=flat-square" />
  <a href="https://creativecommons.org/licenses/by-nc-sa/4.0/"><img src="https://img.shields.io/badge/Lizenz-CC%20BY--NC--SA%204.0-lightgrey?style=flat-square" /></a>
</p>

---

## Inhaltsverzeichnis

- [Was ist HANIMAT?](#-was-ist-hanimat)
- [Neu in V1.6.2](#-neu-in-v162)
- [Neu in V1.5.3](#-neu-in-v153)
- [Demo & Screenshots](#-demo--screenshots)
- [Features](#-features)
- [Voraussetzungen](#-voraussetzungen)
- [Installation](#-installation)
- [Konfiguration](#️-konfiguration)
- [Abholfächer](#-abholfächer-pin-code)
- [Hardware & Pinbelegung](#-hardware--pinbelegung)
- [Zahlungs-Mapping](#-zahlungs-mapping-münzen--banknoten)
- [SumUp-Einrichtung](#-sumup-einrichtung)
- [Service-Menü & Reset-Menü](#taster-s1-service-menü--reset-menü)
- [OTA-Updates](#️-ota-updates)
- [Fernzugriff (WireGuard)](#-fernzugriff-wireguard)
- [Community-Status](#-community-status--datenschutz)
- [Beitragen](#-beitragen)
- [Support & Community](#-support--community)
- [Lizenz](#-lizenz)

---

## 🐝 Was ist HANIMAT?

HANIMAT ist eine **vollständige Open-Source-Lösung** für einen selbst gebauten Verkaufsautomaten auf Basis des ESP32-Mikrocontrollers. Das Projekt entstand aus dem Wunsch, Imkern, Bauernhöfen und Direktvermarktern eine **einfache, moderne und kostengünstige Möglichkeit** zu geben, Produkte rund um die Uhr selbstständig zu verkaufen – ganz ohne teure Industrieautomaten.

**Kernprinzipien:**
- 🔓 **Offen** – Vollständiger Quellcode, Schaltpläne und Anleitungen sind frei verfügbar
- 🛠️ **DIY-freundlich** – Aufgebaut auf einer eigenen PCB mit MOSFETs sowie einer optionalen Erweiterungsplatine
- 📐 **Massiv skalierbar** – Standard 16 Fächer, mit Erweiterungsplatinen bis zu 128 Fächer möglich
- 🤝 **Community-getrieben** – Weiterentwickelt durch und für seine Nutzer

---

## ✨ Neu in V1.6.2

- 🔧 **Service-Menü am Automaten** – Kurzer Druck auf den Taster S1 öffnet ein Menü am Display: Fächer auffüllen, sperren und öffnen, neue Abhol-Codes vergeben. Ab Werk aus, im Web-Interface einschaltbar, optional mit Service-PIN
- 🖥️ **Neues Display-Design** – Überarbeitete Anzeige mit Hell- und Dunkel-Modus, eigene Schriften mit Umlauten und €-Zeichen, Fachnummern dreistellig ab 100 Fächern
- 🌐 **hanimat.local** – Web-Interface im eigenen WLAN unter `http://hanimat.local` erreichbar, Name im Web-Interface änderbar
- 🔐 **Fernzugriff mit WireGuard** – Optional verbindet sich der Automat mit deinem eigenen WireGuard-Server, so erreichst du das Web-Interface auch von unterwegs
- 🧾 **Neue Log-Seite** – Ereignisse durchsuchen, nur Fehler/Warnungen anzeigen, Anzeige anhalten, Zeilen kopieren
- 🌍 **Englisch und Niederländisch** – Web-Interface und Display mehrsprachig
- 🛡️ **Stabiler und sicherer** – Besser geschütztes Login, geprüfte Update-Dateien, Start auch ohne WLAN, Notseite falls ein Update abbricht, zahlreiche Fixes (u. a. HTTPS-Statusmeldung, SumUp)

> **Update von V1.5.x:** Einfach im Web-Interface über „Update prüfen“. Alle Einstellungen, Fächer, Abhol-Codes, Guthaben, Kasse und Verkaufslog bleiben erhalten – nur das Ereignis-Log wird beim Update geleert.

---

## ✨ Neu in V1.5.3

- 📦 **Abholfächer mit PIN-Code** – Beliebige Fächer als Abholfach definieren: Kunde wählt das Fach, drückt `#`, gibt den 4-stelligen Einmal-Code ein und das Fach öffnet sich – ideal für vorbestellte Ware ([Details](#-abholfächer-pin-code))
- 🧾 **Ereignis-Log** – Wichtige Ereignisse (Zahlungen, Preisänderungen, Fehler, Admin-Aktionen) werden dauerhaft gespeichert und sind mehrere Tage rückverfolgbar (Web-Interface → Logs)
- 💰 **Guthaben-Absicherung** – Einstellbare Obergrenzen für Guthaben und manuelle Aufladung, automatischer Guthaben-Reset (täglich zur Uhrzeit und/oder nach Inaktivität), optionale Telegram-Warnung bei Überschreiten einer Guthaben-Schwelle
- 💳 **Mischzahlung sauber ausgewiesen** – Bar + Karte wird in Verkaufslog und Statistik als eigene Kategorie geführt; der Kassenstand zählt nur den tatsächlichen Bar-Anteil
- 🖥️ **Web-Interface überarbeitet** – Professionelle SVG-Icons statt Emojis, neue Slot-Konfiguration mit aufklappbaren 16er-Gruppen (übersichtlich bis 128 Fächer), Buttons „Alle Fächer öffnen" und „Leere Fächer öffnen"
- 📶 **WLAN-Reset ohne Datenverlust** – Der Reset-Knopf bietet jetzt ein Auswahlmenü: nur WLAN neu einrichten (alle Einstellungen bleiben) oder kompletter Werksreset ([Details](#taster-s1-service-menü--reset-menü))
- 🛡️ **Stabilität & Fixes** – SumUp-Timeout auf 80 s erhöht, Preis-Snapshot bei Kartenzahlung, Kauf hat Vorrang vor Relais-Sequenzen, zahlreiche Detailverbesserungen

---

## 📸 Demo & Screenshots

🖱️ **Live-Demo des Web-Interfaces:** [hanimat.at/demo](https://www.hanimat.at/demo/index.html) – im Browser ausprobieren, ohne Automat (Passwort: `admin`)

### Display am Automaten

<table>
  <tr>
    <td align="center"><b>Startbildschirm</b><br/><img src="screenshots/display-start.png" width="260" alt="Startbildschirm"/></td>
    <td align="center"><b>Heller Modus</b><br/><img src="screenshots/display-start-hell.png" width="260" alt="Startbildschirm heller Modus"/></td>
    <td align="center"><b>Fach gewählt</b><br/><img src="screenshots/display-fachkauf.png" width="260" alt="Fach gewählt"/></td>
  </tr>
  <tr>
    <td align="center"><b>Kartenzahlung</b><br/><img src="screenshots/display-kartenzahlung.png" width="260" alt="Kartenzahlung"/></td>
    <td align="center"><b>Abholfach mit PIN</b><br/><img src="screenshots/display-abholfach-pin.png" width="260" alt="Abholfach PIN-Eingabe"/></td>
    <td align="center"><b>Ausgabe</b><br/><img src="screenshots/display-ausgabe.png" width="260" alt="Produktausgabe"/></td>
  </tr>
</table>

### Service-Menü am Automaten

<table>
  <tr>
    <td align="center"><b>Menü</b><br/><img src="screenshots/display-service-menue.png" width="260" alt="Service-Menü"/></td>
    <td align="center"><b>Fächer-Übersicht</b><br/><img src="screenshots/display-service-uebersicht.png" width="260" alt="Service Übersicht"/></td>
    <td align="center"><b>Neuer Abhol-Code</b><br/><img src="screenshots/display-service-abholcode.png" width="260" alt="Neuer Abhol-Code"/></td>
  </tr>
</table>

### Web-Interface

<table>
  <tr>
    <td align="center"><b>Dashboard</b><br/><img src="screenshots/webif-dashboard.png" width="400" alt="Web-Interface Dashboard"/></td>
    <td align="center"><b>Verkaufsstatistik</b><br/><img src="screenshots/webif-verkaufsstatistik.png" width="400" alt="Verkaufsstatistik"/></td>
  </tr>
  <tr>
    <td align="center" colspan="2"><b>Logs</b><br/><img src="screenshots/webif-logs.png" width="400" alt="Log-Seite"/></td>
  </tr>
</table>

Alle Display-Ansichten gibt es auf **[hanimat.at](https://www.hanimat.at/#features)**.

📽️ Video-Anleitungen und Aufbauvideos: **[YouTube – Thomas Schöpf](https://www.youtube.com/@schoepf-tirol)**

---

## ✨ Features

| Bereich | Details |
| :--- | :--- |
| **Zahlungsarten** | Münzprüfer, Banknotenprüfer, SumUp EC-Terminal (Karte / NFC / Smartphone) |
| **Hybrid-Zahlung** | Bargeld + Kartenzahlung für den Restbetrag kombinierbar, in der Statistik als „Bar + Karte" ausgewiesen |
| **Abholfächer** | Fächer mit 4-stelligem Einmal-PIN statt Preis – für vorbestellte/reservierte Ware |
| **Display** | ILI9341 TFT 320×240, LVGL-Farb-UI mit Hell-/Dunkel-Modus, Umlauten und €-Zeichen |
| **Service-Menü** | Fächer direkt am Automaten auffüllen, sperren, öffnen und Abhol-Codes vergeben – ohne Web-Interface, optional mit Service-PIN |
| **Web-Interface** | Responsives Admin-Panel mit SVG-Icons, vollständig bedienbar vom Smartphone, Hell-/Dunkel-Modus, Deutsch/Englisch/Niederländisch |
| **Netzwerk** | Erreichbar unter `http://hanimat.local` (Name änderbar), feste IP möglich, optional Fernzugriff per WireGuard |
| **Fächer** | Standard 16 Fächer, mit Erweiterungsplatine bis zu 128 Fächer skalierbar |
| **Preise** | Individuelle Preise pro Fach, Bulk-Eingabe, übersichtliche 16er-Gruppen |
| **Guthaben-Schutz** | Einstellbare Obergrenzen (Guthaben/Aufladung), automatischer Reset per Uhrzeit oder Inaktivität |
| **Benachrichtigungen** | Telegram-Bot: Verkäufe, Bestandswarnungen, Guthaben-Schwelle, Absturzberichte, Brute-Force-Alarm |
| **Firmware-Updates** | OTA direkt im Admin-Panel – kein USB-Kabel nach der Erstinstallation nötig |
| **Sicherheit** | Login mit Session-Token, Brute-Force-Schutz (automatische IP-Sperre) |
| **Statistik & Logs** | Verkaufslog, Umsatzübersicht, dauerhaftes Ereignis-Log (mehrere Tage), Absturzzähler |
| **Stabilität** | Non-blocking Loop, Heap-Monitoring, Absturzprotokoll via `esp_reset_reason()` |

---

## 📋 Voraussetzungen

### Software
- Direkt per **[Web-Installer](https://www.hanimat.at/installer/)** flashen – kein Software-Setup nötig
- Oder: [Visual Studio Code](https://code.visualstudio.com/) + [PlatformIO](https://platformio.org/install/ide?install=vscode) für eigene Builds

### Hardware
Alle Infos zur eigenen Platine (PCB, Schaltpläne, Stückliste) findest du hier:
**➡️ [github.com/Zenutrix/Hanimat/tree/main/Hardware](https://github.com/Zenutrix/Hanimat/tree/main/Hardware)**

Sowie auf der Projektseite: **[hanimat.at](https://www.hanimat.at)**

### Accounts (optional)
- **SumUp** – für bargeldlose Zahlung: [sumup.com](https://sumup.com)
- **Telegram** – für Benachrichtigungen: Bot via [@BotFather](https://t.me/BotFather) erstellen

---

## 🚀 Installation

### ⚡ Option 1 – Web-Installer (empfohlen, kein Setup nötig)

Der einfachste Weg: Direkt im Browser flashen – ohne Software-Installation, ohne Kommandozeile.

> **➡️ [hanimat.at/installer](https://www.hanimat.at/installer/)**

1. ESP32 per USB mit dem Computer verbinden
2. Den Web-Installer im **Chrome- oder Edge-Browser** öffnen (Web Serial API erforderlich)
3. Port auswählen und auf **„Installieren"** klicken
4. Der Installer flasht Firmware und Partition-Schema automatisch
5. Nach dem Neustart erscheint der WLAN-Hotspot `HANIMAT-Setup` zur Erstkonfiguration

### 🛠️ Option 2 – PlatformIO (für Entwickler & eigene Builds)

```bash
git clone https://github.com/Zenutrix/Hanimat.git
cd Hanimat
code .
```

1. PlatformIO-Extension in VS Code installieren
2. ESP32 per USB anschließen
3. In PlatformIO: **Upload** klicken – `platformio.ini` ist vorkonfiguriert
4. Einmal **Upload Filesystem Image** ausführen – das spielt das Web-Interface (LittleFS) auf

### Erstkonfiguration nach dem Flashen

1. Mit dem WLAN-Hotspot **`HANIMAT-Setup`** verbinden
2. Im Browser `192.168.4.1` aufrufen → WLAN-Zugangsdaten eingeben
3. ESP32 verbindet sich und zeigt die IP-Adresse am Display an
4. Web-Interface unter `http://hanimat.local` oder der angezeigten IP öffnen und einloggen (Standard-Passwort: `admin`)
5. Passwort sofort ändern, Fachanzahl, Preise und weitere Einstellungen konfigurieren

---

## ⚙️ Konfiguration

Alle Einstellungen sind über das **Web-Interface** erreichbar – kein Editieren von Quellcode nötig.

| Bereich | Beschreibung |
| :--- | :--- |
| **Einstellungen** | Zeitsteuerung (Timeouts, Ausgabezeit), Guthaben-Obergrenzen, automatische Guthaben-Resets |
| **Fächer** | Anzahl, Preise, Abholfach-Modus mit PIN-Code, Verfügbarkeit, Sperren einzelner Fächer |
| **Zahlung** | Münzwerte, Banknotenwerte, Gutschrift-Funktion (max. Aufladung einstellbar) |
| **SumUp** | API-Key, Merchant-ID, Reader pairen / trennen / prüfen, Timeout |
| **Telegram** | Bot-Token, Chat-ID, Benachrichtigungstypen inkl. Guthaben-Schwelle |
| **Service-Menü** | Ein-/ausschalten, optionale Service-PIN, Geldfach im Service-Menü erlauben |
| **Netzwerk** | WLAN, feste IP, Netzwerkname (`hanimat.local`), Fernzugriff per WireGuard |
| **Anzeige** | Heller oder dunkler Display-Modus, Sprache für Display und Web-Interface |
| **Logs** | Ereignis-Log (dauerhaft, mehrere Tage, durchsuch- und filterbar) und Live-Log (technische Details) |
| **OTA** | Firmware automatisch prüfen & installieren oder manuell `.bin` hochladen |

---

## 📦 Abholfächer (PIN-Code)

Beliebige Fächer lassen sich als **Abholfach** definieren – perfekt für vorbestellte oder reservierte Ware: Statt eines Preises hinterlegst du einen **4-stelligen Einmal-Code**, mit dem der Kunde das Fach selbstständig öffnen kann.

**Einrichtung (Web-Interface → Slot Config):**
1. Beim gewünschten Fach den Schalter **„Abholfach"** aktivieren (das Preisfeld wird zum Code-Feld)
2. 4-stelligen Code eintragen und speichern – das Fach ist damit automatisch als befüllt markiert
3. Den Code dem Kunden mitteilen (z.B. per Telefon oder Nachricht)

**Ablauf für den Kunden am Automaten:**
1. Fachnummer am Keypad wählen – Display zeigt **ABHOLFACH**
2. Mit `#` bestätigen – die PIN-Eingabe erscheint
3. 4-stelligen Code eingeben und mit `#` bestätigen → Fach öffnet sich
4. `*` bricht jederzeit ab; bei falschem Code erscheint „CODE FALSCH" und der Vorgang startet von vorne

**Wichtig zu wissen:**
- Jeder Code gilt **einmalig**: Nach der Abholung ist das Fach leer und der Code verbraucht. Zum Wiederbefüllen einfach einen neuen Code eintragen.
- Abholfächer sind kostenlos (kein Guthaben nötig) und tauchen im Verkaufslog als eigene Kategorie **„Abholung"** mit 0,00 € auf.
- Die generischen „Auffüllen"-Buttons überspringen Abholfächer ohne Code – befüllt wird immer über einen neuen Code in der Slot-Konfiguration oder im Service-Menü am Automaten.

---

## 🔌 Hardware & Pinbelegung

Alle Pinbelegungen direkt aus der Firmware (`src/config.h`):

### TFT Display (ILI9341, SPI)

| Funktion | ESP32-Pin |
| :--- | :--- |
| CS (Chip Select) | GPIO 26 |
| DC (Data/Command) | GPIO 4 |
| RST (Reset) | GPIO 16 |
| SCK (Clock) | GPIO 18 |
| MOSI (Data) | GPIO 23 |
| MISO | nicht verwendet |

### Eingaben & Peripherie

| Komponente | ESP32-Pin | Hinweis |
| :--- | :--- | :--- |
| **Münzprüfer** | GPIO 5 | Impuls-Eingang (ISR) |
| **Banknotenprüfer** | GPIO 32 | Impuls-Eingang (ISR, mit Debounce) |
| **Banknoten-Inhibit** | GPIO 33 | Sperrt Banknoteneinzug |
| **Buzzer** | GPIO 25 | Aktiver Buzzer |
| **SumUp-Taste** | GPIO 0 | Kartenzahlung auslösen (BOOT-Taster) |
| **Taster S1** | GPIO 34 | kurz drücken → Service-Menü (wenn eingeschaltet), 2 s halten → Reset-Menü (siehe unten) |
| **Offline-Mode Jumper** | GPIO 27 | LOW = kein WiFi, kein SumUp |

### Keypad (4×3 Matrix)

```
Layout:   1  2  3
          4  5  6
          7  8  9
          *  0  #
```

| | Pin |
| :--- | :--- |
| **Rows** (R1–R4) | GPIO 15, 14, 12, 17 |
| **Cols** (C1–C3) | GPIO 2, 19, 13 |

### I2C (Erweiterungsplatine / PCB)

| Funktion | ESP32-Pin |
| :--- | :--- |
| SDA | GPIO 21 |
| SCL | GPIO 22 |
| I2C-Adresse | 0x20 |

### Taster S1: Service-Menü & Reset-Menü

**Kurz drücken** öffnet das **Service-Menü** am Display (nur wenn unter Web-Interface → Einstellungen → *Service-Menü am Automaten* eingeschaltet, optional mit 4-stelliger Service-PIN). Bedienung mit der Tastatur: Fächer auffüllen, öffnen, sperren/entsperren, Übersicht, neue Abhol-Codes vergeben und – wenn erlaubt – das Geldfach öffnen. Preise und Einstellungen lassen sich dort nicht ändern. Solange das Service-Menü offen ist, ist der Verkauf gesperrt.

**2 Sekunden gedrückt halten** – am Display erscheint das Reset-Menü:

| Taste | Aktion |
| :--- | :--- |
| `1` | **Nur WLAN zurücksetzen** – löscht ausschließlich die WLAN-Zugangsdaten. Alle Einstellungen (Preise, Fächer, Abholfach-Codes, SumUp, Telegram, Statistik) bleiben erhalten. Nach dem Neustart öffnet sich der `HANIMAT-Setup`-Hotspot zur neuen WLAN-Einrichtung – ideal, wenn der Automat zuhause eingerichtet und an einem anderen Ort aufgestellt wird. |
| `2` | **Werksreset** – löscht **alle** Einstellungen und Daten. |
| `*` | Abbrechen |

Nach der Auswahl mit `1` oder `2` zeigt das Display eine Sicherheitsabfrage – erst die Bestätigung mit `#` führt den Reset aus (`*` bricht ab, ohne Eingabe wird automatisch abgebrochen).

---

## 💶 Zahlungs-Mapping (Münzen & Banknoten)

Die Impulsanzahl des Prüfers wird direkt auf einen Betrag gemappt. Werte direkt aus der Firmware:

### Münzen – `pulseValues[]`

| Impulse | Betrag |
| :--- | :--- |
| 2 | 0,10 € |
| 3 | 0,20 € |
| 4 | 0,50 € |
| 5 | 1,00 € |
| 6 | 2,00 € |

### Banknoten – `billValues[]`

| Impulse | Betrag |
| :--- | :--- |
| 4 | 5 € |
| 8 | 10 € |
| 16 | 20 € |

> Die Impulsbelegung hängt vom verwendeten Münz-/Banknotenprüfer ab und wird im Web-Interface unter „Zahlungs-Setup“ eingestellt (Standardwerte: `DEFAULT_PULSE_VALUES` / `DEFAULT_BILL_VALUES` in `src/config.h`).

---

## 💳 SumUp-Einrichtung

HANIMAT unterstützt bargeldloses Bezahlen über ein **SumUp Solo**-Terminal (Karte, NFC, Apple Pay, Google Pay).

**Benötigte Daten** (im [SumUp Dashboard](https://me.sumup.com) abrufbar):
- Personal API Key (`sup_sk_...`)
- Merchant Code (z. B. `MPCB1CS4`)

**Einrichtung:**
1. Web-Interface → **SumUp** → API-Key und Merchant-ID eintragen → „Speichern"
2. SumUp Solo-Terminal in den Pairing-Modus versetzen (Terminal → Einstellungen → Koppeln)
3. Den angezeigten **8-stelligen Code** im Web-Interface unter „Pairing" eingeben → „Koppeln"
4. Button **„Reader prüfen"** klicken – bei Erfolg ist SumUp sofort einsatzbereit

**Zahlungsablauf:** Produkt wählen → SumUp-Taste drücken → Terminal zeigt Betrag → Karte/NFC → Ausgabe automatisch. Mischzahlung (Bargeld + Karte für den Restbetrag) wird vollautomatisch unterstützt.

---

## 🌍 Sprachen & Übersetzen

Display, Weboberfläche und Telegram-Meldungen lassen sich übersetzen. Alle Übersetzungen einer Sprache stehen in **einer Datei**:

```
lang/en.json   { "__name": "English", "Deutscher Text": "Translation", ... }
```

- **Text verbessern:** Wert in `lang/en.json` ändern, neu bauen und flashen.
- **Neue Sprache:** `lang/en.json` kopieren (z. B. `lang/nl.json`), `__name` und alle Werte übersetzen, neu bauen. Die Sprache erscheint automatisch unter *Anzeige → Sprache*.
- Der Build (`tools/gen_lang.py`) meldet fehlende Übersetzungen; dort wird der deutsche Text angezeigt. Im Browser listet die Konsole mit `hanimatMissingTranslations()` noch fehlende Texte der Weboberfläche.
- Display-Texte dürfen Umlaute und das €-Zeichen enthalten, aber keine Emojis. Logs bleiben deutsch.

## 🛰️ OTA-Updates

Nach der Erstinstallation musst du den Automaten **nie wieder aufschrauben**. Updates werden direkt im Admin-Panel verwaltet:

**Automatisch (empfohlen):** Web-Interface → **Update** → HANIMAT prüft auf neue Version und installiert Firmware + Web-Interface mit einem Klick. Nach dem Neustart ist alles aktuell.

**Manuell:** Im selben Bereich können Firmware (`firmware.bin`) und Web-Interface (`littlefs.bin`) auch separat als Datei hochgeladen werden – der ESP32 flasht sich selbst und startet automatisch neu.

**Ablauf beim Online-Update:** Zuerst wird das Web-Interface geladen, dann die Firmware, danach startet der Automat neu. Während eines Verkaufs, einer Kartenzahlung oder bei offenem Service-Menü wird das Update abgelehnt. Bricht ein Update ab (z. B. WLAN weg), zeigt das Web-Interface eine Notseite, über die sich das Update fortsetzen oder eine Datei hochladen lässt.

**Update von V1.5.x auf V1.6.2:** Alle Einstellungen, Fächer, Preise, Abhol-Codes, Guthaben, Kasse, Umsatz, Verkaufslog und WLAN bleiben erhalten. Nur das Ereignis-Log wird geleert.

### Manuell flashen (esptool)

Die Dateien hängen an jedem [Release](https://github.com/Zenutrix/Hanimat/releases):

| Datei | Adresse |
| :--- | :--- |
| `bootloader.bin` | `0x1000` |
| `partitions.bin` | `0x8000` |
| `boot_app0.bin` | `0xE000` |
| `firmware.bin` | `0x10000` |
| `littlefs.bin` | `0x3D0000` |

```bash
esptool.py --chip esp32 write_flash 0x1000 bootloader.bin 0x8000 partitions.bin 0xE000 boot_app0.bin 0x10000 firmware.bin 0x3D0000 littlefs.bin
```

---

## 🔐 Fernzugriff (WireGuard)

Optional verbindet sich der Automat als **WireGuard-Client** mit deinem eigenen WireGuard-Server (z. B. auf Router, NAS oder vServer). Das Web-Interface ist dann von unterwegs über die Tunnel-IP erreichbar – ohne Portfreigabe am Standort.

1. Web-Interface → **Netzwerk** → *Fernzugriff (WireGuard)*
2. **Schlüsselpaar erzeugen** – der private Schlüssel bleibt auf dem Gerät
3. Tunnel-IP, Server-Adresse/Port und den öffentlichen Schlüssel des Servers eintragen, speichern (Neustart)
4. Den angezeigten fertigen `[Peer]`-Eintrag in die Server-Konfiguration übernehmen

Nur das VPN-Netz läuft durch den Tunnel – SumUp, Telegram, Uhrzeit und Updates gehen weiter direkt über das WLAN. Wechselnde Server-IPs (DynDNS) werden automatisch neu aufgelöst.

---

## 📡 Community-Status & Datenschutz

Die Firmware sendet einmal pro Stunde ein anonymes Lebenszeichen an unsere Statusseite. Das zeigt wie viele HANIMATs aktiv sind und motiviert die Weiterentwicklung.

📊 **Live ansehen:** [status.hanimat.at](https://status.hanimat.at)

**Was wird übertragen:** Ausschließlich Firmware-Version und Herkunftsland – sonst nichts.

**Deaktivierung:** Web-Interface → Einstellungen → **Status-Ping** deaktivieren.

---

## 🤝 Beitragen

Beiträge sind herzlich willkommen! So kannst du helfen:

1. **Fork** dieses Repository
2. Feature-Branch erstellen: `git checkout -b feature/MeinFeature`
3. Änderungen committen: `git commit -m 'Add MeinFeature'`
4. Branch pushen: `git push origin feature/MeinFeature`
5. **Pull Request** öffnen

**Bug gefunden oder Frage?** Melde dich direkt in unserer [Telegram-Community](https://t.me/+igwol5kmQGpiYWFk) – dort sind wir aktiv und helfen schnell weiter.

---

## 💬 Support & Community

| Kanal | Link |
| :--- | :--- |
| 🌐 Projektseite | [hanimat.at](https://www.hanimat.at) |
| ⚡ Web-Installer | [hanimat.at/installer](https://www.hanimat.at/installer/) |
| 🔧 Hardware / PCB | [github.com/Zenutrix/Hanimat/Hardware](https://github.com/Zenutrix/Hanimat/tree/main/Hardware) |
| 💬 Telegram-Gruppe | [t.me/+igwol5kmQGpiYWFk](https://t.me/+igwol5kmQGpiYWFk) |
| 📽️ YouTube | [Thomas Schöpf](https://www.youtube.com/@schoepf-tirol) |
| 📊 Live-Status | [status.hanimat.at](https://status.hanimat.at) |

---

## 📜 Lizenz

Dieses Projekt steht unter der **Creative Commons Lizenz CC BY-NC-SA 4.0**.

- ✅ Kostenlos nutzbar und veränderbar
- ✅ Weitergabe unter gleicher Lizenz erlaubt
- ❌ Kommerzieller Weiterverkauf ohne Genehmigung nicht erlaubt
- ℹ️ Namensnennung erforderlich: **Thomas Schöpf – [schoepf-tirol.at](https://www.schoepf-tirol.at)**

**[→ Vollständige Lizenzbedingungen](https://creativecommons.org/licenses/by-nc-sa/4.0/)**

---

<p align="center">
  Made with ❤️ in Tirol &nbsp;·&nbsp; <a href="https://www.schoepf-tirol.at">Thomas Schöpf</a> &nbsp;·&nbsp; <a href="https://www.hanimat.at">hanimat.at</a>
</p>
<p align="center">
  <i>Let's bring local products to the people – mit deinem eigenen HANIMAT! 🐝</i>
</p>
