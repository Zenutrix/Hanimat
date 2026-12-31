#pragma once
// =================================================================
//  SPRACHEN
//  Hier steht jeder Text, den Kunde oder Betreiber sieht (Display, Telegram), mit seinem
//  deutschen Original. Die Uebersetzungen stehen NICHT hier, sondern in einer Datei pro Sprache:
//
//      lang/en.json   { "__name": "English", "Deutscher Text": "Translation", ... }
//
//  Dieselbe Datei uebersetzt auch die Weboberflaeche. tools/gen_lang.py erzeugt daraus beim
//  Build src/lang_generated.h. Neue Sprache: lang/en.json kopieren (z.B. lang/nl.json),
//  "__name" und alle Werte uebersetzen, neu bauen - sie erscheint automatisch in der Auswahl.
//  Fehlende Uebersetzungen meldet der Build; dort wird der deutsche Text angezeigt.
//
//  Display-Texte (S_...) duerfen Umlaute, Euro und die Zeichen aus tools/gen_fonts.py enthalten
//  (Display-Schriften src/fonts). Andere Zeichen fehlen am Display.
//  Telegram-Texte (T_...) duerfen Umlaute und Emojis enthalten.
//  Logs bleiben immer deutsch (fuer die Fehlersuche).
// =================================================================
#include <Arduino.h>

typedef uint8_t Lang;     // 0 = Deutsch, weitere aus lang/*.json (alphabetisch)
extern Lang currentLang;

//  X(ID, "Deutsches Original")
#define HANIMAT_STRINGS(X) \
  /* --- Bedienung --- */ \
  X(S_CREDIT,                  "Guthaben") \
  X(S_CREDIT_INLINE_FMT,       "Guthaben %s") \
  X(S_SLOT,                    "Fach") \
  X(S_SLOT_FMT,                "Fach %d") \
  X(S_INSERT_MONEY,            "Geld einwerfen") \
  X(S_OR_CHOOSE_SLOT_FMT,      "oder Fach 1–%d wählen") \
  X(S_CHOOSE_SLOT,             "Fach wählen") \
  X(S_SECOND_DIGIT,            "Zweite Ziffer oder # drücken") \
  X(S_NEXT_DIGIT,              "Nächste Ziffer oder # drücken") \
  X(S_PRICE,                   "Preis") \
  X(S_LOCKED,                  "Gesperrt") \
  X(S_LOCKED_INFO,             "Dieses Fach ist gerade nicht verfügbar.") \
  X(S_EMPTY,                   "Leider leer") \
  X(S_EMPTY_INFO,              "Bitte ein anderes Fach wählen.") \
  X(S_CREDIT_KEPT,             "Dein Guthaben bleibt erhalten.") \
  X(S_OTHER_SLOT,              "Anderes Fach") \
  X(S_PICKUP_SLOT,             "Abholfach") \
  X(S_PICKUP_SLOT_FMT,         "Abholfach %d") \
  X(S_PICKUP_PAID,             "bezahlt") \
  X(S_PICKUP_RESERVED,         "Für dich reserviert.") \
  X(S_PICKUP_HINT,             "Mit # den Abholcode eingeben.") \
  X(S_ENTER_CODE,              "Code eingeben") \
  X(S_CODE_DIGITS_FMT,         "%d-stelliger Code vom Betreiber") \
  X(S_READY,                   "Guthaben reicht – mit # kaufen") \
  X(S_MISSING,                 "Es fehlen noch") \
  X(S_INSERTED_FMT,            "%s von %s eingeworfen") \
  X(S_COINS_ONLY,              "Scheine gesperrt – bitte Münzen einwerfen") \
  X(S_MAX_CREDIT_REACHED,      "Max. Guthaben erreicht") \
  X(S_CHOOSE_AND_BUY,          "Jetzt Fach wählen und kaufen") \
  X(S_THANKS,                  "Vielen Dank!") \
  X(S_TAKE_PRODUCT_FMT,        "Bitte Produkt aus Fach %d entnehmen") \
  X(S_PAID_FMT,                "%s bezahlt") \
  X(S_SB_CARD,                "Karte") \
  X(S_SB_WIFI,                "WLAN") \
  X(S_NOTICE,                  "Hinweis") \
  X(S_PICKUP,                  "Abholung") \
  /* --- Tasten-Hinweise (Fusszeile) --- */ \
  X(S_KEY_BUY_NOW,             "Jetzt kaufen") \
  X(S_KEY_BUY,                 "Kaufen") \
  X(S_KEY_BACK,                "Zurück") \
  X(S_KEY_CONFIRM,             "Bestätigen") \
  X(S_KEY_DELETE,              "Löschen") \
  X(S_KEY_CANCEL,              "Abbrechen") \
  X(S_KEY_OPEN,                "Öffnen") \
  /* --- Meldungen --- */ \
  X(S_ERR_SLOT_FMT,            "Fach %s") \
  X(S_ERR_INVALID,             "Ungültige Fachnummer") \
  X(S_ERR_INVALID_INFO_FMT,    "Bitte Fach 1–%d wählen.") \
  X(S_ERR_MISSING_FMT,         "Es fehlen noch %s") \
  X(S_ERR_INSERT,              "Bitte Geld einwerfen.") \
  X(S_ERR_NO_SLOT,             "Kein Fach gewählt") \
  X(S_ERR_PLEASE_CHOOSE,       "Bitte zuerst ein Fach wählen.") \
  X(S_ERR_CODE_WRONG,          "Code falsch") \
  X(S_ERR_TRY_AGAIN,           "Bitte erneut versuchen.") \
  X(S_ERR_CODE_LOCKED,         "Code gesperrt") \
  X(S_ERR_TOO_MANY,            "Zu viele falsche Versuche.") \
  X(S_ERR_WAIT_MIN_FMT,        "Wieder möglich in %d Minuten.") \
  X(S_ERR_WAIT_1MIN,           "Wieder möglich in 1 Minute.") \
  X(S_ERR_MACHINE,             "Automat") \
  X(S_ERR_RELAY,               "Störung") \
  X(S_ERR_OUT_OF_ORDER,        "Gerade außer Betrieb.") \
  X(S_ERR_LATER,               "Bitte später erneut versuchen.") \
  X(S_CREDIT_SAVED_FMT,        "Guthaben %s bleibt gespeichert") \
  X(S_ERR_OPERATOR,            "Bitte Betreiber informieren") \
  X(S_ERR_MIN_CARD,            "Betrag zu klein") \
  X(S_ERR_MIN_CARD_AMOUNT_FMT, "Kartenzahlung erst ab %s") \
  X(S_CARD_PAYMENT,            "Kartenzahlung") \
  X(S_TO_PAY_FMT,              "Zu zahlen: %s") \
  X(S_FOLLOW_TERMINAL,         "Karte oder Handy ans Terminal halten") \
  X(S_ERR_API,                 "Gerade nicht möglich") \
  X(S_PAY_CASH,                "Bitte mit Münzen oder Scheinen bezahlen.") \
  X(S_PAID,                    "Bezahlt") \
  X(S_AS_CREDIT,               "Betrag wurde als Guthaben gutgeschrieben.") \
  X(S_PAYMENT,                 "Zahlung") \
  X(S_CANCELLED,               "Abgebrochen") \
  X(S_TIMEOUT,                 "Zeit abgelaufen") \
  X(S_RETRY,                   "Bitte erneut versuchen.") \
  X(S_PAYMENT_RECEIVED,        "Zahlung erhalten") \
  X(S_CREDIT_FMT,              "Guthaben: %s") \
  X(S_MONEY_FMT,               "%d,%02d €") \
  /* --- Start, WLAN, Info --- */ \
  X(S_STARTING,                "startet …") \
  X(S_SETUP_TITLE,             "Ersteinrichtung") \
  X(S_WIFI_NOT_CONFIGURED,     "Mit Handy verbinden") \
  X(S_WIFI_SSID_FMT,           "WLAN  %s") \
  X(S_PW_FMT,                  "Passwort  %s") \
  X(S_SETUP_HINT,              "Danach öffnet sich die Einrichtung.") \
  X(S_SETUP_BROWSER_FMT,       "Oder Browser: %s") \
  X(S_IP_FMT,                  "IP  %s") \
  X(S_OFFLINE_MODE,            "Offline-Modus") \
  X(S_OFFLINE_TITLE,           "Eigener Hotspot aktiv") \
  X(S_WEBIF_FMT,               "Webif  %s") \
  X(S_OFFLINE_CASH,            "Verkauf mit Bargeld läuft normal.") \
  X(S_OFFLINE_SWITCH,          "Schalter umlegen für normalen Betrieb") \
  X(S_INFO,                    "Info") \
  X(S_WIFI_CONNECTED,          "WLAN verbunden") \
  X(S_FIRMWARE_FMT,            "Firmware  %s") \
  X(S_WEB_ADDR_FMT,            "http://%s.local") \
  X(S_WIFI_CONNECTING,         "Verbinde mit WLAN …") \
  X(S_WIFI_NET_FMT,            "WLAN „%s“") \
  X(S_WIFI_WAIT,               "Bitte warten (max. 30 s)") \
  X(S_WIFI_FAILED,             "Verbindung fehlgeschlagen") \
  X(S_WIFI_ERR_PASS,           "Passwort falsch?") \
  X(S_WIFI_ERR_NOTFOUND,       "Netz nicht gefunden") \
  X(S_WIFI_HINT_24GHZ,         "Nur 2,4 GHz möglich") \
  X(S_WIFI_ERR_DHCP,           "Keine IP vom Router") \
  X(S_WIFI_ERR_TIMEOUT,        "Router antwortet nicht") \
  X(S_WIFI_ERR_CODE_FMT,       "Fehlercode %d") \
  X(S_WIFI_RETRY,              "Setup-Hotspot startet erneut …") \
  /* --- Reset-Menue --- */ \
  X(S_RESET_WHAT,              "Zurücksetzen") \
  X(S_RESET_OPT_WIFI,          "WLAN zurücksetzen") \
  X(S_RESET_OPT_WIFI_SUB,      "Einstellungen bleiben") \
  X(S_RESET_OPT_FACTORY,       "Werkseinstellungen") \
  X(S_RESET_OPT_FACTORY_SUB,   "Alles wird gelöscht") \
  X(S_RESET_WIFI_Q,            "WLAN zurücksetzen?") \
  X(S_RESET_KEPT,              "Alle Einstellungen bleiben erhalten.") \
  X(S_RESET_FACTORY_Q,         "Werkseinstellungen?") \
  X(S_RESET_LOST,              "Alle Einstellungen gehen verloren!") \
  X(S_RESET_WIFI_RUN,          "WLAN wird zurückgesetzt …") \
  X(S_RESET_HOTSPOT,           "Setup-Hotspot startet") \
  X(S_RESET_AFTER_RESTART,     "nach dem Neustart.") \
  X(S_RESET_FACTORY_RUN,       "Werksreset läuft …") \
  /* --- Updates --- */ \
  X(S_SYSTEM_UPDATE,           "System-Update") \
  X(S_UPD_CONNECTING,          "Verbinde …") \
  X(S_UPD_LOAD_FW,             "Firmware wird geladen") \
  X(S_UPD_LOAD_FS,             "Webif wird geladen") \
  X(S_UPD_ERROR,               "Update-Fehler") \
  X(S_UPD_OK,                  "Update erfolgreich") \
  X(S_UPD_RESTART,             "Neustart …") \
  X(S_UPD_STARTED,             "Update gestartet") \
  X(S_UPD_DONT_SWITCH_OFF,     "Bitte nicht ausschalten") \
  X(S_UPD_FAILED,              "Update fehlgeschlagen") \
  X(S_UPD_START_FAILED,        "Start fehlgeschlagen") \
  X(S_UPD_SEE_LOG,             "Details im Log") \
  X(S_UPD_WRITE_ERROR,         "Schreibfehler") \
  X(S_UPD_DONE,                "Update fertig") \
  X(S_UPD_MACHINE_RESTART,     "Automat startet neu …") \
  X(S_UPD_FINISH_FAILED,       "Abschluss fehlgeschlagen") \
  X(S_UPD_WEBIF,               "Webif-Update") \
  X(S_UPD_WEBIF_FAILED,        "Webif-Fehler") \
  X(S_UPD_NO_PARTITION,        "Partition fehlt") \
  X(S_UPD_ERASE_FAILED,        "Löschen fehlgeschlagen") \
  X(S_UPD_SUCCESS,             "Erfolgreich!") \
  /* --- Service-Menue am Automaten (Taster S1 kurz) --- */ \
  X(S_SVC,                     "Service") \
  X(S_SVC_KICK_FMT,            "Service · %s") \
  X(S_SVC_PIN_TITLE,           "Service-PIN eingeben") \
  X(S_SVC_PIN_HINT,            "4-stellige PIN aus dem Webif") \
  X(S_SVC_PIN_WRONG_FMT,       "PIN falsch – noch %d Versuche") \
  X(S_SVC_PIN_LOCKED,          "PIN gesperrt") \
  X(S_KEY_OK,                  "OK") \
  X(S_SVC_COUNTS_FMT,          "%d bereit · %d leer · %d gesperrt") \
  X(S_SVC_M_REFILL,            "Fach auffüllen") \
  X(S_SVC_M_REFILL_ALL,        "Alle leeren auffüllen") \
  X(S_SVC_M_OPEN,              "Fach öffnen") \
  X(S_SVC_M_OPEN_EMPTY,        "Leere Fächer öffnen") \
  X(S_SVC_M_LOCK,              "Fach sperren / entsperren") \
  X(S_SVC_M_CASH,              "Geldfach öffnen") \
  X(S_SVC_N_SLOTS_FMT,         "%d Fächer") \
  X(S_SVC_ONE_SLOT,            "1 Fach") \
  X(S_KEY_OVERVIEW,            "Übersicht") \
  X(S_KEY_EXIT,                "Beenden") \
  X(S_KEY_MENU,                "Menü") \
  X(S_SVC_ENTER_SLOT,          "Fachnummer eingeben") \
  X(S_SVC_ST_READY_FMT,        "Fach %d · Bereit") \
  X(S_SVC_ST_EMPTY_FMT,        "Fach %d · Leer") \
  X(S_SVC_ST_LOCKED_FMT,       "Fach %d · Gesperrt") \
  X(S_SVC_IS_PICKUP_FMT,       "Fach %d ist ein Abholfach – nur im Webif") \
  X(S_SVC_IS_CASH_FMT,         "Fach %d ist das Geldfach – nur im Webif") \
  X(S_SVC_PICKUP_NO_CODE_FMT,  "Abholfach %d · ohne Code – # vergibt einen neuen") \
  X(S_SVC_CODE_Q,              "Neuen Abhol-Code vergeben?") \
  X(S_SVC_CODE_Q_INFO,         "Das Abholfach hat keinen Code. Ware einlegen, dann Code vergeben und dem Kunden mitteilen.") \
  X(S_SVC_CODE_Q_BACK,         "* Zurück") \
  X(S_SVC_CODE_ENTER,          "Neuen Code eingeben") \
  X(S_SVC_CODE_HINT,           "4 Ziffern · wird dem Kunden mitgeteilt") \
  X(S_SVC_CODE_4_DIGITS,       "Bitte genau 4 Ziffern eingeben") \
  X(S_SVC_CODE_READY_FMT,      "Abholfach %d ist bereit") \
  X(S_SVC_CODE_TELL,           "Code notieren und dem Kunden geben") \
  X(S_SVC_CODE_WEBIF,          "Der Code steht auch im Webif") \
  X(S_KEY_RANDOM,              "Zufällig") \
  X(S_KEY_ENTER_OWN,           "Eingeben") \
  X(S_KEY_SAVE,                "Speichern") \
  X(S_KEY_DONE,                "Fertig") \
  X(S_SVC_INVALID_FMT,         "Ungültig – Fach 1–%d") \
  X(S_SVC_LOCKED_FIRST,        "Gesperrt – erst mit 5 entsperren") \
  X(S_KEY_REFILL,              "Auffüllen") \
  X(S_SVC_REFILLED_FMT,        "Fach %d aufgefüllt") \
  X(S_SVC_EMPTY_TO_READY,      "Leer → Bereit") \
  X(S_SVC_WAS_READY,           "War schon bereit") \
  X(S_SVC_NEXT_SLOT_HINT,      "Nächste Fachnummer eingeben") \
  X(S_SVC_NEXT_SLOT,           "Nächstes Fach") \
  X(S_SVC_REFILL_ALL_Q_FMT,    "%d Fächer auffüllen?") \
  X(S_SVC_REFILL_ONE_Q,        "1 Fach auffüllen?") \
  X(S_SVC_REFILL_ALL_BODY_FMT, "Fach %s sind leer und werden als aufgefüllt markiert.") \
  X(S_SVC_REFILL_ONE_BODY_FMT, "Fach %s ist leer und wird als aufgefüllt markiert.") \
  X(S_KEY_YES_REFILL,          "Ja, auffüllen") \
  X(S_KEY_NO,                  "Nein") \
  X(S_SVC_NONE_EMPTY,          "Keine leeren Fächer") \
  X(S_SVC_NONE_EMPTY_INFO,     "Alle Fächer sind bereit oder gesperrt.") \
  X(S_SVC_REFILLED_N_FMT,      "%d Fächer aufgefüllt") \
  X(S_SVC_OPENING,             "Fach wird geöffnet …") \
  X(S_SVC_STATUS_KEPT,         "Status bleibt unverändert") \
  X(S_SVC_OPENED_FMT,          "Fach %d geöffnet") \
  X(S_SVC_RELAY_ERR,           "Relais-Fehler – nicht geöffnet") \
  X(S_SVC_BUSY,                "Automat beschäftigt – bitte kurz warten") \
  X(S_SVC_OPEN_PROGRESS_FMT,   "%d von %d geöffnet") \
  X(S_SVC_OPEN_EMPTY_HINT,     "Danach einräumen und Tür schließen") \
  X(S_SVC_OPENED_N_FMT,        "%d Fächer geöffnet") \
  X(S_SVC_ABORTED_FMT,         "Abgebrochen: %d von %d geöffnet") \
  X(S_SVC_AFTER_OPEN_HINT,     "Nach dem Einräumen mit 2 als aufgefüllt markieren") \
  X(S_KEY_REFILL_ALL,          "Alle auffüllen") \
  X(S_SVC_STATUS,              "Status") \
  X(S_SVC_ST_READY,            "Bereit") \
  X(S_SVC_ST_EMPTY,            "Leer") \
  X(S_SVC_LOCK_INFO_LOCKED,    "Kunden können es nicht kaufen.") \
  X(S_SVC_LOCK_INFO_OPEN,      "Kunden können es kaufen.") \
  X(S_SVC_PRICE_KEPT,          "Preis bleibt wie im Webif eingestellt.") \
  X(S_KEY_LOCK,                "Sperren") \
  X(S_KEY_UNLOCK,              "Entsperren") \
  X(S_SVC_LOCKED_FMT,          "Fach %d gesperrt") \
  X(S_SVC_UNLOCKED_FMT,        "Fach %d entsperrt") \
  X(S_SVC_CASH_KICK,           "Geldfach") \
  X(S_SVC_CASH_Q,              "Geldfach öffnen?") \
  X(S_SVC_CASH_BALANCE,        "Kassenstand laut Automat:") \
  X(S_SVC_CASH_RESET_WEBIF,    "Kassenstand wird im Webif zurückgesetzt") \
  X(S_SVC_CASH_OPENING,        "Geldfach wird geöffnet …") \
  X(S_SVC_CASH_OPENED,         "Geldfach geöffnet") \
  X(S_SVC_CASH_BAL_FMT,        "Kassenstand %s") \
  X(S_SVC_SLOTS,               "Fächer") \
  X(S_SVC_PAGE_FMT,            "Fach %d–%d · Seite %d/%d") \
  X(S_SVC_READY_OF_FMT,        "%d von %d bereit") \
  X(S_SVC_EMPTY_N_FMT,         "Leer (%d)") \
  X(S_SVC_LOCKED_N_FMT,        "Gesperrt (%d)") \
  X(S_SVC_MORE_FMT,            "… und %d weitere") \
  X(S_SVC_ALL_READY,           "Alle Fächer bereit") \
  X(S_KEY_NEXT_PAGE,           "Nächste Seite") \
  X(S_KEY_ALL_SLOTS,           "Alle Fächer") \
  X(S_SVC_TAG_EMPTY,           "leer") \
  X(S_SVC_TAG_LOCKED,          "zu") \
  X(S_SVC_ENDED,               "Service beendet") \
  X(S_SVC_SALES_RUN,           "Verkauf läuft wieder.") \
  X(S_SVC_SUM_REFILLED_FMT,    "%d aufgefüllt") \
  X(S_SVC_SUM_LOCKED_FMT,      "%d gesperrt") \
  X(S_SVC_SUM_UNLOCKED_FMT,    "%d entsperrt") \
  X(S_SVC_SUM_OPENED_FMT,      "%d geöffnet") \
  X(S_SVC_NO_CHANGES,          "Keine Änderungen") \
  X(S_SVC_DISABLED,            "Service-Menü ist aus") \
  X(S_SVC_DISABLED_INFO,       "Im Webif unter Einstellungen einschalten.") \
  X(S_SVC_HOLD_RESET,          "Taster 2 s halten = WLAN- / Werksreset") \
  /* --- Telegram --- */ \
  X(T_CRASH,               "⚠️ HANIMAT Absturz erkannt!\nGrund: %s\nAbsturzzähler gesamt: %d\nFirmware: %s") \
  X(T_CRASH_LOOP,          "⚠️ HANIMAT Absturzschleife: %d weitere Abstürze kurz hintereinander.\nLetzter Grund: %s\nLäuft jetzt seit 10 min stabil.\nFirmware: %s") \
  X(T_CREDIT_WARN,         "⚠️ HANIMAT: Guthaben hat %s EUR überschritten (aktuell %s EUR).") \
  X(T_SALE,                "🍯 VERKAUF: Fach #%d wurde verkauft und ist jetzt leer.") \
  X(T_PICKUP,              "📦 ABHOLUNG: Fach #%d wurde abgeholt und ist jetzt leer.") \
  X(T_LATE_CARD,           "💳 HANIMAT: Kartenzahlung über %s EUR kam erst nach Abbruch/Timeout an und wurde als Guthaben gutgeschrieben.") \
  X(T_RELAY_OK,            "✅ HANIMAT: Relais-Fehler behoben, alle Relais sind wieder aus.") \
  X(T_RELAY_FAULT,         "🚨 HANIMAT: Ein Relais lässt sich nicht ausschalten (I2C-Fehler)! Verkauf ist gesperrt. Bitte Relais-Platine und Verkabelung prüfen.") \
  X(T_SOLD_OUT,            "🚨 ALARM: Der HANIMAT ist komplett ausverkauft! Bitte auffüllen! 😭") \
  X(T_ALMOST_EMPTY,        "⚠️ INFO: Der HANIMAT ist fast leer!\nVerfügbare Fächer: %d") \
  X(T_HEAP_WARN,           "⚠️ HANIMAT Heap-Warnung: Nur noch %u KB frei. Neustart empfohlen.") \
  X(T_NVS_ERROR,           "🚨 HANIMAT: Einstellungen können nicht gespeichert werden (NVS-Speicher voll)! Änderungen gehen beim Neustart verloren. Bitte Fächer-Anzahl prüfen, notfalls Werksreset.") \
  X(T_NVS_USAGE,           "⚠️ HANIMAT: NVS-Speicher zu %d%% belegt. Bald können Einstellungen nicht mehr gespeichert werden.") \
  X(T_BRUTE_FORCE,         "🚨 HANIMAT Sicherheitswarnung!\nZu viele falsche Passwort-Eingaben (%s).\nZugriff von dieser Adresse vorübergehend gesperrt.\nFirmware: %s") \
  X(T_PIN_LOCKED,          "🚨 HANIMAT Sicherheitswarnung!\nAbholfach #%d: %d falsche Codes eingegeben.\nCode-Eingabe für %d Minuten gesperrt.") \
  X(T_CASH_OPENED,         "💰 HANIMAT: Geldfach wurde über das Web-Interface geöffnet. Kassenstand: %s EUR.") \
  X(T_SVC_END,             "🛠️ HANIMAT: Service am Automaten beendet.\n%d aufgefüllt, %d gesperrt, %d entsperrt, %d geöffnet, Dauer %d min.") \
  X(T_SVC_CASH_OPENED,     "💰 HANIMAT: Geldfach wurde am Automaten (Service-Menü) geöffnet. Kassenstand: %s EUR.") \
  X(T_SVC_PICKUP_CODE,     "🔑 HANIMAT: Abholfach %d hat im Service-Menü einen neuen Code bekommen (im Webif unter Slot Config einsehbar).") \
  X(T_SVC_PIN_LOCKED,      "🚨 HANIMAT Sicherheitswarnung!\nService-PIN %d-mal falsch eingegeben.\nService-Menü für %d Minuten gesperrt.") \
  X(T_TEST,                "👋 Hallo vom HANIMAT! Dies ist eine Testnachricht. Version: %s") \
  X(T_UPDATE_START,        "🔄 HANIMAT Update gestartet:%s") \
  X(T_UPDATE_OK,           "✅ HANIMAT Update OK:%s") \
  X(T_FW_ERROR,            "❌ HANIMAT Firmware-Fehler: %s") \
  X(T_FS_ERROR,            "❌ HANIMAT WebIF-Fehler: %s")

#define HANIMAT_STR_ENUM(id, de) id,
enum StrId { HANIMAT_STRINGS(HANIMAT_STR_ENUM) S_COUNT };

/** @brief Liefert den Text in der aktuellen Sprache. */
const char* tr(StrId id);
/** @brief Wie tr(), mit printf-Platzhaltern (%s, %d ...). Ergebnis max. 320 Zeichen. */
String trf(StrId id, ...);

// --- Verfuegbare Sprachen (aus lang/*.json erzeugt) ---
uint8_t     langCount();
const char* langCode(Lang lang);      // "de", "en" ...
const char* langName(Lang lang);      // "Deutsch", "English" ...
const char* langWebJson(Lang lang);   // Woerterbuch fuer die Weboberflaeche, nullptr = Deutsch
/** @brief Sprachcode -> Lang. Unbekannte Codes ergeben Deutsch. */
Lang langFromCode(const String &code);
