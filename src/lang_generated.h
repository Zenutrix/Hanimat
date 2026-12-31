#pragma once
// AUTOMATISCH ERZEUGT von tools/gen_lang.py aus src/i18n.h und lang/*.json - nicht von Hand aendern!
// Uebersetzen: lang/<sprache>.json bearbeiten, dann neu bauen.

static const uint8_t LANG_GEN_COUNT = 3;
static const char* const LANG_GEN_CODES[] = { "de", "en", "nl" };
static const char* const LANG_GEN_NAMES[] = { "Deutsch", "English", "Nederlands" };

static const char* const LANG_GEN_TABLE[3][S_COUNT] = {
  { // de
    "Guthaben", // S_CREDIT
    "Guthaben %s", // S_CREDIT_INLINE_FMT
    "Fach", // S_SLOT
    "Fach %d", // S_SLOT_FMT
    "Geld einwerfen", // S_INSERT_MONEY
    "oder Fach 1–%d wählen", // S_OR_CHOOSE_SLOT_FMT
    "Fach wählen", // S_CHOOSE_SLOT
    "Zweite Ziffer oder # drücken", // S_SECOND_DIGIT
    "Nächste Ziffer oder # drücken", // S_NEXT_DIGIT
    "Preis", // S_PRICE
    "Gesperrt", // S_LOCKED
    "Dieses Fach ist gerade nicht verfügbar.", // S_LOCKED_INFO
    "Leider leer", // S_EMPTY
    "Bitte ein anderes Fach wählen.", // S_EMPTY_INFO
    "Dein Guthaben bleibt erhalten.", // S_CREDIT_KEPT
    "Anderes Fach", // S_OTHER_SLOT
    "Abholfach", // S_PICKUP_SLOT
    "Abholfach %d", // S_PICKUP_SLOT_FMT
    "bezahlt", // S_PICKUP_PAID
    "Für dich reserviert.", // S_PICKUP_RESERVED
    "Mit # den Abholcode eingeben.", // S_PICKUP_HINT
    "Code eingeben", // S_ENTER_CODE
    "%d-stelliger Code vom Betreiber", // S_CODE_DIGITS_FMT
    "Guthaben reicht – mit # kaufen", // S_READY
    "Es fehlen noch", // S_MISSING
    "%s von %s eingeworfen", // S_INSERTED_FMT
    "Scheine gesperrt – bitte Münzen einwerfen", // S_COINS_ONLY
    "Max. Guthaben erreicht", // S_MAX_CREDIT_REACHED
    "Jetzt Fach wählen und kaufen", // S_CHOOSE_AND_BUY
    "Vielen Dank!", // S_THANKS
    "Bitte Produkt aus Fach %d entnehmen", // S_TAKE_PRODUCT_FMT
    "%s bezahlt", // S_PAID_FMT
    "Karte", // S_SB_CARD
    "WLAN", // S_SB_WIFI
    "Hinweis", // S_NOTICE
    "Abholung", // S_PICKUP
    "Jetzt kaufen", // S_KEY_BUY_NOW
    "Kaufen", // S_KEY_BUY
    "Zurück", // S_KEY_BACK
    "Bestätigen", // S_KEY_CONFIRM
    "Löschen", // S_KEY_DELETE
    "Abbrechen", // S_KEY_CANCEL
    "Öffnen", // S_KEY_OPEN
    "Fach %s", // S_ERR_SLOT_FMT
    "Ungültige Fachnummer", // S_ERR_INVALID
    "Bitte Fach 1–%d wählen.", // S_ERR_INVALID_INFO_FMT
    "Es fehlen noch %s", // S_ERR_MISSING_FMT
    "Bitte Geld einwerfen.", // S_ERR_INSERT
    "Kein Fach gewählt", // S_ERR_NO_SLOT
    "Bitte zuerst ein Fach wählen.", // S_ERR_PLEASE_CHOOSE
    "Code falsch", // S_ERR_CODE_WRONG
    "Bitte erneut versuchen.", // S_ERR_TRY_AGAIN
    "Code gesperrt", // S_ERR_CODE_LOCKED
    "Zu viele falsche Versuche.", // S_ERR_TOO_MANY
    "Wieder möglich in %d Minuten.", // S_ERR_WAIT_MIN_FMT
    "Wieder möglich in 1 Minute.", // S_ERR_WAIT_1MIN
    "Automat", // S_ERR_MACHINE
    "Störung", // S_ERR_RELAY
    "Gerade außer Betrieb.", // S_ERR_OUT_OF_ORDER
    "Bitte später erneut versuchen.", // S_ERR_LATER
    "Guthaben %s bleibt gespeichert", // S_CREDIT_SAVED_FMT
    "Bitte Betreiber informieren", // S_ERR_OPERATOR
    "Betrag zu klein", // S_ERR_MIN_CARD
    "Kartenzahlung erst ab %s", // S_ERR_MIN_CARD_AMOUNT_FMT
    "Kartenzahlung", // S_CARD_PAYMENT
    "Zu zahlen: %s", // S_TO_PAY_FMT
    "Karte oder Handy ans Terminal halten", // S_FOLLOW_TERMINAL
    "Gerade nicht möglich", // S_ERR_API
    "Bitte mit Münzen oder Scheinen bezahlen.", // S_PAY_CASH
    "Bezahlt", // S_PAID
    "Betrag wurde als Guthaben gutgeschrieben.", // S_AS_CREDIT
    "Zahlung", // S_PAYMENT
    "Abgebrochen", // S_CANCELLED
    "Zeit abgelaufen", // S_TIMEOUT
    "Bitte erneut versuchen.", // S_RETRY
    "Zahlung erhalten", // S_PAYMENT_RECEIVED
    "Guthaben: %s", // S_CREDIT_FMT
    "%d,%02d €", // S_MONEY_FMT
    "startet …", // S_STARTING
    "Ersteinrichtung", // S_SETUP_TITLE
    "Mit Handy verbinden", // S_WIFI_NOT_CONFIGURED
    "WLAN  %s", // S_WIFI_SSID_FMT
    "Passwort  %s", // S_PW_FMT
    "Danach öffnet sich die Einrichtung.", // S_SETUP_HINT
    "Oder Browser: %s", // S_SETUP_BROWSER_FMT
    "IP  %s", // S_IP_FMT
    "Offline-Modus", // S_OFFLINE_MODE
    "Eigener Hotspot aktiv", // S_OFFLINE_TITLE
    "Webif  %s", // S_WEBIF_FMT
    "Verkauf mit Bargeld läuft normal.", // S_OFFLINE_CASH
    "Schalter umlegen für normalen Betrieb", // S_OFFLINE_SWITCH
    "Info", // S_INFO
    "WLAN verbunden", // S_WIFI_CONNECTED
    "Firmware  %s", // S_FIRMWARE_FMT
    "http://%s.local", // S_WEB_ADDR_FMT
    "Verbinde mit WLAN …", // S_WIFI_CONNECTING
    "WLAN „%s“", // S_WIFI_NET_FMT
    "Bitte warten (max. 30 s)", // S_WIFI_WAIT
    "Verbindung fehlgeschlagen", // S_WIFI_FAILED
    "Passwort falsch?", // S_WIFI_ERR_PASS
    "Netz nicht gefunden", // S_WIFI_ERR_NOTFOUND
    "Nur 2,4 GHz möglich", // S_WIFI_HINT_24GHZ
    "Keine IP vom Router", // S_WIFI_ERR_DHCP
    "Router antwortet nicht", // S_WIFI_ERR_TIMEOUT
    "Fehlercode %d", // S_WIFI_ERR_CODE_FMT
    "Setup-Hotspot startet erneut …", // S_WIFI_RETRY
    "Zurücksetzen", // S_RESET_WHAT
    "WLAN zurücksetzen", // S_RESET_OPT_WIFI
    "Einstellungen bleiben", // S_RESET_OPT_WIFI_SUB
    "Werkseinstellungen", // S_RESET_OPT_FACTORY
    "Alles wird gelöscht", // S_RESET_OPT_FACTORY_SUB
    "WLAN zurücksetzen?", // S_RESET_WIFI_Q
    "Alle Einstellungen bleiben erhalten.", // S_RESET_KEPT
    "Werkseinstellungen?", // S_RESET_FACTORY_Q
    "Alle Einstellungen gehen verloren!", // S_RESET_LOST
    "WLAN wird zurückgesetzt …", // S_RESET_WIFI_RUN
    "Setup-Hotspot startet", // S_RESET_HOTSPOT
    "nach dem Neustart.", // S_RESET_AFTER_RESTART
    "Werksreset läuft …", // S_RESET_FACTORY_RUN
    "System-Update", // S_SYSTEM_UPDATE
    "Verbinde …", // S_UPD_CONNECTING
    "Firmware wird geladen", // S_UPD_LOAD_FW
    "Webif wird geladen", // S_UPD_LOAD_FS
    "Update-Fehler", // S_UPD_ERROR
    "Update erfolgreich", // S_UPD_OK
    "Neustart …", // S_UPD_RESTART
    "Update gestartet", // S_UPD_STARTED
    "Bitte nicht ausschalten", // S_UPD_DONT_SWITCH_OFF
    "Update fehlgeschlagen", // S_UPD_FAILED
    "Start fehlgeschlagen", // S_UPD_START_FAILED
    "Details im Log", // S_UPD_SEE_LOG
    "Schreibfehler", // S_UPD_WRITE_ERROR
    "Update fertig", // S_UPD_DONE
    "Automat startet neu …", // S_UPD_MACHINE_RESTART
    "Abschluss fehlgeschlagen", // S_UPD_FINISH_FAILED
    "Webif-Update", // S_UPD_WEBIF
    "Webif-Fehler", // S_UPD_WEBIF_FAILED
    "Partition fehlt", // S_UPD_NO_PARTITION
    "Löschen fehlgeschlagen", // S_UPD_ERASE_FAILED
    "Erfolgreich!", // S_UPD_SUCCESS
    "Service", // S_SVC
    "Service · %s", // S_SVC_KICK_FMT
    "Service-PIN eingeben", // S_SVC_PIN_TITLE
    "4-stellige PIN aus dem Webif", // S_SVC_PIN_HINT
    "PIN falsch – noch %d Versuche", // S_SVC_PIN_WRONG_FMT
    "PIN gesperrt", // S_SVC_PIN_LOCKED
    "OK", // S_KEY_OK
    "%d bereit · %d leer · %d gesperrt", // S_SVC_COUNTS_FMT
    "Fach auffüllen", // S_SVC_M_REFILL
    "Alle leeren auffüllen", // S_SVC_M_REFILL_ALL
    "Fach öffnen", // S_SVC_M_OPEN
    "Leere Fächer öffnen", // S_SVC_M_OPEN_EMPTY
    "Fach sperren / entsperren", // S_SVC_M_LOCK
    "Geldfach öffnen", // S_SVC_M_CASH
    "%d Fächer", // S_SVC_N_SLOTS_FMT
    "1 Fach", // S_SVC_ONE_SLOT
    "Übersicht", // S_KEY_OVERVIEW
    "Beenden", // S_KEY_EXIT
    "Menü", // S_KEY_MENU
    "Fachnummer eingeben", // S_SVC_ENTER_SLOT
    "Fach %d · Bereit", // S_SVC_ST_READY_FMT
    "Fach %d · Leer", // S_SVC_ST_EMPTY_FMT
    "Fach %d · Gesperrt", // S_SVC_ST_LOCKED_FMT
    "Fach %d ist ein Abholfach – nur im Webif", // S_SVC_IS_PICKUP_FMT
    "Fach %d ist das Geldfach – nur im Webif", // S_SVC_IS_CASH_FMT
    "Abholfach %d · ohne Code – # vergibt einen neuen", // S_SVC_PICKUP_NO_CODE_FMT
    "Neuen Abhol-Code vergeben?", // S_SVC_CODE_Q
    "Das Abholfach hat keinen Code. Ware einlegen, dann Code vergeben und dem Kunden mitteilen.", // S_SVC_CODE_Q_INFO
    "* Zurück", // S_SVC_CODE_Q_BACK
    "Neuen Code eingeben", // S_SVC_CODE_ENTER
    "4 Ziffern · wird dem Kunden mitgeteilt", // S_SVC_CODE_HINT
    "Bitte genau 4 Ziffern eingeben", // S_SVC_CODE_4_DIGITS
    "Abholfach %d ist bereit", // S_SVC_CODE_READY_FMT
    "Code notieren und dem Kunden geben", // S_SVC_CODE_TELL
    "Der Code steht auch im Webif", // S_SVC_CODE_WEBIF
    "Zufällig", // S_KEY_RANDOM
    "Eingeben", // S_KEY_ENTER_OWN
    "Speichern", // S_KEY_SAVE
    "Fertig", // S_KEY_DONE
    "Ungültig – Fach 1–%d", // S_SVC_INVALID_FMT
    "Gesperrt – erst mit 5 entsperren", // S_SVC_LOCKED_FIRST
    "Auffüllen", // S_KEY_REFILL
    "Fach %d aufgefüllt", // S_SVC_REFILLED_FMT
    "Leer → Bereit", // S_SVC_EMPTY_TO_READY
    "War schon bereit", // S_SVC_WAS_READY
    "Nächste Fachnummer eingeben", // S_SVC_NEXT_SLOT_HINT
    "Nächstes Fach", // S_SVC_NEXT_SLOT
    "%d Fächer auffüllen?", // S_SVC_REFILL_ALL_Q_FMT
    "1 Fach auffüllen?", // S_SVC_REFILL_ONE_Q
    "Fach %s sind leer und werden als aufgefüllt markiert.", // S_SVC_REFILL_ALL_BODY_FMT
    "Fach %s ist leer und wird als aufgefüllt markiert.", // S_SVC_REFILL_ONE_BODY_FMT
    "Ja, auffüllen", // S_KEY_YES_REFILL
    "Nein", // S_KEY_NO
    "Keine leeren Fächer", // S_SVC_NONE_EMPTY
    "Alle Fächer sind bereit oder gesperrt.", // S_SVC_NONE_EMPTY_INFO
    "%d Fächer aufgefüllt", // S_SVC_REFILLED_N_FMT
    "Fach wird geöffnet …", // S_SVC_OPENING
    "Status bleibt unverändert", // S_SVC_STATUS_KEPT
    "Fach %d geöffnet", // S_SVC_OPENED_FMT
    "Relais-Fehler – nicht geöffnet", // S_SVC_RELAY_ERR
    "Automat beschäftigt – bitte kurz warten", // S_SVC_BUSY
    "%d von %d geöffnet", // S_SVC_OPEN_PROGRESS_FMT
    "Danach einräumen und Tür schließen", // S_SVC_OPEN_EMPTY_HINT
    "%d Fächer geöffnet", // S_SVC_OPENED_N_FMT
    "Abgebrochen: %d von %d geöffnet", // S_SVC_ABORTED_FMT
    "Nach dem Einräumen mit 2 als aufgefüllt markieren", // S_SVC_AFTER_OPEN_HINT
    "Alle auffüllen", // S_KEY_REFILL_ALL
    "Status", // S_SVC_STATUS
    "Bereit", // S_SVC_ST_READY
    "Leer", // S_SVC_ST_EMPTY
    "Kunden können es nicht kaufen.", // S_SVC_LOCK_INFO_LOCKED
    "Kunden können es kaufen.", // S_SVC_LOCK_INFO_OPEN
    "Preis bleibt wie im Webif eingestellt.", // S_SVC_PRICE_KEPT
    "Sperren", // S_KEY_LOCK
    "Entsperren", // S_KEY_UNLOCK
    "Fach %d gesperrt", // S_SVC_LOCKED_FMT
    "Fach %d entsperrt", // S_SVC_UNLOCKED_FMT
    "Geldfach", // S_SVC_CASH_KICK
    "Geldfach öffnen?", // S_SVC_CASH_Q
    "Kassenstand laut Automat:", // S_SVC_CASH_BALANCE
    "Kassenstand wird im Webif zurückgesetzt", // S_SVC_CASH_RESET_WEBIF
    "Geldfach wird geöffnet …", // S_SVC_CASH_OPENING
    "Geldfach geöffnet", // S_SVC_CASH_OPENED
    "Kassenstand %s", // S_SVC_CASH_BAL_FMT
    "Fächer", // S_SVC_SLOTS
    "Fach %d–%d · Seite %d/%d", // S_SVC_PAGE_FMT
    "%d von %d bereit", // S_SVC_READY_OF_FMT
    "Leer (%d)", // S_SVC_EMPTY_N_FMT
    "Gesperrt (%d)", // S_SVC_LOCKED_N_FMT
    "… und %d weitere", // S_SVC_MORE_FMT
    "Alle Fächer bereit", // S_SVC_ALL_READY
    "Nächste Seite", // S_KEY_NEXT_PAGE
    "Alle Fächer", // S_KEY_ALL_SLOTS
    "leer", // S_SVC_TAG_EMPTY
    "zu", // S_SVC_TAG_LOCKED
    "Service beendet", // S_SVC_ENDED
    "Verkauf läuft wieder.", // S_SVC_SALES_RUN
    "%d aufgefüllt", // S_SVC_SUM_REFILLED_FMT
    "%d gesperrt", // S_SVC_SUM_LOCKED_FMT
    "%d entsperrt", // S_SVC_SUM_UNLOCKED_FMT
    "%d geöffnet", // S_SVC_SUM_OPENED_FMT
    "Keine Änderungen", // S_SVC_NO_CHANGES
    "Service-Menü ist aus", // S_SVC_DISABLED
    "Im Webif unter Einstellungen einschalten.", // S_SVC_DISABLED_INFO
    "Taster 2 s halten = WLAN- / Werksreset", // S_SVC_HOLD_RESET
    "⚠️ HANIMAT Absturz erkannt!\nGrund: %s\nAbsturzzähler gesamt: %d\nFirmware: %s", // T_CRASH
    "⚠️ HANIMAT Absturzschleife: %d weitere Abstürze kurz hintereinander.\nLetzter Grund: %s\nLäuft jetzt seit 10 min stabil.\nFirmware: %s", // T_CRASH_LOOP
    "⚠️ HANIMAT: Guthaben hat %s EUR überschritten (aktuell %s EUR).", // T_CREDIT_WARN
    "🍯 VERKAUF: Fach #%d wurde verkauft und ist jetzt leer.", // T_SALE
    "📦 ABHOLUNG: Fach #%d wurde abgeholt und ist jetzt leer.", // T_PICKUP
    "💳 HANIMAT: Kartenzahlung über %s EUR kam erst nach Abbruch/Timeout an und wurde als Guthaben gutgeschrieben.", // T_LATE_CARD
    "✅ HANIMAT: Relais-Fehler behoben, alle Relais sind wieder aus.", // T_RELAY_OK
    "🚨 HANIMAT: Ein Relais lässt sich nicht ausschalten (I2C-Fehler)! Verkauf ist gesperrt. Bitte Relais-Platine und Verkabelung prüfen.", // T_RELAY_FAULT
    "🚨 ALARM: Der HANIMAT ist komplett ausverkauft! Bitte auffüllen! 😭", // T_SOLD_OUT
    "⚠️ INFO: Der HANIMAT ist fast leer!\nVerfügbare Fächer: %d", // T_ALMOST_EMPTY
    "⚠️ HANIMAT Heap-Warnung: Nur noch %u KB frei. Neustart empfohlen.", // T_HEAP_WARN
    "🚨 HANIMAT: Einstellungen können nicht gespeichert werden (NVS-Speicher voll)! Änderungen gehen beim Neustart verloren. Bitte Fächer-Anzahl prüfen, notfalls Werksreset.", // T_NVS_ERROR
    "⚠️ HANIMAT: NVS-Speicher zu %d%% belegt. Bald können Einstellungen nicht mehr gespeichert werden.", // T_NVS_USAGE
    "🚨 HANIMAT Sicherheitswarnung!\nZu viele falsche Passwort-Eingaben (%s).\nZugriff von dieser Adresse vorübergehend gesperrt.\nFirmware: %s", // T_BRUTE_FORCE
    "🚨 HANIMAT Sicherheitswarnung!\nAbholfach #%d: %d falsche Codes eingegeben.\nCode-Eingabe für %d Minuten gesperrt.", // T_PIN_LOCKED
    "💰 HANIMAT: Geldfach wurde über das Web-Interface geöffnet. Kassenstand: %s EUR.", // T_CASH_OPENED
    "🛠️ HANIMAT: Service am Automaten beendet.\n%d aufgefüllt, %d gesperrt, %d entsperrt, %d geöffnet, Dauer %d min.", // T_SVC_END
    "💰 HANIMAT: Geldfach wurde am Automaten (Service-Menü) geöffnet. Kassenstand: %s EUR.", // T_SVC_CASH_OPENED
    "🔑 HANIMAT: Abholfach %d hat im Service-Menü einen neuen Code bekommen (im Webif unter Slot Config einsehbar).", // T_SVC_PICKUP_CODE
    "🚨 HANIMAT Sicherheitswarnung!\nService-PIN %d-mal falsch eingegeben.\nService-Menü für %d Minuten gesperrt.", // T_SVC_PIN_LOCKED
    "👋 Hallo vom HANIMAT! Dies ist eine Testnachricht. Version: %s", // T_TEST
    "🔄 HANIMAT Update gestartet:%s", // T_UPDATE_START
    "✅ HANIMAT Update OK:%s", // T_UPDATE_OK
    "❌ HANIMAT Firmware-Fehler: %s", // T_FW_ERROR
    "❌ HANIMAT WebIF-Fehler: %s", // T_FS_ERROR
  },
  { // en
    "Credit", // S_CREDIT
    "Credit %s", // S_CREDIT_INLINE_FMT
    "Slot", // S_SLOT
    "Slot %d", // S_SLOT_FMT
    "Insert money", // S_INSERT_MONEY
    "or choose slot 1–%d", // S_OR_CHOOSE_SLOT_FMT
    "Choose slot", // S_CHOOSE_SLOT
    "Second digit or press #", // S_SECOND_DIGIT
    "Next digit or press #", // S_NEXT_DIGIT
    "Price", // S_PRICE
    "Locked", // S_LOCKED
    "This slot is currently not available.", // S_LOCKED_INFO
    "Sorry, empty", // S_EMPTY
    "Please choose another slot.", // S_EMPTY_INFO
    "Your credit is kept.", // S_CREDIT_KEPT
    "Other slot", // S_OTHER_SLOT
    "Pickup slot", // S_PICKUP_SLOT
    "Pickup slot %d", // S_PICKUP_SLOT_FMT
    "paid", // S_PICKUP_PAID
    "Reserved for you.", // S_PICKUP_RESERVED
    "Press # to enter your pickup code.", // S_PICKUP_HINT
    "Enter code", // S_ENTER_CODE
    "%d-digit code from the operator", // S_CODE_DIGITS_FMT
    "Enough credit – press # to buy", // S_READY
    "Still missing", // S_MISSING
    "%s of %s inserted", // S_INSERTED_FMT
    "Notes blocked – please insert coins", // S_COINS_ONLY
    "Max. credit reached", // S_MAX_CREDIT_REACHED
    "Now choose a slot and buy", // S_CHOOSE_AND_BUY
    "Thank you!", // S_THANKS
    "Please take your product from slot %d", // S_TAKE_PRODUCT_FMT
    "%s paid", // S_PAID_FMT
    "Card", // S_SB_CARD
    "WiFi", // S_SB_WIFI
    "Notice", // S_NOTICE
    "Pickup", // S_PICKUP
    "Buy now", // S_KEY_BUY_NOW
    "Buy", // S_KEY_BUY
    "Back", // S_KEY_BACK
    "Confirm", // S_KEY_CONFIRM
    "Delete", // S_KEY_DELETE
    "Cancel", // S_KEY_CANCEL
    "Open", // S_KEY_OPEN
    "Slot %s", // S_ERR_SLOT_FMT
    "Invalid slot number", // S_ERR_INVALID
    "Please choose slot 1–%d.", // S_ERR_INVALID_INFO_FMT
    "Still missing %s", // S_ERR_MISSING_FMT
    "Please insert money.", // S_ERR_INSERT
    "No slot chosen", // S_ERR_NO_SLOT
    "Please choose a slot first.", // S_ERR_PLEASE_CHOOSE
    "Wrong code", // S_ERR_CODE_WRONG
    "Please try again.", // S_ERR_TRY_AGAIN
    "Code locked", // S_ERR_CODE_LOCKED
    "Too many wrong attempts.", // S_ERR_TOO_MANY
    "Possible again in %d minutes.", // S_ERR_WAIT_MIN_FMT
    "Possible again in 1 minute.", // S_ERR_WAIT_1MIN
    "Machine", // S_ERR_MACHINE
    "Malfunction", // S_ERR_RELAY
    "Currently out of order.", // S_ERR_OUT_OF_ORDER
    "Please try again later.", // S_ERR_LATER
    "Credit %s remains saved", // S_CREDIT_SAVED_FMT
    "Please inform operator", // S_ERR_OPERATOR
    "Amount too small", // S_ERR_MIN_CARD
    "Card payment from %s", // S_ERR_MIN_CARD_AMOUNT_FMT
    "Card payment", // S_CARD_PAYMENT
    "To pay: %s", // S_TO_PAY_FMT
    "Hold card or phone to the terminal", // S_FOLLOW_TERMINAL
    "Not possible right now", // S_ERR_API
    "Please pay with coins or notes.", // S_PAY_CASH
    "Paid", // S_PAID
    "Amount was added as credit.", // S_AS_CREDIT
    "Payment", // S_PAYMENT
    "Cancelled", // S_CANCELLED
    "Time expired", // S_TIMEOUT
    "Please try again.", // S_RETRY
    "Payment received", // S_PAYMENT_RECEIVED
    "Credit: %s", // S_CREDIT_FMT
    "€%d.%02d", // S_MONEY_FMT
    "starting …", // S_STARTING
    "First setup", // S_SETUP_TITLE
    "Connect with your phone", // S_WIFI_NOT_CONFIGURED
    "WiFi  %s", // S_WIFI_SSID_FMT
    "Password  %s", // S_PW_FMT
    "The setup page then opens.", // S_SETUP_HINT
    "Or browser: %s", // S_SETUP_BROWSER_FMT
    "IP  %s", // S_IP_FMT
    "Offline mode", // S_OFFLINE_MODE
    "Own hotspot active", // S_OFFLINE_TITLE
    "Web UI  %s", // S_WEBIF_FMT
    "Cash sales work as usual.", // S_OFFLINE_CASH
    "Flip the switch for normal operation", // S_OFFLINE_SWITCH
    "Info", // S_INFO
    "Wi-Fi connected", // S_WIFI_CONNECTED
    "Firmware  %s", // S_FIRMWARE_FMT
    "http://%s.local", // S_WEB_ADDR_FMT
    "Connecting to WiFi …", // S_WIFI_CONNECTING
    "WiFi \"%s\"", // S_WIFI_NET_FMT
    "Please wait (max. 30 s)", // S_WIFI_WAIT
    "Connection failed", // S_WIFI_FAILED
    "Wrong password?", // S_WIFI_ERR_PASS
    "Network not found", // S_WIFI_ERR_NOTFOUND
    "Only 2.4 GHz supported", // S_WIFI_HINT_24GHZ
    "No IP from router", // S_WIFI_ERR_DHCP
    "Router not responding", // S_WIFI_ERR_TIMEOUT
    "Error code %d", // S_WIFI_ERR_CODE_FMT
    "Setup hotspot restarting …", // S_WIFI_RETRY
    "Reset", // S_RESET_WHAT
    "Reset WiFi", // S_RESET_OPT_WIFI
    "Settings are kept", // S_RESET_OPT_WIFI_SUB
    "Factory reset", // S_RESET_OPT_FACTORY
    "Everything is erased", // S_RESET_OPT_FACTORY_SUB
    "Reset WiFi?", // S_RESET_WIFI_Q
    "All settings are kept.", // S_RESET_KEPT
    "Factory reset?", // S_RESET_FACTORY_Q
    "All settings will be lost!", // S_RESET_LOST
    "Resetting WiFi …", // S_RESET_WIFI_RUN
    "Setup hotspot starts", // S_RESET_HOTSPOT
    "after the restart.", // S_RESET_AFTER_RESTART
    "Factory reset running …", // S_RESET_FACTORY_RUN
    "System update", // S_SYSTEM_UPDATE
    "Connecting …", // S_UPD_CONNECTING
    "Loading firmware", // S_UPD_LOAD_FW
    "Loading web UI", // S_UPD_LOAD_FS
    "Update error", // S_UPD_ERROR
    "Update successful", // S_UPD_OK
    "Restarting …", // S_UPD_RESTART
    "Update started", // S_UPD_STARTED
    "Please do not switch off", // S_UPD_DONT_SWITCH_OFF
    "Update failed", // S_UPD_FAILED
    "Start failed", // S_UPD_START_FAILED
    "Details in the log", // S_UPD_SEE_LOG
    "Write error", // S_UPD_WRITE_ERROR
    "Update finished", // S_UPD_DONE
    "Machine is restarting …", // S_UPD_MACHINE_RESTART
    "Finishing failed", // S_UPD_FINISH_FAILED
    "Web UI update", // S_UPD_WEBIF
    "Web UI error", // S_UPD_WEBIF_FAILED
    "Partition missing", // S_UPD_NO_PARTITION
    "Erase failed", // S_UPD_ERASE_FAILED
    "Successful!", // S_UPD_SUCCESS
    "Service", // S_SVC
    "Service · %s", // S_SVC_KICK_FMT
    "Enter service PIN", // S_SVC_PIN_TITLE
    "4-digit PIN from the web interface", // S_SVC_PIN_HINT
    "Wrong PIN – %d attempts left", // S_SVC_PIN_WRONG_FMT
    "PIN locked", // S_SVC_PIN_LOCKED
    "OK", // S_KEY_OK
    "%d ready · %d empty · %d locked", // S_SVC_COUNTS_FMT
    "Refill slot", // S_SVC_M_REFILL
    "Refill all empty", // S_SVC_M_REFILL_ALL
    "Open slot", // S_SVC_M_OPEN
    "Open empty slots", // S_SVC_M_OPEN_EMPTY
    "Lock / unlock slot", // S_SVC_M_LOCK
    "Open cash compartment", // S_SVC_M_CASH
    "%d slots", // S_SVC_N_SLOTS_FMT
    "1 slot", // S_SVC_ONE_SLOT
    "Overview", // S_KEY_OVERVIEW
    "Exit", // S_KEY_EXIT
    "Menu", // S_KEY_MENU
    "Enter slot number", // S_SVC_ENTER_SLOT
    "Slot %d · Ready", // S_SVC_ST_READY_FMT
    "Slot %d · Empty", // S_SVC_ST_EMPTY_FMT
    "Slot %d · Locked", // S_SVC_ST_LOCKED_FMT
    "Slot %d is a pickup slot – web interface only", // S_SVC_IS_PICKUP_FMT
    "Slot %d is the cash compartment – web interface only", // S_SVC_IS_CASH_FMT
    "Pickup slot %d · no code – # assigns a new one", // S_SVC_PICKUP_NO_CODE_FMT
    "Assign a new pickup code?", // S_SVC_CODE_Q
    "This pickup slot has no code. Put the goods in, then assign a code and tell the customer.", // S_SVC_CODE_Q_INFO
    "* Back", // S_SVC_CODE_Q_BACK
    "Enter new code", // S_SVC_CODE_ENTER
    "4 digits · to be given to the customer", // S_SVC_CODE_HINT
    "Please enter exactly 4 digits", // S_SVC_CODE_4_DIGITS
    "Pickup slot %d is ready", // S_SVC_CODE_READY_FMT
    "Note the code and give it to the customer", // S_SVC_CODE_TELL
    "The code is also shown in the web interface", // S_SVC_CODE_WEBIF
    "Random", // S_KEY_RANDOM
    "Enter", // S_KEY_ENTER_OWN
    "Save", // S_KEY_SAVE
    "Done", // S_KEY_DONE
    "Invalid – slot 1–%d", // S_SVC_INVALID_FMT
    "Locked – unlock with 5 first", // S_SVC_LOCKED_FIRST
    "Refill", // S_KEY_REFILL
    "Slot %d refilled", // S_SVC_REFILLED_FMT
    "Empty → Ready", // S_SVC_EMPTY_TO_READY
    "Was already ready", // S_SVC_WAS_READY
    "Enter next slot number", // S_SVC_NEXT_SLOT_HINT
    "Next slot", // S_SVC_NEXT_SLOT
    "Refill %d slots?", // S_SVC_REFILL_ALL_Q_FMT
    "Refill 1 slot?", // S_SVC_REFILL_ONE_Q
    "Slots %s are empty and will be marked as refilled.", // S_SVC_REFILL_ALL_BODY_FMT
    "Slot %s is empty and will be marked as refilled.", // S_SVC_REFILL_ONE_BODY_FMT
    "Yes, refill", // S_KEY_YES_REFILL
    "No", // S_KEY_NO
    "No empty slots", // S_SVC_NONE_EMPTY
    "All slots are ready or locked.", // S_SVC_NONE_EMPTY_INFO
    "%d slots refilled", // S_SVC_REFILLED_N_FMT
    "Opening slot …", // S_SVC_OPENING
    "Status stays unchanged", // S_SVC_STATUS_KEPT
    "Slot %d opened", // S_SVC_OPENED_FMT
    "Relay fault – not opened", // S_SVC_RELAY_ERR
    "Machine busy – please wait", // S_SVC_BUSY
    "%d of %d opened", // S_SVC_OPEN_PROGRESS_FMT
    "Then restock and close the door", // S_SVC_OPEN_EMPTY_HINT
    "%d slots opened", // S_SVC_OPENED_N_FMT
    "Cancelled: %d of %d opened", // S_SVC_ABORTED_FMT
    "After restocking, press 2 to mark as refilled", // S_SVC_AFTER_OPEN_HINT
    "Refill all", // S_KEY_REFILL_ALL
    "Status", // S_SVC_STATUS
    "Ready", // S_SVC_ST_READY
    "Empty", // S_SVC_ST_EMPTY
    "Customers cannot buy it.", // S_SVC_LOCK_INFO_LOCKED
    "Customers can buy it.", // S_SVC_LOCK_INFO_OPEN
    "Price stays as set in the web interface.", // S_SVC_PRICE_KEPT
    "Lock", // S_KEY_LOCK
    "Unlock", // S_KEY_UNLOCK
    "Slot %d locked", // S_SVC_LOCKED_FMT
    "Slot %d unlocked", // S_SVC_UNLOCKED_FMT
    "Cash compartment", // S_SVC_CASH_KICK
    "Open cash compartment?", // S_SVC_CASH_Q
    "Cash box according to machine:", // S_SVC_CASH_BALANCE
    "Cash box is reset in the web interface", // S_SVC_CASH_RESET_WEBIF
    "Opening cash compartment …", // S_SVC_CASH_OPENING
    "Cash compartment opened", // S_SVC_CASH_OPENED
    "Cash box %s", // S_SVC_CASH_BAL_FMT
    "Slots", // S_SVC_SLOTS
    "Slot %d–%d · page %d/%d", // S_SVC_PAGE_FMT
    "%d of %d ready", // S_SVC_READY_OF_FMT
    "Empty (%d)", // S_SVC_EMPTY_N_FMT
    "Locked (%d)", // S_SVC_LOCKED_N_FMT
    "… and %d more", // S_SVC_MORE_FMT
    "All slots ready", // S_SVC_ALL_READY
    "Next page", // S_KEY_NEXT_PAGE
    "All slots", // S_KEY_ALL_SLOTS
    "empty", // S_SVC_TAG_EMPTY
    "lock", // S_SVC_TAG_LOCKED
    "Service finished", // S_SVC_ENDED
    "Sales are running again.", // S_SVC_SALES_RUN
    "%d refilled", // S_SVC_SUM_REFILLED_FMT
    "%d locked", // S_SVC_SUM_LOCKED_FMT
    "%d unlocked", // S_SVC_SUM_UNLOCKED_FMT
    "%d opened", // S_SVC_SUM_OPENED_FMT
    "No changes", // S_SVC_NO_CHANGES
    "Service menu is off", // S_SVC_DISABLED
    "Enable it in the web interface under Settings.", // S_SVC_DISABLED_INFO
    "Hold button 2 s = Wi-Fi / factory reset", // S_SVC_HOLD_RESET
    "⚠️ HANIMAT crash detected!\nReason: %s\nTotal crash count: %d\nFirmware: %s", // T_CRASH
    "⚠️ HANIMAT crash loop: %d more crashes in quick succession.\nLast reason: %s\nRunning stable for 10 min now.\nFirmware: %s", // T_CRASH_LOOP
    "⚠️ HANIMAT: Credit exceeded %s EUR (currently %s EUR).", // T_CREDIT_WARN
    "🍯 SALE: Slot #%d was sold and is now empty.", // T_SALE
    "📦 PICKUP: Slot #%d was picked up and is now empty.", // T_PICKUP
    "💳 HANIMAT: A card payment of %s EUR arrived only after cancel/timeout and was added as credit.", // T_LATE_CARD
    "✅ HANIMAT: Relay fault resolved, all relays are off again.", // T_RELAY_OK
    "🚨 HANIMAT: A relay cannot be switched off (I2C error)! Sales are blocked. Please check the relay board and wiring.", // T_RELAY_FAULT
    "🚨 ALARM: The HANIMAT is completely sold out! Please refill! 😭", // T_SOLD_OUT
    "⚠️ INFO: The HANIMAT is almost empty!\nAvailable slots: %d", // T_ALMOST_EMPTY
    "⚠️ HANIMAT memory warning: only %u KB free. Restart recommended.", // T_HEAP_WARN
    "🚨 HANIMAT: Settings cannot be saved (settings memory full)! Changes will be lost on restart. Please check the number of slots, factory reset if necessary.", // T_NVS_ERROR
    "⚠️ HANIMAT: Settings memory %d%% full. Soon settings can no longer be saved.", // T_NVS_USAGE
    "🚨 HANIMAT security warning!\nToo many wrong password attempts (%s).\nAccess from this address temporarily locked.\nFirmware: %s", // T_BRUTE_FORCE
    "🚨 HANIMAT security warning!\nPickup slot #%d: %d wrong codes entered.\nCode entry locked for %d minutes.", // T_PIN_LOCKED
    "💰 HANIMAT: Cash compartment was opened via the web interface. Cash box: %s EUR.", // T_CASH_OPENED
    "🛠️ HANIMAT: Service at the machine finished.\n%d refilled, %d locked, %d unlocked, %d opened, duration %d min.", // T_SVC_END
    "💰 HANIMAT: Cash compartment was opened at the machine (service menu). Cash box: %s EUR.", // T_SVC_CASH_OPENED
    "🔑 HANIMAT: Pickup slot %d got a new code in the service menu (see Slot Config in the web interface).", // T_SVC_PICKUP_CODE
    "🚨 HANIMAT security warning!\nService PIN entered wrong %d times.\nService menu locked for %d minutes.", // T_SVC_PIN_LOCKED
    "👋 Hello from HANIMAT! This is a test message. Version: %s", // T_TEST
    "🔄 HANIMAT update started:%s", // T_UPDATE_START
    "✅ HANIMAT update OK:%s", // T_UPDATE_OK
    "❌ HANIMAT firmware error: %s", // T_FW_ERROR
    "❌ HANIMAT web UI error: %s", // T_FS_ERROR
  },
  { // nl
    "Tegoed", // S_CREDIT
    "Tegoed %s", // S_CREDIT_INLINE_FMT
    "Vak", // S_SLOT
    "Vak %d", // S_SLOT_FMT
    "Geld inwerpen", // S_INSERT_MONEY
    "of kies vak 1–%d", // S_OR_CHOOSE_SLOT_FMT
    "Vak kiezen", // S_CHOOSE_SLOT
    "Tweede cijfer of druk op #", // S_SECOND_DIGIT
    "Volgend cijfer of druk op #", // S_NEXT_DIGIT
    "Prijs", // S_PRICE
    "Op slot", // S_LOCKED
    "Dit vak is momenteel niet beschikbaar.", // S_LOCKED_INFO
    "Helaas leeg", // S_EMPTY
    "Kies een ander vak.", // S_EMPTY_INFO
    "Je tegoed blijft bewaard.", // S_CREDIT_KEPT
    "Ander vak", // S_OTHER_SLOT
    "Afhaalvak", // S_PICKUP_SLOT
    "Afhaalvak %d", // S_PICKUP_SLOT_FMT
    "betaald", // S_PICKUP_PAID
    "Voor jou gereserveerd.", // S_PICKUP_RESERVED
    "Druk op # en voer je afhaalcode in.", // S_PICKUP_HINT
    "Code invoeren", // S_ENTER_CODE
    "Code van %d cijfers van de beheerder", // S_CODE_DIGITS_FMT
    "Genoeg tegoed – druk op # om te kopen", // S_READY
    "Nog te betalen", // S_MISSING
    "%s van %s ingeworpen", // S_INSERTED_FMT
    "Biljetten geblokkeerd – werp munten in", // S_COINS_ONLY
    "Max. tegoed bereikt", // S_MAX_CREDIT_REACHED
    "Kies nu een vak en koop", // S_CHOOSE_AND_BUY
    "Hartelijk dank!", // S_THANKS
    "Neem je product uit vak %d", // S_TAKE_PRODUCT_FMT
    "%s betaald", // S_PAID_FMT
    "Kaart", // S_SB_CARD
    "Wifi", // S_SB_WIFI
    "Melding", // S_NOTICE
    "Afhalen", // S_PICKUP
    "Nu kopen", // S_KEY_BUY_NOW
    "Kopen", // S_KEY_BUY
    "Terug", // S_KEY_BACK
    "Bevestigen", // S_KEY_CONFIRM
    "Wissen", // S_KEY_DELETE
    "Annuleren", // S_KEY_CANCEL
    "Openen", // S_KEY_OPEN
    "Vak %s", // S_ERR_SLOT_FMT
    "Ongeldig vaknummer", // S_ERR_INVALID
    "Kies vak 1–%d.", // S_ERR_INVALID_INFO_FMT
    "Nog %s te betalen", // S_ERR_MISSING_FMT
    "Werp geld in.", // S_ERR_INSERT
    "Geen vak gekozen", // S_ERR_NO_SLOT
    "Kies eerst een vak.", // S_ERR_PLEASE_CHOOSE
    "Verkeerde code", // S_ERR_CODE_WRONG
    "Probeer het opnieuw.", // S_ERR_TRY_AGAIN
    "Code geblokkeerd", // S_ERR_CODE_LOCKED
    "Te veel foute pogingen.", // S_ERR_TOO_MANY
    "Weer mogelijk over %d minuten.", // S_ERR_WAIT_MIN_FMT
    "Weer mogelijk over 1 minuut.", // S_ERR_WAIT_1MIN
    "Automaat", // S_ERR_MACHINE
    "Storing", // S_ERR_RELAY
    "Momenteel buiten gebruik.", // S_ERR_OUT_OF_ORDER
    "Probeer het later opnieuw.", // S_ERR_LATER
    "Tegoed %s blijft bewaard", // S_CREDIT_SAVED_FMT
    "Meld dit aan beheerder", // S_ERR_OPERATOR
    "Bedrag te klein", // S_ERR_MIN_CARD
    "Kaartbetaling vanaf %s", // S_ERR_MIN_CARD_AMOUNT_FMT
    "Kaartbetaling", // S_CARD_PAYMENT
    "Te betalen: %s", // S_TO_PAY_FMT
    "Houd kaart of telefoon bij de terminal", // S_FOLLOW_TERMINAL
    "Nu niet mogelijk", // S_ERR_API
    "Betaal met munten of biljetten.", // S_PAY_CASH
    "Betaald", // S_PAID
    "Bedrag is als tegoed bijgeschreven.", // S_AS_CREDIT
    "Betaling", // S_PAYMENT
    "Geannuleerd", // S_CANCELLED
    "Tijd verlopen", // S_TIMEOUT
    "Probeer het opnieuw.", // S_RETRY
    "Betaling ontvangen", // S_PAYMENT_RECEIVED
    "Tegoed: %s", // S_CREDIT_FMT
    "%d,%02d €", // S_MONEY_FMT
    "start op …", // S_STARTING
    "Eerste installatie", // S_SETUP_TITLE
    "Verbind met je telefoon", // S_WIFI_NOT_CONFIGURED
    "Wifi  %s", // S_WIFI_SSID_FMT
    "Wachtwoord  %s", // S_PW_FMT
    "Daarna opent de installatie.", // S_SETUP_HINT
    "Of browser: %s", // S_SETUP_BROWSER_FMT
    "IP  %s", // S_IP_FMT
    "Offlinemodus", // S_OFFLINE_MODE
    "Eigen hotspot actief", // S_OFFLINE_TITLE
    "Webif  %s", // S_WEBIF_FMT
    "Verkoop met contant geld werkt normaal.", // S_OFFLINE_CASH
    "Zet de schakelaar om voor normaal gebruik", // S_OFFLINE_SWITCH
    "Info", // S_INFO
    "Wifi verbonden", // S_WIFI_CONNECTED
    "Firmware  %s", // S_FIRMWARE_FMT
    "http://%s.local", // S_WEB_ADDR_FMT
    "Verbinden met wifi …", // S_WIFI_CONNECTING
    "Wifi \"%s\"", // S_WIFI_NET_FMT
    "Even geduld (max. 30 s)", // S_WIFI_WAIT
    "Verbinding mislukt", // S_WIFI_FAILED
    "Wachtwoord onjuist?", // S_WIFI_ERR_PASS
    "Netwerk niet gevonden", // S_WIFI_ERR_NOTFOUND
    "Alleen 2,4 GHz mogelijk", // S_WIFI_HINT_24GHZ
    "Geen IP van router", // S_WIFI_ERR_DHCP
    "Router reageert niet", // S_WIFI_ERR_TIMEOUT
    "Foutcode %d", // S_WIFI_ERR_CODE_FMT
    "Setup-hotspot start opnieuw …", // S_WIFI_RETRY
    "Resetten", // S_RESET_WHAT
    "Wifi resetten", // S_RESET_OPT_WIFI
    "Instellingen blijven", // S_RESET_OPT_WIFI_SUB
    "Fabrieksinstellingen", // S_RESET_OPT_FACTORY
    "Alles wordt gewist", // S_RESET_OPT_FACTORY_SUB
    "Wifi resetten?", // S_RESET_WIFI_Q
    "Alle instellingen blijven bewaard.", // S_RESET_KEPT
    "Fabrieksinstellingen?", // S_RESET_FACTORY_Q
    "Alle instellingen gaan verloren!", // S_RESET_LOST
    "Wifi wordt gereset …", // S_RESET_WIFI_RUN
    "Setup-hotspot start", // S_RESET_HOTSPOT
    "na de herstart.", // S_RESET_AFTER_RESTART
    "Fabrieksreset bezig …", // S_RESET_FACTORY_RUN
    "Systeemupdate", // S_SYSTEM_UPDATE
    "Verbinden …", // S_UPD_CONNECTING
    "Firmware laden", // S_UPD_LOAD_FW
    "Webif laden", // S_UPD_LOAD_FS
    "Updatefout", // S_UPD_ERROR
    "Update geslaagd", // S_UPD_OK
    "Herstarten …", // S_UPD_RESTART
    "Update gestart", // S_UPD_STARTED
    "Niet uitschakelen", // S_UPD_DONT_SWITCH_OFF
    "Update mislukt", // S_UPD_FAILED
    "Start mislukt", // S_UPD_START_FAILED
    "Details in het log", // S_UPD_SEE_LOG
    "Schrijffout", // S_UPD_WRITE_ERROR
    "Update klaar", // S_UPD_DONE
    "Automaat herstart …", // S_UPD_MACHINE_RESTART
    "Afronden mislukt", // S_UPD_FINISH_FAILED
    "Webif-update", // S_UPD_WEBIF
    "Webif-fout", // S_UPD_WEBIF_FAILED
    "Partitie ontbreekt", // S_UPD_NO_PARTITION
    "Wissen mislukt", // S_UPD_ERASE_FAILED
    "Gelukt!", // S_UPD_SUCCESS
    "Service", // S_SVC
    "Service · %s", // S_SVC_KICK_FMT
    "Service-pincode invoeren", // S_SVC_PIN_TITLE
    "4-cijferige pincode uit de webinterface", // S_SVC_PIN_HINT
    "Pincode onjuist – nog %d pogingen", // S_SVC_PIN_WRONG_FMT
    "Pincode geblokkeerd", // S_SVC_PIN_LOCKED
    "OK", // S_KEY_OK
    "%d klaar · %d leeg · %d geblokkeerd", // S_SVC_COUNTS_FMT
    "Vak bijvullen", // S_SVC_M_REFILL
    "Alle lege bijvullen", // S_SVC_M_REFILL_ALL
    "Vak openen", // S_SVC_M_OPEN
    "Lege vakken openen", // S_SVC_M_OPEN_EMPTY
    "Vak blokkeren / vrijgeven", // S_SVC_M_LOCK
    "Geldvak openen", // S_SVC_M_CASH
    "%d vakken", // S_SVC_N_SLOTS_FMT
    "1 vak", // S_SVC_ONE_SLOT
    "Overzicht", // S_KEY_OVERVIEW
    "Afsluiten", // S_KEY_EXIT
    "Menu", // S_KEY_MENU
    "Vaknummer invoeren", // S_SVC_ENTER_SLOT
    "Vak %d · Klaar", // S_SVC_ST_READY_FMT
    "Vak %d · Leeg", // S_SVC_ST_EMPTY_FMT
    "Vak %d · Geblokkeerd", // S_SVC_ST_LOCKED_FMT
    "Vak %d is een afhaalvak – alleen via webinterface", // S_SVC_IS_PICKUP_FMT
    "Vak %d is het geldvak – alleen via webinterface", // S_SVC_IS_CASH_FMT
    "Afhaalvak %d · geen code – # geeft een nieuwe", // S_SVC_PICKUP_NO_CODE_FMT
    "Nieuwe afhaalcode toewijzen?", // S_SVC_CODE_Q
    "Dit afhaalvak heeft geen code. Leg de waren erin, wijs dan een code toe en geef die aan de klant.", // S_SVC_CODE_Q_INFO
    "* Terug", // S_SVC_CODE_Q_BACK
    "Nieuwe code invoeren", // S_SVC_CODE_ENTER
    "4 cijfers · wordt aan de klant doorgegeven", // S_SVC_CODE_HINT
    "Voer precies 4 cijfers in", // S_SVC_CODE_4_DIGITS
    "Afhaalvak %d is klaar", // S_SVC_CODE_READY_FMT
    "Noteer de code en geef hem aan de klant", // S_SVC_CODE_TELL
    "De code staat ook in de webinterface", // S_SVC_CODE_WEBIF
    "Willekeurig", // S_KEY_RANDOM
    "Invoeren", // S_KEY_ENTER_OWN
    "Opslaan", // S_KEY_SAVE
    "Klaar", // S_KEY_DONE
    "Ongeldig – vak 1–%d", // S_SVC_INVALID_FMT
    "Geblokkeerd – eerst met 5 vrijgeven", // S_SVC_LOCKED_FIRST
    "Bijvullen", // S_KEY_REFILL
    "Vak %d bijgevuld", // S_SVC_REFILLED_FMT
    "Leeg → Klaar", // S_SVC_EMPTY_TO_READY
    "Was al klaar", // S_SVC_WAS_READY
    "Volgende vaknummer invoeren", // S_SVC_NEXT_SLOT_HINT
    "Volgend vak", // S_SVC_NEXT_SLOT
    "%d vakken bijvullen?", // S_SVC_REFILL_ALL_Q_FMT
    "1 vak bijvullen?", // S_SVC_REFILL_ONE_Q
    "Vakken %s zijn leeg en worden als bijgevuld gemarkeerd.", // S_SVC_REFILL_ALL_BODY_FMT
    "Vak %s is leeg en wordt als bijgevuld gemarkeerd.", // S_SVC_REFILL_ONE_BODY_FMT
    "Ja, bijvullen", // S_KEY_YES_REFILL
    "Nee", // S_KEY_NO
    "Geen lege vakken", // S_SVC_NONE_EMPTY
    "Alle vakken zijn klaar of geblokkeerd.", // S_SVC_NONE_EMPTY_INFO
    "%d vakken bijgevuld", // S_SVC_REFILLED_N_FMT
    "Vak wordt geopend …", // S_SVC_OPENING
    "Status blijft ongewijzigd", // S_SVC_STATUS_KEPT
    "Vak %d geopend", // S_SVC_OPENED_FMT
    "Relaisfout – niet geopend", // S_SVC_RELAY_ERR
    "Automaat bezig – even wachten", // S_SVC_BUSY
    "%d van %d geopend", // S_SVC_OPEN_PROGRESS_FMT
    "Daarna bijvullen en deur sluiten", // S_SVC_OPEN_EMPTY_HINT
    "%d vakken geopend", // S_SVC_OPENED_N_FMT
    "Afgebroken: %d van %d geopend", // S_SVC_ABORTED_FMT
    "Na het bijvullen met 2 als bijgevuld markeren", // S_SVC_AFTER_OPEN_HINT
    "Alle bijvullen", // S_KEY_REFILL_ALL
    "Status", // S_SVC_STATUS
    "Klaar", // S_SVC_ST_READY
    "Leeg", // S_SVC_ST_EMPTY
    "Klanten kunnen het niet kopen.", // S_SVC_LOCK_INFO_LOCKED
    "Klanten kunnen het kopen.", // S_SVC_LOCK_INFO_OPEN
    "Prijs blijft zoals in de webinterface ingesteld.", // S_SVC_PRICE_KEPT
    "Blokkeren", // S_KEY_LOCK
    "Vrijgeven", // S_KEY_UNLOCK
    "Vak %d geblokkeerd", // S_SVC_LOCKED_FMT
    "Vak %d vrijgegeven", // S_SVC_UNLOCKED_FMT
    "Geldvak", // S_SVC_CASH_KICK
    "Geldvak openen?", // S_SVC_CASH_Q
    "Kassa volgens automaat:", // S_SVC_CASH_BALANCE
    "Kassa wordt via de webinterface gereset", // S_SVC_CASH_RESET_WEBIF
    "Geldvak wordt geopend …", // S_SVC_CASH_OPENING
    "Geldvak geopend", // S_SVC_CASH_OPENED
    "Kassa %s", // S_SVC_CASH_BAL_FMT
    "Vakken", // S_SVC_SLOTS
    "Vak %d–%d · pagina %d/%d", // S_SVC_PAGE_FMT
    "%d van %d klaar", // S_SVC_READY_OF_FMT
    "Leeg (%d)", // S_SVC_EMPTY_N_FMT
    "Geblokkeerd (%d)", // S_SVC_LOCKED_N_FMT
    "… en nog %d", // S_SVC_MORE_FMT
    "Alle vakken klaar", // S_SVC_ALL_READY
    "Volgende pagina", // S_KEY_NEXT_PAGE
    "Alle vakken", // S_KEY_ALL_SLOTS
    "leeg", // S_SVC_TAG_EMPTY
    "dicht", // S_SVC_TAG_LOCKED
    "Service beëindigd", // S_SVC_ENDED
    "Verkoop loopt weer.", // S_SVC_SALES_RUN
    "%d bijgevuld", // S_SVC_SUM_REFILLED_FMT
    "%d geblokkeerd", // S_SVC_SUM_LOCKED_FMT
    "%d vrijgegeven", // S_SVC_SUM_UNLOCKED_FMT
    "%d geopend", // S_SVC_SUM_OPENED_FMT
    "Geen wijzigingen", // S_SVC_NO_CHANGES
    "Servicemenu is uit", // S_SVC_DISABLED
    "Inschakelen in de webinterface onder Instellingen.", // S_SVC_DISABLED_INFO
    "Knop 2 s vasthouden = wifi- / fabrieksreset", // S_SVC_HOLD_RESET
    "⚠️ HANIMAT crash gedetecteerd!\nOorzaak: %s\nCrashteller totaal: %d\nFirmware: %s", // T_CRASH
    "⚠️ HANIMAT crashlus: nog %d crashes kort na elkaar.\nLaatste oorzaak: %s\nDraait nu 10 min stabiel.\nFirmware: %s", // T_CRASH_LOOP
    "⚠️ HANIMAT: tegoed heeft %s EUR overschreden (nu %s EUR).", // T_CREDIT_WARN
    "🍯 VERKOOP: vak #%d is verkocht en nu leeg.", // T_SALE
    "📦 AFHALEN: vak #%d is afgehaald en nu leeg.", // T_PICKUP
    "💳 HANIMAT: kaartbetaling van %s EUR kwam pas na annulering/time-out binnen en is als tegoed bijgeschreven.", // T_LATE_CARD
    "✅ HANIMAT: relaisfout opgelost, alle relais zijn weer uit.", // T_RELAY_OK
    "🚨 HANIMAT: een relais kan niet worden uitgeschakeld (I2C-fout)! Verkoop is geblokkeerd. Controleer de relaisprint en bedrading.", // T_RELAY_FAULT
    "🚨 ALARM: de HANIMAT is helemaal uitverkocht! Graag bijvullen! 😭", // T_SOLD_OUT
    "⚠️ INFO: de HANIMAT is bijna leeg!\nBeschikbare vakken: %d", // T_ALMOST_EMPTY
    "⚠️ HANIMAT geheugenwaarschuwing: nog maar %u KB vrij. Herstart aanbevolen.", // T_HEAP_WARN
    "🚨 HANIMAT: instellingen kunnen niet worden opgeslagen (instellingengeheugen vol)! Wijzigingen gaan bij herstart verloren. Controleer het aantal vakken, eventueel fabrieksreset.", // T_NVS_ERROR
    "⚠️ HANIMAT: instellingengeheugen voor %d%% vol. Binnenkort kunnen instellingen niet meer worden opgeslagen.", // T_NVS_USAGE
    "🚨 HANIMAT beveiligingswaarschuwing!\nTe veel verkeerde wachtwoordpogingen (%s).\nToegang vanaf dit adres tijdelijk geblokkeerd.\nFirmware: %s", // T_BRUTE_FORCE
    "🚨 HANIMAT beveiligingswaarschuwing!\nAfhaalvak #%d: %d verkeerde codes ingevoerd.\nCode-invoer %d minuten geblokkeerd.", // T_PIN_LOCKED
    "💰 HANIMAT: geldvak is via de webinterface geopend. Kassa: %s EUR.", // T_CASH_OPENED
    "🛠️ HANIMAT: Service aan de automaat beëindigd.\n%d bijgevuld, %d geblokkeerd, %d vrijgegeven, %d geopend, duur %d min.", // T_SVC_END
    "💰 HANIMAT: Geldvak is aan de automaat (servicemenu) geopend. Kassa: %s EUR.", // T_SVC_CASH_OPENED
    "🔑 HANIMAT: Afhaalvak %d heeft in het servicemenu een nieuwe code gekregen (zie Slot Config in de webinterface).", // T_SVC_PICKUP_CODE
    "🚨 HANIMAT beveiligingswaarschuwing!\nService-pincode %d keer fout ingevoerd.\nServicemenu %d minuten geblokkeerd.", // T_SVC_PIN_LOCKED
    "👋 Hallo van de HANIMAT! Dit is een testbericht. Versie: %s", // T_TEST
    "🔄 HANIMAT update gestart:%s", // T_UPDATE_START
    "✅ HANIMAT update OK:%s", // T_UPDATE_OK
    "❌ HANIMAT firmwarefout: %s", // T_FW_ERROR
    "❌ HANIMAT WebIF-fout: %s", // T_FS_ERROR
  },
};

static const char LANG_GEN_WEB_EN[] PROGMEM = R"HJSON({"Fach":"Slot","Geld einwerfen":"Insert money","Gesperrt":"Locked","Leer":"Empty","Max. Guthaben erreicht":"Max. credit reached","Abholung":"Pickup","Bitte Betreiber informieren":"Please inform operator","Relais-Fehler – Verkauf gesperrt, Relais-Test nicht möglich.":"Relay fault – sales blocked, relay test not possible.","ZAHLUNG":"PAYMENT","Bitte erneut versuchen.":"Please try again.","Anzeige":"Display","Zahlungs-Setup":"Payment setup","Netzwerk":"Network","Sicherheit":"Security","Verkaufsstatistik":"Sales statistics","Einstellungen":"Settings","Abmelden":"Log out","Hell":"Light","Dunkel":"Dark","Aktuelles Guthaben":"Current credit","Verfügbare Fächer":"Available slots","System Laufzeit":"Uptime","Freier Heap (Min:":"Free heap (min:","KB, größter Block:":"KB, largest block:","Zähler zurücksetzen":"Reset counter","Kassenstand (eingeworfenes Bargeld)":"Cash box (inserted cash)","Einstellungs-Speicher (NVS) belegt":"Settings storage (NVS) used","Guthaben hinzufügen (Limit siehe Einstellungen, zählt nicht zum Kassenstand)":"Add credit (limit: see settings, not counted in the cash box)","Betrag":"Amount","Kasse geleert":"Cash box emptied","Alle Auffüllen":"Refill all","Alle Fächer öffnen":"Open all slots","Leere Fächer öffnen":"Open empty slots","Fach Status & Steuerung":"Slot status & control","Lade Daten...":"Loading...","Lade Fächer...":"Loading slots...","Bereit":"Ready","Abholfach":"Pickup slot","Geldfach":"Cash compartment","Geldfach – kein Verkauf":"Cash compartment – not for sale","Sperren/Entsperren":"Lock/unlock","Relais Test":"Relay test","Auffüllen":"Refill","Öffnen":"Open","Passwort":"Password","Geldfach öffnen – Admin-Passwort zur Bestätigung":"Open cash compartment – confirm with admin password","Geldfach jetzt öffnen?":"Open the cash compartment now?","Slot Konfiguration":"Slot configuration","Anzahl aktiver Fächer":"Number of active slots","Anzahl Speichern":"Save number","Geldfach (Fachnummer, 0 = keins)":"Cash compartment (slot number, 0 = none)","Geldfach Speichern":"Save cash compartment","Preise & Abholfächer":"Prices & pickup slots","Gleicher Preis für alle":"Same price for all","Alle übernehmen":"Apply to all","Abholfach (PIN-Code statt Preis)":"Pickup slot (PIN code instead of price)","Alle Änderungen Speichern":"Save all changes","Display Texte":"Display texts","Slogan (Zeile 1)":"Slogan (line 1)","Footer (Zeile 2)":"Footer (line 2)","Heller Modus (weißer Hintergrund auf dem Display, sonst dunkel)":"Light mode (white background on the display, otherwise dark)","Töne aktiv (Summer für Tasten, Münzen, Kauf-Melodie)":"Sounds on (buzzer for keys, coins, purchase melody)","Sprache (Display & Web-Interface)":"Language (display & web interface)","Texte & Design übernehmen":"Apply texts & design","Guthaben":"Credit","Sekunden":"seconds","Minuten":"minutes","Einstellungen Speichern":"Save settings","Einstellungen speichern":"Save settings","Speichern":"Save","Benachrichtigungen":"Notifications","Verkauf":"Sale","Fast leer":"Almost empty","Fach leer":"Slot empty","Test-Nachricht Senden":"Send test message","Koppeln":"Pair","Reader prüfen":"Check reader","IP-Adresse":"IP address","Statische IP":"Static IP","Speichern & Neustart":"Save & restart","WLAN wechseln":"Change Wi-Fi","Verbinden & Neustart":"Connect & restart","Neues Admin Passwort":"New admin password","Passwort ändern":"Change password","Version prüfen":"Check version","Alles aktualisieren":"Update everything","Datei Upload":"File upload","Gesamtumsatz":"Total revenue","Verkäufe gesamt":"Total sales","Bar (letzte 50)":"Cash (last 50)","Karte (letzte 50)":"Card (last 50)","Kassenstand":"Cash box","Statistik löschen":"Clear statistics","Letzte Verkäufe":"Recent sales","Zeit":"Time","Preis":"Price","Zahlung":"Payment","Noch keine Verkäufe":"No sales yet","Bar":"Cash","Karte":"Card","Bar + Karte":"Cash + card","Wirklich Guthaben aufladen?":"Really add credit?","Kassenstand auf 0 setzen?":"Set cash box to 0?","Summe aller eingeworfenen Münzen und Scheine seit dem letzten „Kasse geleert“. Kartenzahlungen und manuell aufgeladenes Guthaben zählen nicht.":"Total of all coins and notes inserted since the last “Cash box emptied”. Card payments and manually added credit are not counted.","Kassenstand wirklich auf 0 setzen?":"Really set the cash box to 0?","Gespeichert.":"Saved.","Gespeichert – diese Felder waren leer oder ungültig und wurden NICHT übernommen: %1":"Saved – these fields were empty or invalid and were NOT applied: %1","Einstellungen waren nicht vollständig geladen – es wurde NICHTS gespeichert. Bitte Seite neu laden.":"Settings were not fully loaded – NOTHING was saved. Please reload the page.","Nicht angemeldet - bitte neu einloggen.":"Not logged in – please log in again.","Keine Verbindung zum Automaten.":"No connection to the machine.","Ungültiges Fach.":"Invalid slot.","Kauf/Zahlung läuft gerade – bitte kurz warten.":"A purchase/payment is in progress – please wait.","Ausgabe läuft gerade – bitte warten.":"Dispensing in progress – please wait.","Passwort zu kurz (mindestens 4 Zeichen).":"Password too short (at least 4 characters).","FEHLER: Passwort konnte nicht gespeichert werden (NVS-Speicher voll).":"ERROR: Password could not be saved (settings memory full).","Passwort geändert.":"Password changed.","Absturzzähler zurückgesetzt.":"Crash counter reset.","Statistik zurückgesetzt.":"Statistics reset.","Kassenstand zurückgesetzt.":"Cash box reset.","Ungültiger Betrag (höchstens %1 € pro Vorgang).":"Invalid amount (max. €%1 per transaction).","Guthaben angepasst.":"Credit adjusted.","Guthaben zurückgesetzt.":"Credit reset.","Das Geldfach kann nicht aufgefüllt werden.":"The cash compartment cannot be refilled.","Fach %1 ist ein Abholfach – bitte in der Slot-Konfiguration einen neuen Code setzen.":"Slot %1 is a pickup slot – please set a new code in the slot configuration.","Fach %1 ist gesperrt.":"Slot %1 is locked.","Fach %1 aufgefüllt.":"Slot %1 refilled.","Alle Fächer aufgefüllt.":"All slots refilled.","Das Geldfach kann nicht gesperrt werden.":"The cash compartment cannot be locked.","Fach %1 gesperrt.":"Slot %1 locked.","Fach %1 entsperrt.":"Slot %1 unlocked.","FEHLER: Fächer konnten nicht gespeichert werden (NVS-Speicher voll).":"ERROR: Slots could not be saved (settings memory full).","Ungültige Anzahl Fächer (1–%1).":"Invalid number of slots (1–%1).","Anzahl Fächer unverändert.":"Number of slots unchanged.","FEHLER: Fächer-Anzahl konnte nicht gespeichert werden (NVS-Speicher voll). Bitte Werksreset durchführen (Reset-Knopf 2 s halten, dann 2 und #).":"ERROR: Number of slots could not be saved (settings memory full). Please do a factory reset (hold reset button 2 s, then 2 and #).","Anzahl Fächer aktualisiert.":"Number of slots updated.","Geldfach: nur über „Geldfach öffnen“ mit Passwort.":"Cash compartment: only via “Open cash compartment” with password.","Relais-Fehler – Fach %1 wurde nicht geöffnet.":"Relay error – slot %1 was not opened.","Relais Fach %1 ausgelöst.":"Relay of slot %1 triggered.","Keine Fächer vorhanden.":"No slots available.","Alle Fächer werden nacheinander geöffnet.":"All slots are being opened one after another.","Keine leeren Fächer vorhanden.":"No empty slots.","Leere Fächer werden nacheinander geöffnet.":"Empty slots are being opened one after another.","Ungültige Fachnummer (0–%1, 0 = kein Geldfach).":"Invalid slot number (0–%1, 0 = no cash compartment).","FEHLER: Geldfach konnte nicht gespeichert werden (NVS-Speicher voll).":"ERROR: Cash compartment could not be saved (settings memory full).","Kein Geldfach konfiguriert.":"No cash compartment configured.","Bitte zuerst das Standard-Passwort ändern (Sicherheit) – vorher bleibt das Geldfach zu.":"Please change the default password first (security) – until then the cash compartment stays closed.","Zu viele Fehlversuche – bitte später erneut versuchen.":"Too many failed attempts – please try again later.","Zu viele Fehlversuche – Sitzung beendet, Login 5 Minuten gesperrt.":"Too many failed attempts – session ended, login locked for 5 minutes.","Falsches Passwort – Geldfach bleibt zu.":"Wrong password – cash compartment stays closed.","Automat ist gerade beschäftigt – bitte kurz warten.":"The machine is busy – please wait a moment.","Relais-Fehler – Geldfach wurde nicht geöffnet.":"Relay error – cash compartment was not opened.","Geldfach geöffnet.":"Cash compartment opened.","Telegram ist nicht aktiviert oder nicht vollständig eingerichtet.":"Telegram is not enabled or not fully set up.","Testnachricht wird gesendet – bitte Telegram-Chat prüfen.":"Test message is being sent – please check your Telegram chat.","NICHT gespeichert – ungültige oder doppelt vergebene Impulszahl bei: %1":"NOT saved – invalid or duplicate pulse count for: %1","SSID darf nicht leer sein.":"SSID must not be empty.","WLAN wird gewechselt zu „%1“. Der Automat startet neu. Ist das Netz nicht erreichbar, öffnet er den Setup-Hotspot HANIMAT-Setup.":"Switching Wi-Fi to “%1”. The machine restarts. If the network is not reachable, it opens the setup hotspot HANIMAT-Setup.","Netzwerkeinstellungen gespeichert. Der Automat startet neu.":"Network settings saved. The machine restarts.","Kartenzahlung läuft gerade – bitte warten.":"A card payment is in progress – please wait.","Kopplung fehlgeschlagen – bitte Code prüfen.":"Pairing failed – please check the code.","Terminal gekoppelt. Reader-ID: %1":"Terminal paired. Reader ID: %1","Terminal entkoppelt.":"Terminal unpaired.","Terminal lokal entfernt (SumUp-API hat nicht geantwortet).":"Terminal removed locally (SumUp API did not respond).","Terminal OK – Reader ist online, Akku %1 %.":"Terminal OK – reader is online, battery %1 %.","Terminal OK – Reader %1 ist online.":"Terminal OK – reader %1 is online.","Terminal gekoppelt, aber offline – bitte einschalten und Netz prüfen. Reader-ID: %1":"Terminal paired but offline – please switch it on and check its network. Reader ID: %1","Terminal OK – Reader %1 ist aktiv.":"Terminal OK – reader %1 is active.","Terminal nicht gefunden – bitte neu koppeln. Reader-ID war: %1":"Terminal not found – please pair again. Reader ID was: %1","WLAN verbunden":"Wi-Fi connected","gehen verloren!":"will be lost!","nach dem Neustart.":"after the restart.","Update gestartet":"Update started","Start fehlgeschlagen":"Start failed","Details im Log":"Details in the log","Schreibfehler":"Write error","Partition fehlt":"Partition missing","Erfolgreich!":"Successful!","⚠️ HANIMAT Absturz erkannt!\nGrund: %s\nAbsturzzähler gesamt: %d\nFirmware: %s":"⚠️ HANIMAT crash detected!\nReason: %s\nTotal crash count: %d\nFirmware: %s","⚠️ HANIMAT: Guthaben hat %s EUR überschritten (aktuell %s EUR).":"⚠️ HANIMAT: Credit exceeded %s EUR (currently %s EUR).","🍯 VERKAUF: Fach #%d wurde verkauft und ist jetzt leer.":"🍯 SALE: Slot #%d was sold and is now empty.","📦 ABHOLUNG: Fach #%d wurde abgeholt und ist jetzt leer.":"📦 PICKUP: Slot #%d was picked up and is now empty.","💳 HANIMAT: Kartenzahlung über %s EUR kam erst nach Abbruch/Timeout an und wurde als Guthaben gutgeschrieben.":"💳 HANIMAT: A card payment of %s EUR arrived only after cancel/timeout and was added as credit.","✅ HANIMAT: Relais-Fehler behoben, alle Relais sind wieder aus.":"✅ HANIMAT: Relay fault resolved, all relays are off again.","🚨 HANIMAT: Ein Relais lässt sich nicht ausschalten (I2C-Fehler)! Verkauf ist gesperrt. Bitte Relais-Platine und Verkabelung prüfen.":"🚨 HANIMAT: A relay cannot be switched off (I2C error)! Sales are blocked. Please check the relay board and wiring.","🚨 ALARM: Der HANIMAT ist komplett ausverkauft! Bitte auffüllen! 😭":"🚨 ALARM: The HANIMAT is completely sold out! Please refill! 😭","⚠️ INFO: Der HANIMAT ist fast leer!\nVerfügbare Fächer: %d":"⚠️ INFO: The HANIMAT is almost empty!\nAvailable slots: %d","⚠️ HANIMAT Heap-Warnung: Nur noch %u KB frei. Neustart empfohlen.":"⚠️ HANIMAT memory warning: only %u KB free. Restart recommended.","🚨 HANIMAT: Einstellungen können nicht gespeichert werden (NVS-Speicher voll)! Änderungen gehen beim Neustart verloren. Bitte Fächer-Anzahl prüfen, notfalls Werksreset.":"🚨 HANIMAT: Settings cannot be saved (settings memory full)! Changes will be lost on restart. Please check the number of slots, factory reset if necessary.","⚠️ HANIMAT: NVS-Speicher zu %d%% belegt. Bald können Einstellungen nicht mehr gespeichert werden.":"⚠️ HANIMAT: Settings memory %d%% full. Soon settings can no longer be saved.","🚨 HANIMAT Sicherheitswarnung!\nZu viele falsche Passwort-Eingaben (%s).\nZugriff von dieser Adresse vorübergehend gesperrt.\nFirmware: %s":"🚨 HANIMAT security warning!\nToo many wrong password attempts (%s).\nAccess from this address temporarily locked.\nFirmware: %s","💰 HANIMAT: Geldfach wurde über das Web-Interface geöffnet. Kassenstand: %s EUR.":"💰 HANIMAT: Cash compartment was opened via the web interface. Cash box: %s EUR.","👋 Hallo vom HANIMAT! Dies ist eine Testnachricht. Version: %s":"👋 Hello from HANIMAT! This is a test message. Version: %s","🔄 HANIMAT Update gestartet:%s":"🔄 HANIMAT update started:%s","✅ HANIMAT Update OK:%s":"✅ HANIMAT update OK:%s","❌ HANIMAT Firmware-Fehler: %s":"❌ HANIMAT firmware error: %s","❌ HANIMAT WebIF-Fehler: %s":"❌ HANIMAT web UI error: %s","FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).":"ERROR: Settings could not be saved (settings memory full).","Gutschrift":"Credit note","Gutschrift (letzte 50)":"Credit note (last 50)","Verkäufe, die (teilweise) mit manuell aufgeladenem Guthaben bezahlt wurden":"Sales paid (partly) with manually added credit","Fach %1":"Slot %1","Fach #%1":"Slot #%1","Erweiterung %1":"Extension %1","Fächer %1":"Slots %1","%1 Fächer":"%1 slots","(%1 Einträge)":"(%1 entries)","%1 Speicherfehler seit Neustart – Änderungen gehen verloren!":"%1 storage errors since restart – changes will be lost!","Antwort vom Automaten nicht lesbar (HTTP %1).":"Response from the machine not readable (HTTP %1).","Verbinde zu hanimat.at...":"Connecting to hanimat.at...","Update verfügbar!":"Update available!","Alles aktuell.":"Everything up to date.","Fehler:":"Error:","Update läuft... Gerät startet neu. Bitte warten.":"Update running... the device will restart. Please wait.","Fehler beim Laden.":"Error while loading.","Alles aktuell. Kein Update notwendig.":"Everything up to date. No update needed.","Absturz / Neustart":"Crash / restart","Alle Verkaufsstatistiken wirklich löschen?":"Really delete all sales statistics?","Als Abholfach definieren":"Define as pickup slot","Ausgabe & Bedienung":"Dispensing & operation","Automatischer Guthaben-Reset":"Automatic credit reset","Benachrichtigung bei unerwartetem Neustart":"Notification on unexpected restart","Benachrichtigung bei zu vielen fehlerhaften Login-Versuchen":"Notification on too many failed login attempts","Bot-Zugangsdaten":"Bot credentials","Brute-Force Angriff":"Brute-force attack","Code (8-stellig)":"Code (8 digits)","DNS-Server":"DNS server","Den Token erhältst du vom @BotFather auf Telegram.":"You get the token from @BotFather on Telegram.","Die numerische ID deines Chats. Mit @userinfobot herausfinden.":"The numeric ID of your chat. Find it with @userinfobot.","Dieses Fach ist am Automaten nicht wählbar und öffnet sich nur hier im Web-Interface (Dashboard) nach Eingabe des Admin-Passworts.":"This slot cannot be selected at the machine and only opens here in the web interface (dashboard) after entering the admin password.","Display Ruhemodus":"Display idle mode","Entkoppeln (Reset)":"Unpair (reset)","Entprellzeit Scheineinwurf":"Note debounce time","Fachauswahl Timeout":"Slot selection timeout","Falls das Netz nicht erreichbar ist, wechselt er automatisch in den Setup-Modus":"If the network is not reachable, it automatically switches to setup mode","Firmware Update":"Firmware update","Firmware installiert:":"Firmware installed:","Firmware verfügbar:":"Firmware available:","Guthaben-Schwelle überschritten":"Credit threshold exceeded","IP-Konfiguration":"IP configuration","Inaktivität bis Reset":"Inactivity until reset","Inaktivitäts-Reset":"Inactivity reset","Letzter Neustart | Absturz:":"Last restart | crash:","LittleFS (Web-Interface)":"LittleFS (web interface)","Maximale Aufladung":"Maximum top-up","Maximales Guthaben":"Maximum credit","Mein WLAN":"My Wi-Fi","Meldung wenn ein Fach vollständig leer ist":"Message when the machine is completely empty","Meldung, sobald das Guthaben den unten eingestellten Betrag überschreitet":"Message as soon as the credit exceeds the amount set below","Mindestabstand zwischen zwei Impuls-Flanken des Scheinprüfers. Verhindert Doppelzählungen durch Prellen. Standardwert: 75 ms":"Minimum gap between two pulse edges of the note validator. Prevents double counting caused by bouncing. Default: 75 ms","Münzakzeptor":"Coin acceptor","Münzeinwurf Verzögerung":"Coin insertion delay","Münzprüfer":"Coin validator","Münzprüfer — Münze → Pulse":"Coin validator — coin → pulses","Nach dem Speichern startet der Automat neu.":"After saving, the machine restarts.","Nach dem Speichern verbindet sich der Automat mit dem neuen Netz und startet neu.":"After saving, the machine connects to the new network and restarts.","Nach dieser Inaktivitätsdauer kehrt das Display automatisch zum Startbildschirm zurück. Standardwert: 20000 ms":"After this period of inactivity the display returns to the start screen. Default: 20000 ms","Nach dieser Zeit ohne Aktivität im Web-Interface wird die Anmeldung automatisch beendet. Standardwert: 600 s":"After this time without activity in the web interface you are logged out automatically. Default: 600 s","Nach so vielen Minuten ohne Nutzung wird ein vorhandenes Guthaben automatisch gelöscht (nur wenn oben aktiviert). Standardwert: 10 Minuten.":"After this many minutes without use any remaining credit is cleared automatically (only if enabled above). Default: 10 minutes.","Nachricht bei jedem erfolgreichen Kauf":"Message on every successful purchase","Obergrenze für \"Guthaben hinzufügen\" pro einzelnem Vorgang. Standardwert: 50 €.":"Limit for \"Add credit\" per single transaction. Default: €50.","Online Update":"Online update","Pairing":"Pairing","Pulse-Anzahl je Münze. 0 = nicht aktiv.":"Number of pulses per coin. 0 = not active.","Pulse-Anzahl je Schein. 0 = nicht aktiv.":"Number of pulses per note. 0 = not active.","Relais Ausgabezeit":"Relay dispensing time","Reset €":"Reset €","Reset-Uhrzeit":"Reset time","SSID (Netzwerkname)":"SSID (network name)","Scheinakzeptor":"Note acceptor","Scheingruppen Timeout":"Note pulse group timeout","Scheinprüfer":"Note validator","Scheinprüfer — Schein → Pulse":"Note validator — note → pulses","Schwellwert (Stück)":"Threshold (count)","Schwellwert (€)":"Threshold (€)","Sendet alle 60 Minuten einen anonymen Heartbeat an hanimat.at. Wird für Systemüberwachung genutzt.":"Sends an anonymous heartbeat to hanimat.at every 60 minutes. Used for system monitoring.","Sendet eine Test-Nachricht an die oben eingetragene Chat ID.":"Sends a test message to the chat ID entered above.","Setup-Anleitung":"Setup guide","Setzt das Bar-Guthaben täglich zur gewählten Uhrzeit automatisch auf 0 zurück. Läuft gerade ein Kauf, wird der Reset bis danach verschoben.":"Automatically resets the credit to 0 every day at the chosen time. If a purchase is in progress, the reset waits until it is finished.","Setzt vorhandenes Guthaben zurück, wenn der Automat eine Weile nicht benutzt wurde (ein Tastendruck zählt bereits als Nutzung). Funktioniert unabhängig von der Uhrzeit/NTP.":"Resets remaining credit when the machine has not been used for a while (a key press already counts as use). Works independently of the clock/NTP.","Sicherheitsnetz: Münzen, Scheine und manuelle Gutschriften können das Guthaben nie über diesen Wert heben. Bezahlte Kartenzahlungen werden nie gekappt. Muss mindestens so hoch sein wie der höchste Fachpreis. Standardwert: 100 €.":"Safety net: coins, notes and manual credits can never raise the credit above this value. Paid card payments are never capped. Must be at least as high as the highest slot price. Default: €100.","Sitzungs Timeout":"Session timeout","Slot Config":"Slot config","Status-Ping aktiviert":"Status ping enabled","Status: Warte auf Prüfung...":"Status: waiting for check...","Subnetzmaske":"Subnet mask","SumUp Aktiviert":"SumUp enabled","SumUp Terminal":"SumUp terminal","System Logs":"System logs","Tastatureingabe Timeout":"Keypad input timeout","Telegram Integration Aktivieren":"Enable Telegram integration","Timeout (s)":"Timeout (s)","Uhrzeit, zu der das Guthaben täglich automatisch auf 0 gesetzt wird (nur wenn oben aktiviert).":"Time of day at which the credit is automatically set to 0 (only if enabled above).","Upload & Flash":"Upload & flash","WLAN wirklich wechseln? Das Gerät startet neu.":"Really change Wi-Fi? The device restarts.","Warnung wenn die Restmenge den Schwellwert erreicht":"Warning when the remaining stock reaches the threshold","Wartezeit auf eine zweite Ziffer nach dem ersten Tastendruck. Standardwert: 3000 ms":"Time to wait for a second digit after the first key press. Default: 3000 ms","Wartezeit nach dem Einwurf einer Münze, bevor die Impulse ausgewertet werden. Bei Rauschproblemen oder Fehlzählungen erhöhen. Standardwert: 150 ms":"Waiting time after a coin is inserted before the pulses are evaluated. Increase on noise problems or miscounts. Default: 150 ms","Wartezeit nach dem letzten Impuls eines Scheins, bis der Gesamtwert verarbeitet wird. Muss größer sein als die Lücke zwischen den Impulsen eines Scheins. Standardwert: 1500 ms":"Waiting time after the last pulse of a note until its value is processed. Must be longer than the gap between the pulses of one note. Default: 1500 ms","Web-Interface":"Web interface","WebIF installiert:":"Web UI installed:","WebIF verfügbar:":"Web UI available:","Wie lange das Ausgabe-Relais aktiviert bleibt (= Motorlaufzeit). Zu kurz → Produkt wird nicht ausgegeben. Standardwert: 5000 ms":"How long the dispensing relay stays on (= motor run time). Too short → product is not dispensed. Default: 5000 ms","Wie lange ein gewähltes Fach aktiv bleibt, ohne dass der Kauf bestätigt wird. Standardwert: 10000 ms":"How long a selected slot stays active without the purchase being confirmed. Default: 10000 ms","Zahlungskanäle":"Payment channels","max. 50 Einträge":"max. 50 entries","· Passwort:":"· Password:","ⓘ Pulse = 0 bedeutet: diese Münze wird nicht akzeptiert.":"ⓘ Pulses = 0 means: this coin is not accepted.","ⓘ Pulse = 0 bedeutet: dieser Schein wird nicht akzeptiert.":"ⓘ Pulses = 0 means: this note is not accepted.","Bitte warten (max. 30 s)":"Please wait (max. 30 s)","Passwort falsch?":"Wrong password?","Netz nicht gefunden":"Network not found","Keine IP vom Router":"No IP from router","Router antwortet nicht":"Router not responding","Fehlercode %d":"Error code %d","🚨 HANIMAT Sicherheitswarnung!\nAbholfach #%d: %d falsche Codes eingegeben.\nCode-Eingabe für %d Minuten gesperrt.":"🚨 HANIMAT security warning!\nPickup slot #%d: %d wrong codes entered.\nCode entry locked for %d minutes.","Max. Guthaben NICHT übernommen – es muss mindestens so hoch sein wie der höchste Fachpreis (%1 €). Die übrigen Einstellungen wurden gespeichert.":"Max. credit NOT applied – it must be at least as high as the highest slot price (%1 €). The other settings were saved.","Preis NICHT übernommen für Fach %1 – höher als das max. Guthaben (Einstellungen → Maximales Guthaben). Die übrigen Änderungen wurden gespeichert.":"Price NOT applied for slot %1 – higher than the max. credit (Settings → Maximum credit). The other changes were saved.","Anfrage abgelehnt (Sicherheitsprüfung). Bitte die Seite neu laden und erneut versuchen.":"Request rejected (security check). Please reload the page and try again.","Zu viele Fehlversuche – Sitzung beendet, Login %1 Minuten gesperrt.":"Too many failed attempts – session ended, login locked for %1 minutes.","Aktuelles Passwort falsch – Passwort wurde nicht geändert.":"Current password is wrong – password was not changed.","Ungültige IP-Adresse: %1":"Invalid IP address: %1","Ungültige Subnetzmaske: %1 (z.B. 255.255.255.0)":"Invalid subnet mask: %1 (e.g. 255.255.255.0)","Ungültiges Gateway: %1":"Invalid gateway: %1","Ungültiger DNS-Server: %1":"Invalid DNS server: %1","Gateway %1 liegt nicht im Netz der IP-Adresse – bitte IP, Gateway und Subnetzmaske prüfen.":"Gateway %1 is not in the network of the IP address – please check IP, gateway and subnet mask.","Service-Menü am Automaten ist offen – Update bitte später starten.":"The service menu is open on the machine – please start the update later.","Es läuft bereits ein Update.":"An update is already running.","Ausgabe oder Relais-Test läuft gerade – Update bitte später starten.":"Dispensing or relay test in progress – please start the update later.","Kartenzahlung läuft bzw. wird noch geprüft – Update bitte später starten.":"Card payment in progress or still being checked – please start the update later.","Datei zu groß – das ist keine passende Datei für diesen Automaten.":"File too large – this is not a suitable file for this machine.","Firmware-Update fehlgeschlagen (%1) – siehe Log.":"Firmware update failed (%1) – see log.","Keine gültige Firmware-Datei – für das Web-Interface bitte „LittleFS (Web-Interface)“ wählen.":"Not a valid firmware file – for the web interface please choose “LittleFS (web interface)”.","Firmware-Update erfolgreich – der Automat startet neu.":"Firmware update successful – the machine is restarting.","Das ist eine Firmware-Datei – bitte oben „Firmware“ wählen. Es wurde nichts verändert.":"This is a firmware file – please choose “Firmware” above. Nothing was changed.","Keine gültige WebIF-Datei (LittleFS-Image) – es wurde nichts verändert.":"Not a valid web interface file (LittleFS image) – nothing was changed.","WebIF-Update fehlgeschlagen (%1) – siehe Log.":"Web interface update failed (%1) – see log.","WebIF-Update erfolgreich – der Automat startet neu.":"Web interface update successful – the machine is restarting.","Keine Datei empfangen.":"No file received.","Sicherheitshinweis: Das Admin-Passwort ist noch das Standard-Passwort. Bitte jetzt ändern – sonst kann sich jeder im WLAN anmelden.":"Security notice: the admin password is still the default password. Please change it now – otherwise anyone on the Wi-Fi can log in.","Aktuelles Passwort":"Current password","Gespeicherte Zugangsdaten werden nur verdeckt angezeigt. Feld leer lassen = unverändert, „-“ eingeben = löschen.":"Stored credentials are only shown masked. Leave the field empty = unchanged, enter “-” = delete.","Pause":"Pause","Weiter":"Resume","Kopieren":"Copy","Log in die Zwischenablage kopiert.":"Log copied to clipboard.","Kopieren nicht möglich – bitte Text markieren und Strg+C drücken.":"Copying not possible – please select the text and press Ctrl+C.","Upload läuft... %1 %":"Uploading... %1 %","Verbindung unterbrochen – startet der Automat gerade neu, bitte in ca. 20 Sekunden die Seite neu laden.":"Connection interrupted – if the machine is restarting, please reload the page in about 20 seconds.","(unbekannt)":"(unknown)","Hinweis: Bei einem WebIF-Update werden Verkaufs- und Ereignis-Log gesichert. Reicht der Speicher nicht oder fällt dabei der Strom aus, gehen sie verloren.":"Note: a web interface update backs up the sales log and event log. If there is not enough memory or the power fails during the update, they are lost.","SumUp gerade beschäftigt, bitte gleich erneut versuchen.":"SumUp is busy right now, please try again in a moment.","⚠️ HANIMAT Absturzschleife: %d weitere Abstürze kurz hintereinander.\nLetzter Grund: %s\nLäuft jetzt seit 10 min stabil.\nFirmware: %s":"⚠️ HANIMAT crash loop: %d more crashes in quick succession.\nLast reason: %s\nRunning stable for 10 min now.\nFirmware: %s","Guthaben %s":"Credit %s","Fach %d":"Slot %d","oder Fach 1–%d wählen":"or choose slot 1–%d","Fach wählen":"Choose slot","Zweite Ziffer oder # drücken":"Second digit or press #","Nächste Ziffer oder # drücken":"Next digit or press #","Dieses Fach ist gerade nicht verfügbar.":"This slot is currently not available.","Leider leer":"Sorry, empty","Bitte ein anderes Fach wählen.":"Please choose another slot.","Dein Guthaben bleibt erhalten.":"Your credit is kept.","Anderes Fach":"Other slot","Abholfach %d":"Pickup slot %d","bezahlt":"paid","Für dich reserviert.":"Reserved for you.","Mit # den Abholcode eingeben.":"Press # to enter your pickup code.","Code eingeben":"Enter code","%d-stelliger Code vom Betreiber":"%d-digit code from the operator","Guthaben reicht – mit # kaufen":"Enough credit – press # to buy","Es fehlen noch":"Still missing","%s von %s eingeworfen":"%s of %s inserted","Scheine gesperrt – bitte Münzen einwerfen":"Notes blocked – please insert coins","Jetzt Fach wählen und kaufen":"Now choose a slot and buy","Vielen Dank!":"Thank you!","Bitte Produkt aus Fach %d entnehmen":"Please take your product from slot %d","%s bezahlt":"%s paid","Hinweis":"Notice","Jetzt kaufen":"Buy now","Kaufen":"Buy","Zurück":"Back","Bestätigen":"Confirm","Löschen":"Delete","Abbrechen":"Cancel","Fach %s":"Slot %s","Ungültige Fachnummer":"Invalid slot number","Bitte Fach 1–%d wählen.":"Please choose slot 1–%d.","Es fehlen noch %s":"Still missing %s","Bitte Geld einwerfen.":"Please insert money.","Kein Fach gewählt":"No slot chosen","Bitte zuerst ein Fach wählen.":"Please choose a slot first.","Code falsch":"Wrong code","Code gesperrt":"Code locked","Zu viele falsche Versuche.":"Too many wrong attempts.","Wieder möglich in %d Minuten.":"Possible again in %d minutes.","Wieder möglich in 1 Minute.":"Possible again in 1 minute.","Automat":"Machine","Störung":"Malfunction","Gerade außer Betrieb.":"Currently out of order.","Bitte später erneut versuchen.":"Please try again later.","Guthaben %s bleibt gespeichert":"Credit %s remains saved","Betrag zu klein":"Amount too small","Kartenzahlung erst ab %s":"Card payment from %s","Kartenzahlung":"Card payment","Zu zahlen: %s":"To pay: %s","Karte oder Handy ans Terminal halten":"Hold card or phone to the terminal","Gerade nicht möglich":"Not possible right now","Bitte mit Münzen oder Scheinen bezahlen.":"Please pay with coins or notes.","Bezahlt":"Paid","Betrag wurde als Guthaben gutgeschrieben.":"Amount was added as credit.","Abgebrochen":"Cancelled","Zeit abgelaufen":"Time expired","Zahlung erhalten":"Payment received","Guthaben: %s":"Credit: %s","%d,%02d €":"€%d.%02d","startet …":"starting …","Ersteinrichtung":"First setup","Mit Handy verbinden":"Connect with your phone","WLAN  %s":"WiFi  %s","Passwort  %s":"Password  %s","Danach öffnet sich die Einrichtung.":"The setup page then opens.","Oder Browser: %s":"Or browser: %s","IP  %s":"IP  %s","Offline-Modus":"Offline mode","Eigener Hotspot aktiv":"Own hotspot active","Webif  %s":"Web UI  %s","Verkauf mit Bargeld läuft normal.":"Cash sales work as usual.","Schalter umlegen für normalen Betrieb":"Flip the switch for normal operation","Info":"Info","Firmware  %s":"Firmware  %s","http://%s.local":"http://%s.local","Verbinde mit WLAN …":"Connecting to WiFi …","WLAN „%s“":"WiFi \"%s\"","Verbindung fehlgeschlagen":"Connection failed","Nur 2,4 GHz möglich":"Only 2.4 GHz supported","Setup-Hotspot startet erneut …":"Setup hotspot restarting …","Zurücksetzen":"Reset","WLAN zurücksetzen":"Reset WiFi","Einstellungen bleiben":"Settings are kept","Werkseinstellungen":"Factory reset","Alles wird gelöscht":"Everything is erased","WLAN zurücksetzen?":"Reset WiFi?","Alle Einstellungen bleiben erhalten.":"All settings are kept.","Werkseinstellungen?":"Factory reset?","Alle Einstellungen gehen verloren!":"All settings will be lost!","WLAN wird zurückgesetzt …":"Resetting WiFi …","Setup-Hotspot startet":"Setup hotspot starts","Werksreset läuft …":"Factory reset running …","System-Update":"System update","Verbinde …":"Connecting …","Firmware wird geladen":"Loading firmware","Webif wird geladen":"Loading web UI","Update-Fehler":"Update error","Update erfolgreich":"Update successful","Neustart …":"Restarting …","Bitte nicht ausschalten":"Please do not switch off","Update fehlgeschlagen":"Update failed","Update fertig":"Update finished","Automat startet neu …":"Machine is restarting …","Abschluss fehlgeschlagen":"Finishing failed","Webif-Update":"Web UI update","Webif-Fehler":"Web UI error","Löschen fehlgeschlagen":"Erase failed","WLAN":"WiFi","Schein %1 € ist größer als das max. Guthaben %2 € – Schein deaktivieren oder Guthaben erhöhen.":"Note %1 € is larger than the max. credit %2 € – disable the note or increase the credit.","Ausgabe läuft gerade – bitte gleich erneut versuchen.":"Dispensing in progress – please try again in a moment.","Ungültiger Netzwerkname „%1“ – erlaubt sind 1–32 Zeichen: a–z, 0–9 und „-“ (nicht am Anfang oder Ende).":"Invalid network name “%1” – allowed are 1–32 characters: a–z, 0–9 and “-” (not at the start or end).","Netzwerkname unverändert.":"Network name unchanged.","Netzwerkname gespeichert. Der Automat startet neu und ist danach unter http://%1.local erreichbar.":"Network name saved. The machine restarts and will then be reachable at http://%1.local.","Webif-Adresse":"Web UI address","Webif-Adresse | IP:":"Web UI address | IP:","Netzwerkname":"Network name","Name im Netz (Adresse http://name.local)":"Name on the network (address http://name.local)","Bei mehreren Automaten im selben Netz unterschiedlich wählen, z. B. hanimat-hofladen.":"Choose a different name for each machine on the same network, e.g. hanimat-farmshop.","Netzwerkname speichern? Das Gerät startet neu.":"Save network name? The device will restart.","Fernzugriff (WireGuard)":"Remote access (WireGuard)","Status:":"Status:","Aus":"Off","Fernzugriff aktiviert":"Remote access enabled","Tunnel-IP":"Tunnel IP","z. B. 10.8.0.2":"e.g. 10.8.0.2","Präfix":"Prefix","Server (Host)":"Server (host)","z. B. vpn.example.com":"e.g. vpn.example.com","Port":"Port","Keepalive":"Keepalive","(s, 0 = aus)":"(s, 0 = off)","Server-Public-Key":"Server public key","Eigener privater Schlüssel":"Own private key","Wird nur verdeckt angezeigt. Feld leer lassen = unverändert, „-“ eingeben = löschen.":"Only shown masked. Leave empty = unchanged, enter “-” = delete.","Öffentlicher Schlüssel des Automaten":"Public key of the machine","noch kein Schlüssel":"no key yet","Eintrag für den Server":"Entry for the server","Schlüsselpaar erzeugen":"Generate key pair","Fernzugriff speichern? Das Gerät startet neu.":"Save remote access? The device will restart.","Neues Schlüsselpaar erzeugen? Der bisherige Schlüssel wird ersetzt – der Eintrag am Server muss danach angepasst werden.":"Generate a new key pair? The current key will be replaced – the entry on the server must be updated afterwards.","Danach ist das Webif über %1 erreichbar. Auf dem Server muss Weiterleitung zwischen den Peers erlaubt sein.":"The web interface is then reachable at %1. Forwarding between peers must be allowed on the server.","Warte auf WLAN":"Waiting for Wi-Fi","Warte auf Uhrzeit":"Waiting for time sync","Server wird gesucht":"Looking up server","Verbinde…":"Connecting…","Verbunden":"Connected","Fehler":"Error","seit %1":"since %1","In die Zwischenablage kopiert.":"Copied to clipboard.","Ungültiges Präfix – erlaubt ist %1.":"Invalid prefix – allowed is %1.","Ungültiger Port – erlaubt ist %1.":"Invalid port – allowed is %1.","Ungültiger Keepalive – erlaubt sind %1 Sekunden.":"Invalid keepalive – allowed are %1 seconds.","Ungültige Tunnel-IP: %1 (z. B. 10.8.0.2, nicht Netz- oder Broadcast-Adresse)":"Invalid tunnel IP: %1 (e.g. 10.8.0.2, not the network or broadcast address)","Ungültiger Server: %1 (DNS-Name oder IP, erlaubt sind A–Z, 0–9, „.“ und „-“)":"Invalid server: %1 (DNS name or IP, allowed are A–Z, 0–9, “.” and “-”)","Ungültiger Server-Public-Key – erwartet werden 44 Zeichen Base64 (32 Byte).":"Invalid server public key – expected are 44 Base64 characters (32 bytes).","Ungültiger privater Schlüssel – erwartet werden 44 Zeichen Base64 (32 Byte).":"Invalid private key – expected are 44 Base64 characters (32 bytes).","Kein privater Schlüssel gespeichert – bitte zuerst ein Schlüsselpaar erzeugen.":"No private key stored – please generate a key pair first.","Fernzugriff unverändert.":"Remote access unchanged.","Fernzugriff gespeichert. Der Automat startet neu.":"Remote access saved. The machine restarts.","Schlüssel konnte nicht erzeugt werden.":"Key could not be generated.","Neues Schlüsselpaar gespeichert. Öffentlichen Schlüssel beim Server eintragen – wirksam nach dem nächsten Neustart.":"New key pair saved. Enter the public key on the server – takes effect after the next restart.","Tunnel konnte nicht gestartet werden.":"Tunnel could not be started.","Server-Adresse nicht auflösbar, neuer Versuch läuft.":"Server address cannot be resolved, retrying.","Tunnel-IP fehlt oder ist ungültig.":"Tunnel IP missing or invalid.","Server (Host) fehlt oder ist ungültig.":"Server (host) missing or invalid.","Server-Public-Key fehlt oder ist ungültig.":"Server public key missing or invalid.","Eigener privater Schlüssel fehlt – bitte Schlüsselpaar erzeugen.":"Own private key missing – please generate a key pair.","Service":"Service","Service · %s":"Service · %s","Service-PIN eingeben":"Enter service PIN","4-stellige PIN aus dem Webif":"4-digit PIN from the web interface","PIN falsch – noch %d Versuche":"Wrong PIN – %d attempts left","PIN gesperrt":"PIN locked","OK":"OK","%d bereit · %d leer · %d gesperrt":"%d ready · %d empty · %d locked","Fach auffüllen":"Refill slot","Alle leeren auffüllen":"Refill all empty","Fach öffnen":"Open slot","Fach sperren / entsperren":"Lock / unlock slot","Geldfach öffnen":"Open cash compartment","%d Fächer":"%d slots","1 Fach":"1 slot","Übersicht":"Overview","Beenden":"Exit","Menü":"Menu","Fachnummer eingeben":"Enter slot number","Fach %d · Bereit":"Slot %d · Ready","Fach %d · Leer":"Slot %d · Empty","Fach %d · Gesperrt":"Slot %d · Locked","Fach %d ist ein Abholfach – nur im Webif":"Slot %d is a pickup slot – web interface only","Fach %d ist das Geldfach – nur im Webif":"Slot %d is the cash compartment – web interface only","Ungültig – Fach 1–%d":"Invalid – slot 1–%d","Gesperrt – erst mit 5 entsperren":"Locked – unlock with 5 first","Fach %d aufgefüllt":"Slot %d refilled","Leer → Bereit":"Empty → Ready","War schon bereit":"Was already ready","Nächste Fachnummer eingeben":"Enter next slot number","Nächstes Fach":"Next slot","%d Fächer auffüllen?":"Refill %d slots?","1 Fach auffüllen?":"Refill 1 slot?","Fach %s sind leer und werden als aufgefüllt markiert.":"Slots %s are empty and will be marked as refilled.","Fach %s ist leer und wird als aufgefüllt markiert.":"Slot %s is empty and will be marked as refilled.","Ja, auffüllen":"Yes, refill","Nein":"No","Keine leeren Fächer":"No empty slots","Alle Fächer sind bereit oder gesperrt.":"All slots are ready or locked.","%d Fächer aufgefüllt":"%d slots refilled","Fach wird geöffnet …":"Opening slot …","Status bleibt unverändert":"Status stays unchanged","Fach %d geöffnet":"Slot %d opened","Relais-Fehler – nicht geöffnet":"Relay fault – not opened","Automat beschäftigt – bitte kurz warten":"Machine busy – please wait","%d von %d geöffnet":"%d of %d opened","Danach einräumen und Tür schließen":"Then restock and close the door","%d Fächer geöffnet":"%d slots opened","Abgebrochen: %d von %d geöffnet":"Cancelled: %d of %d opened","Nach dem Einräumen mit 2 als aufgefüllt markieren":"After restocking, press 2 to mark as refilled","Alle auffüllen":"Refill all","Status":"Status","Kunden können es nicht kaufen.":"Customers cannot buy it.","Kunden können es kaufen.":"Customers can buy it.","Preis bleibt wie im Webif eingestellt.":"Price stays as set in the web interface.","Sperren":"Lock","Entsperren":"Unlock","Fach %d gesperrt":"Slot %d locked","Fach %d entsperrt":"Slot %d unlocked","Geldfach öffnen?":"Open cash compartment?","Kassenstand laut Automat:":"Cash box according to machine:","Kassenstand wird im Webif zurückgesetzt":"Cash box is reset in the web interface","Geldfach wird geöffnet …":"Opening cash compartment …","Geldfach geöffnet":"Cash compartment opened","Kassenstand %s":"Cash box %s","Fächer":"Slots","Fach %d–%d · Seite %d/%d":"Slot %d–%d · page %d/%d","%d von %d bereit":"%d of %d ready","Leer (%d)":"Empty (%d)","Gesperrt (%d)":"Locked (%d)","… und %d weitere":"… and %d more","Alle Fächer bereit":"All slots ready","Nächste Seite":"Next page","Alle Fächer":"All slots","leer":"empty","zu":"lock","Service beendet":"Service finished","Verkauf läuft wieder.":"Sales are running again.","%d aufgefüllt":"%d refilled","%d gesperrt":"%d locked","%d entsperrt":"%d unlocked","%d geöffnet":"%d opened","Keine Änderungen":"No changes","Service-Menü ist aus":"Service menu is off","Im Webif unter Einstellungen einschalten.":"Enable it in the web interface under Settings.","Taster 2 s halten = WLAN- / Werksreset":"Hold button 2 s = Wi-Fi / factory reset","🛠️ HANIMAT: Service am Automaten beendet.\n%d aufgefüllt, %d gesperrt, %d entsperrt, %d geöffnet, Dauer %d min.":"🛠️ HANIMAT: Service at the machine finished.\n%d refilled, %d locked, %d unlocked, %d opened, duration %d min.","💰 HANIMAT: Geldfach wurde am Automaten (Service-Menü) geöffnet. Kassenstand: %s EUR.":"💰 HANIMAT: Cash compartment was opened at the machine (service menu). Cash box: %s EUR.","🚨 HANIMAT Sicherheitswarnung!\nService-PIN %d-mal falsch eingegeben.\nService-Menü für %d Minuten gesperrt.":"🚨 HANIMAT security warning!\nService PIN entered wrong %d times.\nService menu locked for %d minutes.","Service-Menü am Automaten":"Service menu at the machine","Service-Menü einschalten":"Enable service menu","Für Urlaubsvertretung & Co.: Fächer auffüllen, sperren und öffnen direkt am Automaten.":"For holiday cover and the like: refill, lock and open slots right at the machine.","Service-PIN (4 Ziffern, optional)":"Service PIN (4 digits, optional)","Leer = keine PIN. Eine gespeicherte PIN wird nur verdeckt angezeigt. Feld leer lassen = unverändert, „-“ eingeben = löschen. 5 Fehlversuche sperren das Menü für 5 Minuten.":"Empty = no PIN. A saved PIN is only shown masked. Leave empty = unchanged, enter “-” = delete. 5 wrong attempts lock the menu for 5 minutes.","Geldfach im Service-Menü erlauben":"Allow cash compartment in the service menu","Zeigt den Kassenstand und öffnet das Geldfach. Der Kassenstand wird weiterhin nur hier im Webif zurückgesetzt.":"Shows the cash box total and opens the cash compartment. The cash box is still only reset here in the web interface.","Bedienung am Automaten":"Operation at the machine","Taster S1 auf der Platine kurz drücken öffnet das Service-Menü. 2 s halten öffnet wie bisher das Reset-Menü (WLAN/Werksreset). Hier lassen sich keine Preise oder Einstellungen ändern.":"Briefly pressing button S1 on the board opens the service menu. Holding it for 2 s opens the reset menu as before (Wi-Fi/factory reset). Prices and settings cannot be changed there.","Verkabelung: keine nötig – S1 ist auf der Platine bestückt. Optional kann ein zweiter Taster (Schließer) parallel zu S1 angeschlossen werden, z. B. innen an der Tür. Nicht an J8 anschließen.":"Wiring: none needed – S1 is fitted on the board. Optionally, a second push button (normally open) can be wired in parallel to S1, e.g. inside the door. Do not connect it to J8.","Im Menü: 1 Fach auffüllen · 2 alle leeren auffüllen · 3 Fach öffnen · 4 leere Fächer öffnen · 5 sperren/entsperren · 6 Geldfach (falls erlaubt) · 0 Übersicht · * beenden. Nach 10 Minuten ohne Taste endet es von selbst.":"In the menu: 1 refill slot · 2 refill all empty · 3 open slot · 4 open empty slots · 5 lock/unlock · 6 cash compartment (if allowed) · 0 overview · * exit. It ends by itself after 10 minutes without a key press.","Service-Menü speichern":"Save service menu","Die Service-PIN muss genau 4 Ziffern haben – es wurde NICHTS gespeichert.":"The service PIN must have exactly 4 digits – NOTHING was saved.","Ereignisse":"Events","Zahlungen, Preise, Fehler und Admin-Aktionen der letzten ca. 3 Tage. Neueste oben.":"Payments, prices, errors and admin actions of the last ~3 days. Newest first.","Live-Log":"Live log","Technische Details, nur die letzten Zeilen seit dem Start. Neueste unten.":"Technical details, only the latest lines since startup. Newest last.","Suchen, z. B. Fach 5 oder SumUp":"Search, e.g. slot 5 or SumUp","Nur Fehler & Warnungen":"Errors & warnings only","Heute":"Today","Gestern":"Yesterday","Keine Treffer.":"No matches.","Keine Einträge.":"No entries.","Abholfach %d · ohne Code – # vergibt einen neuen":"Pickup slot %d · no code – # assigns a new one","Neuen Abhol-Code vergeben?":"Assign a new pickup code?","Das Abholfach hat keinen Code. Ware einlegen, dann Code vergeben und dem Kunden mitteilen.":"This pickup slot has no code. Put the goods in, then assign a code and tell the customer.","* Zurück":"* Back","Neuen Code eingeben":"Enter new code","4 Ziffern · wird dem Kunden mitgeteilt":"4 digits · to be given to the customer","Bitte genau 4 Ziffern eingeben":"Please enter exactly 4 digits","Abholfach %d ist bereit":"Pickup slot %d is ready","Code notieren und dem Kunden geben":"Note the code and give it to the customer","Der Code steht auch im Webif":"The code is also shown in the web interface","Zufällig":"Random","Eingeben":"Enter","Fertig":"Done","🔑 HANIMAT: Abholfach %d hat im Service-Menü einen neuen Code bekommen (im Webif unter Slot Config einsehbar).":"🔑 HANIMAT: Pickup slot %d got a new code in the service menu (see Slot Config in the web interface)."})HJSON";
static const char LANG_GEN_WEB_NL[] PROGMEM = R"HJSON({"Fach":"Vak","Geld einwerfen":"Geld inwerpen","Gesperrt":"Op slot","Leer":"Leeg","Max. Guthaben erreicht":"Max. tegoed bereikt","Abholung":"Afhalen","Bitte Betreiber informieren":"Meld dit aan beheerder","Relais-Fehler – Verkauf gesperrt, Relais-Test nicht möglich.":"Relaisfout – verkoop geblokkeerd, relaistest niet mogelijk.","ZAHLUNG":"BETALING","Bitte erneut versuchen.":"Probeer het opnieuw.","Anzeige":"Weergave","Zahlungs-Setup":"Betaalinstellingen","Netzwerk":"Netwerk","Sicherheit":"Beveiliging","Verkaufsstatistik":"Verkoopstatistiek","Einstellungen":"Instellingen","Abmelden":"Afmelden","Hell":"Licht","Dunkel":"Donker","Aktuelles Guthaben":"Huidig tegoed","Verfügbare Fächer":"Beschikbare vakken","System Laufzeit":"Systeem-looptijd","Freier Heap (Min:":"Vrij heap-geheugen (min:","KB, größter Block:":"KB, grootste blok:","Zähler zurücksetzen":"Teller resetten","Kassenstand (eingeworfenes Bargeld)":"Kassa (ingeworpen contant geld)","Einstellungs-Speicher (NVS) belegt":"Instellingengeheugen (NVS) gebruikt","Guthaben hinzufügen (Limit siehe Einstellungen, zählt nicht zum Kassenstand)":"Tegoed toevoegen (limiet zie instellingen, telt niet mee in de kassa)","Betrag":"Bedrag","Kasse geleert":"Kassa geleegd","Alle Auffüllen":"Alles bijvullen","Alle Fächer öffnen":"Alle vakken openen","Leere Fächer öffnen":"Lege vakken openen","Fach Status & Steuerung":"Vakstatus & bediening","Lade Daten...":"Gegevens laden...","Lade Fächer...":"Vakken laden...","Bereit":"Klaar","Abholfach":"Afhaalvak","Geldfach":"Geldvak","Geldfach – kein Verkauf":"Geldvak – geen verkoop","Sperren/Entsperren":"Blokkeren/deblokkeren","Relais Test":"Relaistest","Auffüllen":"Bijvullen","Öffnen":"Openen","Passwort":"Wachtwoord","Geldfach öffnen – Admin-Passwort zur Bestätigung":"Geldvak openen – bevestigen met beheerderswachtwoord","Geldfach jetzt öffnen?":"Geldvak nu openen?","Slot Konfiguration":"Vakconfiguratie","Anzahl aktiver Fächer":"Aantal actieve vakken","Anzahl Speichern":"Aantal opslaan","Geldfach (Fachnummer, 0 = keins)":"Geldvak (vaknummer, 0 = geen)","Geldfach Speichern":"Geldvak opslaan","Preise & Abholfächer":"Prijzen & afhaalvakken","Gleicher Preis für alle":"Zelfde prijs voor alle","Alle übernehmen":"Op alle toepassen","Abholfach (PIN-Code statt Preis)":"Afhaalvak (PIN-code i.p.v. prijs)","Alle Änderungen Speichern":"Alle wijzigingen opslaan","Display Texte":"Displayteksten","Slogan (Zeile 1)":"Slogan (regel 1)","Footer (Zeile 2)":"Voettekst (regel 2)","Heller Modus (weißer Hintergrund auf dem Display, sonst dunkel)":"Lichte modus (witte achtergrond op het display, anders donker)","Töne aktiv (Summer für Tasten, Münzen, Kauf-Melodie)":"Geluid aan (zoemer voor toetsen, munten, aankoopmelodie)","Sprache (Display & Web-Interface)":"Taal (display & webinterface)","Texte & Design übernehmen":"Teksten & ontwerp toepassen","Guthaben":"Tegoed","Sekunden":"seconden","Minuten":"minuten","Einstellungen Speichern":"Instellingen opslaan","Einstellungen speichern":"Instellingen opslaan","Speichern":"Opslaan","Benachrichtigungen":"Meldingen","Verkauf":"Verkoop","Fast leer":"Bijna leeg","Fach leer":"Vak leeg","Test-Nachricht Senden":"Testbericht verzenden","Koppeln":"Koppelen","Reader prüfen":"Lezer controleren","IP-Adresse":"IP-adres","Statische IP":"Statisch IP","Speichern & Neustart":"Opslaan & herstarten","WLAN wechseln":"Wifi wijzigen","Verbinden & Neustart":"Verbinden & herstarten","Neues Admin Passwort":"Nieuw beheerderswachtwoord","Passwort ändern":"Wachtwoord wijzigen","Version prüfen":"Versie controleren","Alles aktualisieren":"Alles bijwerken","Datei Upload":"Bestand uploaden","Gesamtumsatz":"Totale omzet","Verkäufe gesamt":"Totaal verkopen","Bar (letzte 50)":"Contant (laatste 50)","Karte (letzte 50)":"Kaart (laatste 50)","Kassenstand":"Kassa","Statistik löschen":"Statistiek wissen","Letzte Verkäufe":"Laatste verkopen","Zeit":"Tijd","Preis":"Prijs","Zahlung":"Betaling","Noch keine Verkäufe":"Nog geen verkopen","Bar":"Contant","Karte":"Kaart","Bar + Karte":"Contant + kaart","Wirklich Guthaben aufladen?":"Echt tegoed toevoegen?","Kassenstand auf 0 setzen?":"Kassa op 0 zetten?","Summe aller eingeworfenen Münzen und Scheine seit dem letzten „Kasse geleert“. Kartenzahlungen und manuell aufgeladenes Guthaben zählen nicht.":"Som van alle ingeworpen munten en biljetten sinds de laatste „Kassa geleegd”. Kaartbetalingen en handmatig toegevoegd tegoed tellen niet mee.","Kassenstand wirklich auf 0 setzen?":"Kassa echt op 0 zetten?","Gespeichert.":"Opgeslagen.","Gespeichert – diese Felder waren leer oder ungültig und wurden NICHT übernommen: %1":"Opgeslagen – deze velden waren leeg of ongeldig en zijn NIET overgenomen: %1","Einstellungen waren nicht vollständig geladen – es wurde NICHTS gespeichert. Bitte Seite neu laden.":"Instellingen waren niet volledig geladen – er is NIETS opgeslagen. Laad de pagina opnieuw.","Nicht angemeldet - bitte neu einloggen.":"Niet aangemeld – log opnieuw in.","Keine Verbindung zum Automaten.":"Geen verbinding met de automaat.","Ungültiges Fach.":"Ongeldig vak.","Kauf/Zahlung läuft gerade – bitte kurz warten.":"Er loopt een aankoop/betaling – even wachten.","Ausgabe läuft gerade – bitte warten.":"Uitgifte bezig – even wachten.","Passwort zu kurz (mindestens 4 Zeichen).":"Wachtwoord te kort (minimaal 4 tekens).","FEHLER: Passwort konnte nicht gespeichert werden (NVS-Speicher voll).":"FOUT: wachtwoord kon niet worden opgeslagen (instellingengeheugen vol).","Passwort geändert.":"Wachtwoord gewijzigd.","Absturzzähler zurückgesetzt.":"Crashteller gereset.","Statistik zurückgesetzt.":"Statistiek gereset.","Kassenstand zurückgesetzt.":"Kassa gereset.","Ungültiger Betrag (höchstens %1 € pro Vorgang).":"Ongeldig bedrag (maximaal € %1 per keer).","Guthaben angepasst.":"Tegoed aangepast.","Guthaben zurückgesetzt.":"Tegoed gereset.","Das Geldfach kann nicht aufgefüllt werden.":"Het geldvak kan niet worden bijgevuld.","Fach %1 ist ein Abholfach – bitte in der Slot-Konfiguration einen neuen Code setzen.":"Vak %1 is een afhaalvak – stel in de vakconfiguratie een nieuwe code in.","Fach %1 ist gesperrt.":"Vak %1 is geblokkeerd.","Fach %1 aufgefüllt.":"Vak %1 bijgevuld.","Alle Fächer aufgefüllt.":"Alle vakken bijgevuld.","Das Geldfach kann nicht gesperrt werden.":"Het geldvak kan niet worden geblokkeerd.","Fach %1 gesperrt.":"Vak %1 geblokkeerd.","Fach %1 entsperrt.":"Vak %1 gedeblokkeerd.","FEHLER: Fächer konnten nicht gespeichert werden (NVS-Speicher voll).":"FOUT: vakken konden niet worden opgeslagen (instellingengeheugen vol).","Ungültige Anzahl Fächer (1–%1).":"Ongeldig aantal vakken (1–%1).","Anzahl Fächer unverändert.":"Aantal vakken ongewijzigd.","FEHLER: Fächer-Anzahl konnte nicht gespeichert werden (NVS-Speicher voll). Bitte Werksreset durchführen (Reset-Knopf 2 s halten, dann 2 und #).":"FOUT: aantal vakken kon niet worden opgeslagen (instellingengeheugen vol). Voer een fabrieksreset uit (resetknop 2 s ingedrukt houden, dan 2 en #).","Anzahl Fächer aktualisiert.":"Aantal vakken bijgewerkt.","Geldfach: nur über „Geldfach öffnen“ mit Passwort.":"Geldvak: alleen via „Geldvak openen” met wachtwoord.","Relais-Fehler – Fach %1 wurde nicht geöffnet.":"Relaisfout – vak %1 is niet geopend.","Relais Fach %1 ausgelöst.":"Relais van vak %1 geactiveerd.","Keine Fächer vorhanden.":"Geen vakken aanwezig.","Alle Fächer werden nacheinander geöffnet.":"Alle vakken worden na elkaar geopend.","Keine leeren Fächer vorhanden.":"Geen lege vakken aanwezig.","Leere Fächer werden nacheinander geöffnet.":"Lege vakken worden na elkaar geopend.","Ungültige Fachnummer (0–%1, 0 = kein Geldfach).":"Ongeldig vaknummer (0–%1, 0 = geen geldvak).","FEHLER: Geldfach konnte nicht gespeichert werden (NVS-Speicher voll).":"FOUT: geldvak kon niet worden opgeslagen (instellingengeheugen vol).","Kein Geldfach konfiguriert.":"Geen geldvak ingesteld.","Bitte zuerst das Standard-Passwort ändern (Sicherheit) – vorher bleibt das Geldfach zu.":"Wijzig eerst het standaardwachtwoord (beveiliging) – tot die tijd blijft het geldvak dicht.","Zu viele Fehlversuche – bitte später erneut versuchen.":"Te veel mislukte pogingen – probeer het later opnieuw.","Zu viele Fehlversuche – Sitzung beendet, Login 5 Minuten gesperrt.":"Te veel mislukte pogingen – sessie beëindigd, inloggen 5 minuten geblokkeerd.","Falsches Passwort – Geldfach bleibt zu.":"Verkeerd wachtwoord – geldvak blijft dicht.","Automat ist gerade beschäftigt – bitte kurz warten.":"De automaat is bezig – even wachten.","Relais-Fehler – Geldfach wurde nicht geöffnet.":"Relaisfout – geldvak is niet geopend.","Geldfach geöffnet.":"Geldvak geopend.","Telegram ist nicht aktiviert oder nicht vollständig eingerichtet.":"Telegram is niet ingeschakeld of niet volledig ingesteld.","Testnachricht wird gesendet – bitte Telegram-Chat prüfen.":"Testbericht wordt verzonden – controleer je Telegram-chat.","NICHT gespeichert – ungültige oder doppelt vergebene Impulszahl bei: %1":"NIET opgeslagen – ongeldig of dubbel toegewezen aantal pulsen bij: %1","SSID darf nicht leer sein.":"SSID mag niet leeg zijn.","WLAN wird gewechselt zu „%1“. Der Automat startet neu. Ist das Netz nicht erreichbar, öffnet er den Setup-Hotspot HANIMAT-Setup.":"Wifi wordt gewijzigd naar „%1”. De automaat herstart. Is het netwerk niet bereikbaar, dan opent hij de setup-hotspot HANIMAT-Setup.","Netzwerkeinstellungen gespeichert. Der Automat startet neu.":"Netwerkinstellingen opgeslagen. De automaat herstart.","Kartenzahlung läuft gerade – bitte warten.":"Er loopt een kaartbetaling – even wachten.","Kopplung fehlgeschlagen – bitte Code prüfen.":"Koppelen mislukt – controleer de code.","Terminal gekoppelt. Reader-ID: %1":"Terminal gekoppeld. Reader-ID: %1","Terminal entkoppelt.":"Terminal ontkoppeld.","Terminal lokal entfernt (SumUp-API hat nicht geantwortet).":"Terminal lokaal verwijderd (SumUp-API reageerde niet).","Terminal OK – Reader ist online, Akku %1 %.":"Terminal OK – reader is online, accu %1 %.","Terminal OK – Reader %1 ist online.":"Terminal OK – reader %1 is online.","Terminal gekoppelt, aber offline – bitte einschalten und Netz prüfen. Reader-ID: %1":"Terminal gekoppeld maar offline – zet het aan en controleer het netwerk. Reader-ID: %1","Terminal OK – Reader %1 ist aktiv.":"Terminal OK – reader %1 is actief.","Terminal nicht gefunden – bitte neu koppeln. Reader-ID war: %1":"Terminal niet gevonden – opnieuw koppelen. Reader-ID was: %1","WLAN verbunden":"Wifi verbonden","gehen verloren!":"gaan verloren!","nach dem Neustart.":"na de herstart.","Update gestartet":"Update gestart","Start fehlgeschlagen":"Start mislukt","Details im Log":"Details in het log","Schreibfehler":"Schrijffout","Partition fehlt":"Partitie ontbreekt","Erfolgreich!":"Gelukt!","⚠️ HANIMAT Absturz erkannt!\nGrund: %s\nAbsturzzähler gesamt: %d\nFirmware: %s":"⚠️ HANIMAT crash gedetecteerd!\nOorzaak: %s\nCrashteller totaal: %d\nFirmware: %s","⚠️ HANIMAT: Guthaben hat %s EUR überschritten (aktuell %s EUR).":"⚠️ HANIMAT: tegoed heeft %s EUR overschreden (nu %s EUR).","🍯 VERKAUF: Fach #%d wurde verkauft und ist jetzt leer.":"🍯 VERKOOP: vak #%d is verkocht en nu leeg.","📦 ABHOLUNG: Fach #%d wurde abgeholt und ist jetzt leer.":"📦 AFHALEN: vak #%d is afgehaald en nu leeg.","💳 HANIMAT: Kartenzahlung über %s EUR kam erst nach Abbruch/Timeout an und wurde als Guthaben gutgeschrieben.":"💳 HANIMAT: kaartbetaling van %s EUR kwam pas na annulering/time-out binnen en is als tegoed bijgeschreven.","✅ HANIMAT: Relais-Fehler behoben, alle Relais sind wieder aus.":"✅ HANIMAT: relaisfout opgelost, alle relais zijn weer uit.","🚨 HANIMAT: Ein Relais lässt sich nicht ausschalten (I2C-Fehler)! Verkauf ist gesperrt. Bitte Relais-Platine und Verkabelung prüfen.":"🚨 HANIMAT: een relais kan niet worden uitgeschakeld (I2C-fout)! Verkoop is geblokkeerd. Controleer de relaisprint en bedrading.","🚨 ALARM: Der HANIMAT ist komplett ausverkauft! Bitte auffüllen! 😭":"🚨 ALARM: de HANIMAT is helemaal uitverkocht! Graag bijvullen! 😭","⚠️ INFO: Der HANIMAT ist fast leer!\nVerfügbare Fächer: %d":"⚠️ INFO: de HANIMAT is bijna leeg!\nBeschikbare vakken: %d","⚠️ HANIMAT Heap-Warnung: Nur noch %u KB frei. Neustart empfohlen.":"⚠️ HANIMAT geheugenwaarschuwing: nog maar %u KB vrij. Herstart aanbevolen.","🚨 HANIMAT: Einstellungen können nicht gespeichert werden (NVS-Speicher voll)! Änderungen gehen beim Neustart verloren. Bitte Fächer-Anzahl prüfen, notfalls Werksreset.":"🚨 HANIMAT: instellingen kunnen niet worden opgeslagen (instellingengeheugen vol)! Wijzigingen gaan bij herstart verloren. Controleer het aantal vakken, eventueel fabrieksreset.","⚠️ HANIMAT: NVS-Speicher zu %d%% belegt. Bald können Einstellungen nicht mehr gespeichert werden.":"⚠️ HANIMAT: instellingengeheugen voor %d%% vol. Binnenkort kunnen instellingen niet meer worden opgeslagen.","🚨 HANIMAT Sicherheitswarnung!\nZu viele falsche Passwort-Eingaben (%s).\nZugriff von dieser Adresse vorübergehend gesperrt.\nFirmware: %s":"🚨 HANIMAT beveiligingswaarschuwing!\nTe veel verkeerde wachtwoordpogingen (%s).\nToegang vanaf dit adres tijdelijk geblokkeerd.\nFirmware: %s","💰 HANIMAT: Geldfach wurde über das Web-Interface geöffnet. Kassenstand: %s EUR.":"💰 HANIMAT: geldvak is via de webinterface geopend. Kassa: %s EUR.","👋 Hallo vom HANIMAT! Dies ist eine Testnachricht. Version: %s":"👋 Hallo van de HANIMAT! Dit is een testbericht. Versie: %s","🔄 HANIMAT Update gestartet:%s":"🔄 HANIMAT update gestart:%s","✅ HANIMAT Update OK:%s":"✅ HANIMAT update OK:%s","❌ HANIMAT Firmware-Fehler: %s":"❌ HANIMAT firmwarefout: %s","❌ HANIMAT WebIF-Fehler: %s":"❌ HANIMAT WebIF-fout: %s","FEHLER: Einstellungen konnten nicht gespeichert werden (NVS-Speicher voll).":"FOUT: instellingen konden niet worden opgeslagen (instellingengeheugen vol).","Gutschrift":"Tegoedbon","Gutschrift (letzte 50)":"Tegoedbon (laatste 50)","Verkäufe, die (teilweise) mit manuell aufgeladenem Guthaben bezahlt wurden":"Verkopen die (deels) met handmatig toegevoegd tegoed zijn betaald","Fach %1":"Vak %1","Fach #%1":"Vak #%1","Erweiterung %1":"Uitbreiding %1","Fächer %1":"Vakken %1","%1 Fächer":"%1 vakken","(%1 Einträge)":"(%1 regels)","%1 Speicherfehler seit Neustart – Änderungen gehen verloren!":"%1 opslagfouten sinds herstart – wijzigingen gaan verloren!","Antwort vom Automaten nicht lesbar (HTTP %1).":"Antwoord van de automaat niet leesbaar (HTTP %1).","Verbinde zu hanimat.at...":"Verbinden met hanimat.at...","Update verfügbar!":"Update beschikbaar!","Alles aktuell.":"Alles is actueel.","Fehler:":"Fout:","Update läuft... Gerät startet neu. Bitte warten.":"Update bezig... het apparaat herstart. Even geduld.","Fehler beim Laden.":"Fout bij het laden.","Alles aktuell. Kein Update notwendig.":"Alles is actueel. Geen update nodig.","Absturz / Neustart":"Crash / herstart","Alle Verkaufsstatistiken wirklich löschen?":"Alle verkoopstatistieken echt wissen?","Als Abholfach definieren":"Als afhaalvak instellen","Ausgabe & Bedienung":"Uitgifte & bediening","Automatischer Guthaben-Reset":"Automatische tegoedreset","Benachrichtigung bei unerwartetem Neustart":"Melding bij onverwachte herstart","Benachrichtigung bei zu vielen fehlerhaften Login-Versuchen":"Melding bij te veel mislukte inlogpogingen","Bot-Zugangsdaten":"Bot-gegevens","Brute-Force Angriff":"Brute-force-aanval","Code (8-stellig)":"Code (8 cijfers)","DNS-Server":"DNS-server","Den Token erhältst du vom @BotFather auf Telegram.":"Het token krijg je van @BotFather op Telegram.","Die numerische ID deines Chats. Mit @userinfobot herausfinden.":"Het numerieke ID van je chat. Vind het met @userinfobot.","Dieses Fach ist am Automaten nicht wählbar und öffnet sich nur hier im Web-Interface (Dashboard) nach Eingabe des Admin-Passworts.":"Dit vak is op de automaat niet te kiezen en opent alleen hier in de webinterface (dashboard) na invoer van het beheerderswachtwoord.","Display Ruhemodus":"Display-rustmodus","Entkoppeln (Reset)":"Ontkoppelen (reset)","Entprellzeit Scheineinwurf":"Ontdendertijd biljetten","Fachauswahl Timeout":"Time-out vakkeuze","Falls das Netz nicht erreichbar ist, wechselt er automatisch in den Setup-Modus":"Als het netwerk niet bereikbaar is, schakelt hij automatisch naar de setup-modus","Firmware Update":"Firmware-update","Firmware installiert:":"Firmware geïnstalleerd:","Firmware verfügbar:":"Firmware beschikbaar:","Guthaben-Schwelle überschritten":"Tegoeddrempel overschreden","IP-Konfiguration":"IP-configuratie","Inaktivität bis Reset":"Inactiviteit tot reset","Inaktivitäts-Reset":"Inactiviteitsreset","Letzter Neustart | Absturz:":"Laatste herstart | crash:","LittleFS (Web-Interface)":"LittleFS (webinterface)","Maximale Aufladung":"Maximale opwaardering","Maximales Guthaben":"Maximaal tegoed","Mein WLAN":"Mijn wifi","Meldung wenn ein Fach vollständig leer ist":"Melding als de automaat helemaal leeg is","Meldung, sobald das Guthaben den unten eingestellten Betrag überschreitet":"Melding zodra het tegoed het hieronder ingestelde bedrag overschrijdt","Mindestabstand zwischen zwei Impuls-Flanken des Scheinprüfers. Verhindert Doppelzählungen durch Prellen. Standardwert: 75 ms":"Minimale afstand tussen twee pulsflanken van de biljettenlezer. Voorkomt dubbeltellingen door denderen. Standaard: 75 ms","Münzakzeptor":"Muntacceptor","Münzeinwurf Verzögerung":"Vertraging muntinworp","Münzprüfer":"Muntproever","Münzprüfer — Münze → Pulse":"Muntproever — munt → pulsen","Nach dem Speichern startet der Automat neu.":"Na het opslaan herstart de automaat.","Nach dem Speichern verbindet sich der Automat mit dem neuen Netz und startet neu.":"Na het opslaan verbindt de automaat met het nieuwe netwerk en herstart.","Nach dieser Inaktivitätsdauer kehrt das Display automatisch zum Startbildschirm zurück. Standardwert: 20000 ms":"Na deze inactiviteitsduur keert het display automatisch terug naar het startscherm. Standaard: 20000 ms","Nach dieser Zeit ohne Aktivität im Web-Interface wird die Anmeldung automatisch beendet. Standardwert: 600 s":"Na deze tijd zonder activiteit in de webinterface word je automatisch afgemeld. Standaard: 600 s","Nach so vielen Minuten ohne Nutzung wird ein vorhandenes Guthaben automatisch gelöscht (nur wenn oben aktiviert). Standardwert: 10 Minuten.":"Na zoveel minuten zonder gebruik wordt resterend tegoed automatisch gewist (alleen als hierboven ingeschakeld). Standaard: 10 minuten.","Nachricht bei jedem erfolgreichen Kauf":"Bericht bij elke geslaagde aankoop","Obergrenze für \"Guthaben hinzufügen\" pro einzelnem Vorgang. Standardwert: 50 €.":"Bovengrens voor \"Tegoed toevoegen\" per keer. Standaard: € 50.","Online Update":"Online-update","Pairing":"Koppelen","Pulse-Anzahl je Münze. 0 = nicht aktiv.":"Aantal pulsen per munt. 0 = niet actief.","Pulse-Anzahl je Schein. 0 = nicht aktiv.":"Aantal pulsen per biljet. 0 = niet actief.","Relais Ausgabezeit":"Uitgiftetijd relais","Reset €":"Reset €","Reset-Uhrzeit":"Resettijd","SSID (Netzwerkname)":"SSID (netwerknaam)","Scheinakzeptor":"Biljettenacceptor","Scheingruppen Timeout":"Time-out pulsgroep biljet","Scheinprüfer":"Biljettenlezer","Scheinprüfer — Schein → Pulse":"Biljettenlezer — biljet → pulsen","Schwellwert (Stück)":"Drempel (aantal)","Schwellwert (€)":"Drempel (€)","Sendet alle 60 Minuten einen anonymen Heartbeat an hanimat.at. Wird für Systemüberwachung genutzt.":"Stuurt elke 60 minuten een anonieme heartbeat naar hanimat.at. Wordt gebruikt voor systeembewaking.","Sendet eine Test-Nachricht an die oben eingetragene Chat ID.":"Stuurt een testbericht naar het hierboven ingevulde chat-ID.","Setup-Anleitung":"Installatiehandleiding","Setzt das Bar-Guthaben täglich zur gewählten Uhrzeit automatisch auf 0 zurück. Läuft gerade ein Kauf, wird der Reset bis danach verschoben.":"Zet het tegoed dagelijks op het gekozen tijdstip automatisch op 0. Loopt er een aankoop, dan wacht de reset tot die klaar is.","Setzt vorhandenes Guthaben zurück, wenn der Automat eine Weile nicht benutzt wurde (ein Tastendruck zählt bereits als Nutzung). Funktioniert unabhängig von der Uhrzeit/NTP.":"Zet resterend tegoed terug als de automaat een tijdje niet is gebruikt (een toetsdruk telt al als gebruik). Werkt onafhankelijk van de klok/NTP.","Sicherheitsnetz: Münzen, Scheine und manuelle Gutschriften können das Guthaben nie über diesen Wert heben. Bezahlte Kartenzahlungen werden nie gekappt. Muss mindestens so hoch sein wie der höchste Fachpreis. Standardwert: 100 €.":"Vangnet: munten, biljetten en handmatige tegoeden kunnen het tegoed nooit boven deze waarde brengen. Betaalde kaartbetalingen worden nooit afgetopt. Moet minstens zo hoog zijn als de hoogste vakprijs. Standaard: € 100.","Sitzungs Timeout":"Sessie-time-out","Slot Config":"Vakconfiguratie","Status-Ping aktiviert":"Status-ping ingeschakeld","Status: Warte auf Prüfung...":"Status: wachten op controle...","Subnetzmaske":"Subnetmasker","SumUp Aktiviert":"SumUp ingeschakeld","SumUp Terminal":"SumUp-terminal","System Logs":"Systeemlogs","Tastatureingabe Timeout":"Time-out toetsinvoer","Telegram Integration Aktivieren":"Telegram-integratie inschakelen","Timeout (s)":"Time-out (s)","Uhrzeit, zu der das Guthaben täglich automatisch auf 0 gesetzt wird (nur wenn oben aktiviert).":"Tijdstip waarop het tegoed dagelijks automatisch op 0 wordt gezet (alleen als hierboven ingeschakeld).","Upload & Flash":"Uploaden & flashen","WLAN wirklich wechseln? Das Gerät startet neu.":"Wifi echt wijzigen? Het apparaat herstart.","Warnung wenn die Restmenge den Schwellwert erreicht":"Waarschuwing als de restvoorraad de drempel bereikt","Wartezeit auf eine zweite Ziffer nach dem ersten Tastendruck. Standardwert: 3000 ms":"Wachttijd op een tweede cijfer na de eerste toetsdruk. Standaard: 3000 ms","Wartezeit nach dem Einwurf einer Münze, bevor die Impulse ausgewertet werden. Bei Rauschproblemen oder Fehlzählungen erhöhen. Standardwert: 150 ms":"Wachttijd na het inwerpen van een munt voordat de pulsen worden verwerkt. Verhogen bij storingen of telfouten. Standaard: 150 ms","Wartezeit nach dem letzten Impuls eines Scheins, bis der Gesamtwert verarbeitet wird. Muss größer sein als die Lücke zwischen den Impulsen eines Scheins. Standardwert: 1500 ms":"Wachttijd na de laatste puls van een biljet tot de waarde wordt verwerkt. Moet langer zijn dan de pauze tussen de pulsen van één biljet. Standaard: 1500 ms","Web-Interface":"Webinterface","WebIF installiert:":"WebIF geïnstalleerd:","WebIF verfügbar:":"WebIF beschikbaar:","Wie lange das Ausgabe-Relais aktiviert bleibt (= Motorlaufzeit). Zu kurz → Produkt wird nicht ausgegeben. Standardwert: 5000 ms":"Hoe lang het uitgifterelais aan blijft (= motorlooptijd). Te kort → product wordt niet uitgegeven. Standaard: 5000 ms","Wie lange ein gewähltes Fach aktiv bleibt, ohne dass der Kauf bestätigt wird. Standardwert: 10000 ms":"Hoe lang een gekozen vak actief blijft zonder dat de aankoop wordt bevestigd. Standaard: 10000 ms","Zahlungskanäle":"Betaalkanalen","max. 50 Einträge":"max. 50 regels","· Passwort:":"· Wachtwoord:","ⓘ Pulse = 0 bedeutet: diese Münze wird nicht akzeptiert.":"ⓘ Pulsen = 0 betekent: deze munt wordt niet geaccepteerd.","ⓘ Pulse = 0 bedeutet: dieser Schein wird nicht akzeptiert.":"ⓘ Pulsen = 0 betekent: dit biljet wordt niet geaccepteerd.","Bitte warten (max. 30 s)":"Even geduld (max. 30 s)","Passwort falsch?":"Wachtwoord onjuist?","Netz nicht gefunden":"Netwerk niet gevonden","Keine IP vom Router":"Geen IP van router","Router antwortet nicht":"Router reageert niet","Fehlercode %d":"Foutcode %d","🚨 HANIMAT Sicherheitswarnung!\nAbholfach #%d: %d falsche Codes eingegeben.\nCode-Eingabe für %d Minuten gesperrt.":"🚨 HANIMAT beveiligingswaarschuwing!\nAfhaalvak #%d: %d verkeerde codes ingevoerd.\nCode-invoer %d minuten geblokkeerd.","Max. Guthaben NICHT übernommen – es muss mindestens so hoch sein wie der höchste Fachpreis (%1 €). Die übrigen Einstellungen wurden gespeichert.":"Max. tegoed NIET overgenomen – het moet minstens zo hoog zijn als de hoogste vakprijs (%1 €). De overige instellingen zijn opgeslagen.","Preis NICHT übernommen für Fach %1 – höher als das max. Guthaben (Einstellungen → Maximales Guthaben). Die übrigen Änderungen wurden gespeichert.":"Prijs NIET overgenomen voor vak %1 – hoger dan het max. tegoed (Instellingen → Maximaal tegoed). De overige wijzigingen zijn opgeslagen.","Anfrage abgelehnt (Sicherheitsprüfung). Bitte die Seite neu laden und erneut versuchen.":"Verzoek geweigerd (veiligheidscontrole). Laad de pagina opnieuw en probeer het nog eens.","Zu viele Fehlversuche – Sitzung beendet, Login %1 Minuten gesperrt.":"Te veel mislukte pogingen – sessie beëindigd, inloggen %1 minuten geblokkeerd.","Aktuelles Passwort falsch – Passwort wurde nicht geändert.":"Huidig wachtwoord onjuist – wachtwoord is niet gewijzigd.","Ungültige IP-Adresse: %1":"Ongeldig IP-adres: %1","Ungültige Subnetzmaske: %1 (z.B. 255.255.255.0)":"Ongeldig subnetmasker: %1 (bijv. 255.255.255.0)","Ungültiges Gateway: %1":"Ongeldige gateway: %1","Ungültiger DNS-Server: %1":"Ongeldige DNS-server: %1","Gateway %1 liegt nicht im Netz der IP-Adresse – bitte IP, Gateway und Subnetzmaske prüfen.":"Gateway %1 ligt niet in het netwerk van het IP-adres – controleer IP, gateway en subnetmasker.","Service-Menü am Automaten ist offen – Update bitte später starten.":"Het servicemenu is geopend op de automaat – start de update later.","Es läuft bereits ein Update.":"Er loopt al een update.","Ausgabe oder Relais-Test läuft gerade – Update bitte später starten.":"Uitgifte of relaistest bezig – start de update later.","Kartenzahlung läuft bzw. wird noch geprüft – Update bitte später starten.":"Kaartbetaling bezig of wordt nog gecontroleerd – start de update later.","Datei zu groß – das ist keine passende Datei für diesen Automaten.":"Bestand te groot – dit is geen geschikt bestand voor deze automaat.","Firmware-Update fehlgeschlagen (%1) – siehe Log.":"Firmware-update mislukt (%1) – zie log.","Keine gültige Firmware-Datei – für das Web-Interface bitte „LittleFS (Web-Interface)“ wählen.":"Geen geldig firmwarebestand – kies voor de webinterface „LittleFS (webinterface)“.","Firmware-Update erfolgreich – der Automat startet neu.":"Firmware-update geslaagd – de automaat start opnieuw op.","Das ist eine Firmware-Datei – bitte oben „Firmware“ wählen. Es wurde nichts verändert.":"Dit is een firmwarebestand – kies hierboven „Firmware“. Er is niets gewijzigd.","Keine gültige WebIF-Datei (LittleFS-Image) – es wurde nichts verändert.":"Geen geldig webinterface-bestand (LittleFS-image) – er is niets gewijzigd.","WebIF-Update fehlgeschlagen (%1) – siehe Log.":"Webinterface-update mislukt (%1) – zie log.","WebIF-Update erfolgreich – der Automat startet neu.":"Webinterface-update geslaagd – de automaat start opnieuw op.","Keine Datei empfangen.":"Geen bestand ontvangen.","Sicherheitshinweis: Das Admin-Passwort ist noch das Standard-Passwort. Bitte jetzt ändern – sonst kann sich jeder im WLAN anmelden.":"Veiligheidsmelding: het beheerderswachtwoord is nog het standaardwachtwoord. Wijzig het nu – anders kan iedereen in het wifi-netwerk inloggen.","Aktuelles Passwort":"Huidig wachtwoord","Gespeicherte Zugangsdaten werden nur verdeckt angezeigt. Feld leer lassen = unverändert, „-“ eingeben = löschen.":"Opgeslagen toegangsgegevens worden alleen verborgen getoond. Veld leeg laten = ongewijzigd, „-“ invoeren = verwijderen.","Pause":"Pauze","Weiter":"Hervatten","Kopieren":"Kopiëren","Log in die Zwischenablage kopiert.":"Log naar het klembord gekopieerd.","Kopieren nicht möglich – bitte Text markieren und Strg+C drücken.":"Kopiëren niet mogelijk – selecteer de tekst en druk op Ctrl+C.","Upload läuft... %1 %":"Uploaden... %1 %","Verbindung unterbrochen – startet der Automat gerade neu, bitte in ca. 20 Sekunden die Seite neu laden.":"Verbinding onderbroken – als de automaat opnieuw opstart, laad de pagina dan over ca. 20 seconden opnieuw.","(unbekannt)":"(onbekend)","Hinweis: Bei einem WebIF-Update werden Verkaufs- und Ereignis-Log gesichert. Reicht der Speicher nicht oder fällt dabei der Strom aus, gehen sie verloren.":"Let op: bij een WebIF-update worden het verkooplogboek en het gebeurtenislogboek bewaard. Is er te weinig geheugen of valt tijdens de update de stroom uit, dan gaan ze verloren.","SumUp gerade beschäftigt, bitte gleich erneut versuchen.":"SumUp is nu bezet, probeer het zo meteen opnieuw.","⚠️ HANIMAT Absturzschleife: %d weitere Abstürze kurz hintereinander.\nLetzter Grund: %s\nLäuft jetzt seit 10 min stabil.\nFirmware: %s":"⚠️ HANIMAT crashlus: nog %d crashes kort na elkaar.\nLaatste oorzaak: %s\nDraait nu 10 min stabiel.\nFirmware: %s","Guthaben %s":"Tegoed %s","Fach %d":"Vak %d","oder Fach 1–%d wählen":"of kies vak 1–%d","Fach wählen":"Vak kiezen","Zweite Ziffer oder # drücken":"Tweede cijfer of druk op #","Nächste Ziffer oder # drücken":"Volgend cijfer of druk op #","Dieses Fach ist gerade nicht verfügbar.":"Dit vak is momenteel niet beschikbaar.","Leider leer":"Helaas leeg","Bitte ein anderes Fach wählen.":"Kies een ander vak.","Dein Guthaben bleibt erhalten.":"Je tegoed blijft bewaard.","Anderes Fach":"Ander vak","Abholfach %d":"Afhaalvak %d","bezahlt":"betaald","Für dich reserviert.":"Voor jou gereserveerd.","Mit # den Abholcode eingeben.":"Druk op # en voer je afhaalcode in.","Code eingeben":"Code invoeren","%d-stelliger Code vom Betreiber":"Code van %d cijfers van de beheerder","Guthaben reicht – mit # kaufen":"Genoeg tegoed – druk op # om te kopen","Es fehlen noch":"Nog te betalen","%s von %s eingeworfen":"%s van %s ingeworpen","Scheine gesperrt – bitte Münzen einwerfen":"Biljetten geblokkeerd – werp munten in","Jetzt Fach wählen und kaufen":"Kies nu een vak en koop","Vielen Dank!":"Hartelijk dank!","Bitte Produkt aus Fach %d entnehmen":"Neem je product uit vak %d","%s bezahlt":"%s betaald","Hinweis":"Melding","Jetzt kaufen":"Nu kopen","Kaufen":"Kopen","Zurück":"Terug","Bestätigen":"Bevestigen","Löschen":"Wissen","Abbrechen":"Annuleren","Fach %s":"Vak %s","Ungültige Fachnummer":"Ongeldig vaknummer","Bitte Fach 1–%d wählen.":"Kies vak 1–%d.","Es fehlen noch %s":"Nog %s te betalen","Bitte Geld einwerfen.":"Werp geld in.","Kein Fach gewählt":"Geen vak gekozen","Bitte zuerst ein Fach wählen.":"Kies eerst een vak.","Code falsch":"Verkeerde code","Code gesperrt":"Code geblokkeerd","Zu viele falsche Versuche.":"Te veel foute pogingen.","Wieder möglich in %d Minuten.":"Weer mogelijk over %d minuten.","Wieder möglich in 1 Minute.":"Weer mogelijk over 1 minuut.","Automat":"Automaat","Störung":"Storing","Gerade außer Betrieb.":"Momenteel buiten gebruik.","Bitte später erneut versuchen.":"Probeer het later opnieuw.","Guthaben %s bleibt gespeichert":"Tegoed %s blijft bewaard","Betrag zu klein":"Bedrag te klein","Kartenzahlung erst ab %s":"Kaartbetaling vanaf %s","Kartenzahlung":"Kaartbetaling","Zu zahlen: %s":"Te betalen: %s","Karte oder Handy ans Terminal halten":"Houd kaart of telefoon bij de terminal","Gerade nicht möglich":"Nu niet mogelijk","Bitte mit Münzen oder Scheinen bezahlen.":"Betaal met munten of biljetten.","Bezahlt":"Betaald","Betrag wurde als Guthaben gutgeschrieben.":"Bedrag is als tegoed bijgeschreven.","Abgebrochen":"Geannuleerd","Zeit abgelaufen":"Tijd verlopen","Zahlung erhalten":"Betaling ontvangen","Guthaben: %s":"Tegoed: %s","%d,%02d €":"%d,%02d €","startet …":"start op …","Ersteinrichtung":"Eerste installatie","Mit Handy verbinden":"Verbind met je telefoon","WLAN  %s":"Wifi  %s","Passwort  %s":"Wachtwoord  %s","Danach öffnet sich die Einrichtung.":"Daarna opent de installatie.","Oder Browser: %s":"Of browser: %s","IP  %s":"IP  %s","Offline-Modus":"Offlinemodus","Eigener Hotspot aktiv":"Eigen hotspot actief","Webif  %s":"Webif  %s","Verkauf mit Bargeld läuft normal.":"Verkoop met contant geld werkt normaal.","Schalter umlegen für normalen Betrieb":"Zet de schakelaar om voor normaal gebruik","Info":"Info","Firmware  %s":"Firmware  %s","http://%s.local":"http://%s.local","Verbinde mit WLAN …":"Verbinden met wifi …","WLAN „%s“":"Wifi \"%s\"","Verbindung fehlgeschlagen":"Verbinding mislukt","Nur 2,4 GHz möglich":"Alleen 2,4 GHz mogelijk","Setup-Hotspot startet erneut …":"Setup-hotspot start opnieuw …","Zurücksetzen":"Resetten","WLAN zurücksetzen":"Wifi resetten","Einstellungen bleiben":"Instellingen blijven","Werkseinstellungen":"Fabrieksinstellingen","Alles wird gelöscht":"Alles wordt gewist","WLAN zurücksetzen?":"Wifi resetten?","Alle Einstellungen bleiben erhalten.":"Alle instellingen blijven bewaard.","Werkseinstellungen?":"Fabrieksinstellingen?","Alle Einstellungen gehen verloren!":"Alle instellingen gaan verloren!","WLAN wird zurückgesetzt …":"Wifi wordt gereset …","Setup-Hotspot startet":"Setup-hotspot start","Werksreset läuft …":"Fabrieksreset bezig …","System-Update":"Systeemupdate","Verbinde …":"Verbinden …","Firmware wird geladen":"Firmware laden","Webif wird geladen":"Webif laden","Update-Fehler":"Updatefout","Update erfolgreich":"Update geslaagd","Neustart …":"Herstarten …","Bitte nicht ausschalten":"Niet uitschakelen","Update fehlgeschlagen":"Update mislukt","Update fertig":"Update klaar","Automat startet neu …":"Automaat herstart …","Abschluss fehlgeschlagen":"Afronden mislukt","Webif-Update":"Webif-update","Webif-Fehler":"Webif-fout","Löschen fehlgeschlagen":"Wissen mislukt","WLAN":"Wifi","Schein %1 € ist größer als das max. Guthaben %2 € – Schein deaktivieren oder Guthaben erhöhen.":"Biljet %1 € is groter dan het max. tegoed %2 € – biljet uitschakelen of tegoed verhogen.","Ausgabe läuft gerade – bitte gleich erneut versuchen.":"Uitgifte bezig – probeer het zo meteen opnieuw.","Ungültiger Netzwerkname „%1“ – erlaubt sind 1–32 Zeichen: a–z, 0–9 und „-“ (nicht am Anfang oder Ende).":"Ongeldige netwerknaam „%1“ – toegestaan zijn 1–32 tekens: a–z, 0–9 en „-“ (niet aan het begin of einde).","Netzwerkname unverändert.":"Netwerknaam ongewijzigd.","Netzwerkname gespeichert. Der Automat startet neu und ist danach unter http://%1.local erreichbar.":"Netwerknaam opgeslagen. De automaat start opnieuw en is daarna bereikbaar via http://%1.local.","Webif-Adresse":"Webif-adres","Webif-Adresse | IP:":"Webif-adres | IP:","Netzwerkname":"Netwerknaam","Name im Netz (Adresse http://name.local)":"Naam in het netwerk (adres http://naam.local)","Bei mehreren Automaten im selben Netz unterschiedlich wählen, z. B. hanimat-hofladen.":"Kies bij meerdere automaten in hetzelfde netwerk verschillende namen, bijv. hanimat-boerderij.","Netzwerkname speichern? Das Gerät startet neu.":"Netwerknaam opslaan? Het apparaat start opnieuw.","Fernzugriff (WireGuard)":"Toegang op afstand (WireGuard)","Status:":"Status:","Aus":"Uit","Fernzugriff aktiviert":"Toegang op afstand ingeschakeld","Tunnel-IP":"Tunnel-IP","z. B. 10.8.0.2":"bijv. 10.8.0.2","Präfix":"Prefix","Server (Host)":"Server (host)","z. B. vpn.example.com":"bijv. vpn.example.com","Port":"Poort","Keepalive":"Keepalive","(s, 0 = aus)":"(s, 0 = uit)","Server-Public-Key":"Publieke sleutel server","Eigener privater Schlüssel":"Eigen privésleutel","Wird nur verdeckt angezeigt. Feld leer lassen = unverändert, „-“ eingeben = löschen.":"Wordt alleen verborgen getoond. Leeg laten = ongewijzigd, „-” invoeren = wissen.","Öffentlicher Schlüssel des Automaten":"Publieke sleutel van de automaat","noch kein Schlüssel":"nog geen sleutel","Eintrag für den Server":"Vermelding voor de server","Schlüsselpaar erzeugen":"Sleutelpaar genereren","Fernzugriff speichern? Das Gerät startet neu.":"Toegang op afstand opslaan? Het apparaat start opnieuw.","Neues Schlüsselpaar erzeugen? Der bisherige Schlüssel wird ersetzt – der Eintrag am Server muss danach angepasst werden.":"Nieuw sleutelpaar genereren? De huidige sleutel wordt vervangen – de vermelding op de server moet daarna worden aangepast.","Danach ist das Webif über %1 erreichbar. Auf dem Server muss Weiterleitung zwischen den Peers erlaubt sein.":"Daarna is de webinterface bereikbaar via %1. Op de server moet doorsturen tussen de peers toegestaan zijn.","Warte auf WLAN":"Wacht op wifi","Warte auf Uhrzeit":"Wacht op tijdsynchronisatie","Server wird gesucht":"Server wordt gezocht","Verbinde…":"Verbinden…","Verbunden":"Verbonden","Fehler":"Fout","seit %1":"sinds %1","In die Zwischenablage kopiert.":"Naar het klembord gekopieerd.","Ungültiges Präfix – erlaubt ist %1.":"Ongeldige prefix – toegestaan is %1.","Ungültiger Port – erlaubt ist %1.":"Ongeldige poort – toegestaan is %1.","Ungültiger Keepalive – erlaubt sind %1 Sekunden.":"Ongeldige keepalive – toegestaan zijn %1 seconden.","Ungültige Tunnel-IP: %1 (z. B. 10.8.0.2, nicht Netz- oder Broadcast-Adresse)":"Ongeldig tunnel-IP: %1 (bijv. 10.8.0.2, geen netwerk- of broadcastadres)","Ungültiger Server: %1 (DNS-Name oder IP, erlaubt sind A–Z, 0–9, „.“ und „-“)":"Ongeldige server: %1 (DNS-naam of IP, toegestaan zijn A–Z, 0–9, „.” en „-”)","Ungültiger Server-Public-Key – erwartet werden 44 Zeichen Base64 (32 Byte).":"Ongeldige publieke sleutel van de server – verwacht worden 44 Base64-tekens (32 bytes).","Ungültiger privater Schlüssel – erwartet werden 44 Zeichen Base64 (32 Byte).":"Ongeldige privésleutel – verwacht worden 44 Base64-tekens (32 bytes).","Kein privater Schlüssel gespeichert – bitte zuerst ein Schlüsselpaar erzeugen.":"Geen privésleutel opgeslagen – genereer eerst een sleutelpaar.","Fernzugriff unverändert.":"Toegang op afstand ongewijzigd.","Fernzugriff gespeichert. Der Automat startet neu.":"Toegang op afstand opgeslagen. De automaat start opnieuw.","Schlüssel konnte nicht erzeugt werden.":"Sleutel kon niet worden gegenereerd.","Neues Schlüsselpaar gespeichert. Öffentlichen Schlüssel beim Server eintragen – wirksam nach dem nächsten Neustart.":"Nieuw sleutelpaar opgeslagen. Publieke sleutel op de server invoeren – actief na de volgende herstart.","Tunnel konnte nicht gestartet werden.":"Tunnel kon niet worden gestart.","Server-Adresse nicht auflösbar, neuer Versuch läuft.":"Serveradres niet op te lossen, nieuwe poging loopt.","Tunnel-IP fehlt oder ist ungültig.":"Tunnel-IP ontbreekt of is ongeldig.","Server (Host) fehlt oder ist ungültig.":"Server (host) ontbreekt of is ongeldig.","Server-Public-Key fehlt oder ist ungültig.":"Publieke sleutel van de server ontbreekt of is ongeldig.","Eigener privater Schlüssel fehlt – bitte Schlüsselpaar erzeugen.":"Eigen privésleutel ontbreekt – genereer een sleutelpaar.","Service":"Service","Service · %s":"Service · %s","Service-PIN eingeben":"Service-pincode invoeren","4-stellige PIN aus dem Webif":"4-cijferige pincode uit de webinterface","PIN falsch – noch %d Versuche":"Pincode onjuist – nog %d pogingen","PIN gesperrt":"Pincode geblokkeerd","OK":"OK","%d bereit · %d leer · %d gesperrt":"%d klaar · %d leeg · %d geblokkeerd","Fach auffüllen":"Vak bijvullen","Alle leeren auffüllen":"Alle lege bijvullen","Fach öffnen":"Vak openen","Fach sperren / entsperren":"Vak blokkeren / vrijgeven","Geldfach öffnen":"Geldvak openen","%d Fächer":"%d vakken","1 Fach":"1 vak","Übersicht":"Overzicht","Beenden":"Afsluiten","Menü":"Menu","Fachnummer eingeben":"Vaknummer invoeren","Fach %d · Bereit":"Vak %d · Klaar","Fach %d · Leer":"Vak %d · Leeg","Fach %d · Gesperrt":"Vak %d · Geblokkeerd","Fach %d ist ein Abholfach – nur im Webif":"Vak %d is een afhaalvak – alleen via webinterface","Fach %d ist das Geldfach – nur im Webif":"Vak %d is het geldvak – alleen via webinterface","Ungültig – Fach 1–%d":"Ongeldig – vak 1–%d","Gesperrt – erst mit 5 entsperren":"Geblokkeerd – eerst met 5 vrijgeven","Fach %d aufgefüllt":"Vak %d bijgevuld","Leer → Bereit":"Leeg → Klaar","War schon bereit":"Was al klaar","Nächste Fachnummer eingeben":"Volgende vaknummer invoeren","Nächstes Fach":"Volgend vak","%d Fächer auffüllen?":"%d vakken bijvullen?","1 Fach auffüllen?":"1 vak bijvullen?","Fach %s sind leer und werden als aufgefüllt markiert.":"Vakken %s zijn leeg en worden als bijgevuld gemarkeerd.","Fach %s ist leer und wird als aufgefüllt markiert.":"Vak %s is leeg en wordt als bijgevuld gemarkeerd.","Ja, auffüllen":"Ja, bijvullen","Nein":"Nee","Keine leeren Fächer":"Geen lege vakken","Alle Fächer sind bereit oder gesperrt.":"Alle vakken zijn klaar of geblokkeerd.","%d Fächer aufgefüllt":"%d vakken bijgevuld","Fach wird geöffnet …":"Vak wordt geopend …","Status bleibt unverändert":"Status blijft ongewijzigd","Fach %d geöffnet":"Vak %d geopend","Relais-Fehler – nicht geöffnet":"Relaisfout – niet geopend","Automat beschäftigt – bitte kurz warten":"Automaat bezig – even wachten","%d von %d geöffnet":"%d van %d geopend","Danach einräumen und Tür schließen":"Daarna bijvullen en deur sluiten","%d Fächer geöffnet":"%d vakken geopend","Abgebrochen: %d von %d geöffnet":"Afgebroken: %d van %d geopend","Nach dem Einräumen mit 2 als aufgefüllt markieren":"Na het bijvullen met 2 als bijgevuld markeren","Alle auffüllen":"Alle bijvullen","Status":"Status","Kunden können es nicht kaufen.":"Klanten kunnen het niet kopen.","Kunden können es kaufen.":"Klanten kunnen het kopen.","Preis bleibt wie im Webif eingestellt.":"Prijs blijft zoals in de webinterface ingesteld.","Sperren":"Blokkeren","Entsperren":"Vrijgeven","Fach %d gesperrt":"Vak %d geblokkeerd","Fach %d entsperrt":"Vak %d vrijgegeven","Geldfach öffnen?":"Geldvak openen?","Kassenstand laut Automat:":"Kassa volgens automaat:","Kassenstand wird im Webif zurückgesetzt":"Kassa wordt via de webinterface gereset","Geldfach wird geöffnet …":"Geldvak wordt geopend …","Geldfach geöffnet":"Geldvak geopend","Kassenstand %s":"Kassa %s","Fächer":"Vakken","Fach %d–%d · Seite %d/%d":"Vak %d–%d · pagina %d/%d","%d von %d bereit":"%d van %d klaar","Leer (%d)":"Leeg (%d)","Gesperrt (%d)":"Geblokkeerd (%d)","… und %d weitere":"… en nog %d","Alle Fächer bereit":"Alle vakken klaar","Nächste Seite":"Volgende pagina","Alle Fächer":"Alle vakken","leer":"leeg","zu":"dicht","Service beendet":"Service beëindigd","Verkauf läuft wieder.":"Verkoop loopt weer.","%d aufgefüllt":"%d bijgevuld","%d gesperrt":"%d geblokkeerd","%d entsperrt":"%d vrijgegeven","%d geöffnet":"%d geopend","Keine Änderungen":"Geen wijzigingen","Service-Menü ist aus":"Servicemenu is uit","Im Webif unter Einstellungen einschalten.":"Inschakelen in de webinterface onder Instellingen.","Taster 2 s halten = WLAN- / Werksreset":"Knop 2 s vasthouden = wifi- / fabrieksreset","🛠️ HANIMAT: Service am Automaten beendet.\n%d aufgefüllt, %d gesperrt, %d entsperrt, %d geöffnet, Dauer %d min.":"🛠️ HANIMAT: Service aan de automaat beëindigd.\n%d bijgevuld, %d geblokkeerd, %d vrijgegeven, %d geopend, duur %d min.","💰 HANIMAT: Geldfach wurde am Automaten (Service-Menü) geöffnet. Kassenstand: %s EUR.":"💰 HANIMAT: Geldvak is aan de automaat (servicemenu) geopend. Kassa: %s EUR.","🚨 HANIMAT Sicherheitswarnung!\nService-PIN %d-mal falsch eingegeben.\nService-Menü für %d Minuten gesperrt.":"🚨 HANIMAT beveiligingswaarschuwing!\nService-pincode %d keer fout ingevoerd.\nServicemenu %d minuten geblokkeerd.","Service-Menü am Automaten":"Servicemenu aan de automaat","Service-Menü einschalten":"Servicemenu inschakelen","Für Urlaubsvertretung & Co.: Fächer auffüllen, sperren und öffnen direkt am Automaten.":"Voor vakantievervanging e.d.: vakken bijvullen, blokkeren en openen direct aan de automaat.","Service-PIN (4 Ziffern, optional)":"Service-pincode (4 cijfers, optioneel)","Leer = keine PIN. Eine gespeicherte PIN wird nur verdeckt angezeigt. Feld leer lassen = unverändert, „-“ eingeben = löschen. 5 Fehlversuche sperren das Menü für 5 Minuten.":"Leeg = geen pincode. Een opgeslagen pincode wordt alleen verborgen getoond. Leeg laten = ongewijzigd, „-” invoeren = wissen. 5 foute pogingen blokkeren het menu 5 minuten.","Geldfach im Service-Menü erlauben":"Geldvak in het servicemenu toestaan","Zeigt den Kassenstand und öffnet das Geldfach. Der Kassenstand wird weiterhin nur hier im Webif zurückgesetzt.":"Toont de kassastand en opent het geldvak. De kassa wordt nog steeds alleen hier in de webinterface gereset.","Bedienung am Automaten":"Bediening aan de automaat","Taster S1 auf der Platine kurz drücken öffnet das Service-Menü. 2 s halten öffnet wie bisher das Reset-Menü (WLAN/Werksreset). Hier lassen sich keine Preise oder Einstellungen ändern.":"Knop S1 op de printplaat kort indrukken opent het servicemenu. 2 s vasthouden opent zoals voorheen het resetmenu (wifi/fabrieksreset). Prijzen en instellingen kunnen daar niet worden gewijzigd.","Verkabelung: keine nötig – S1 ist auf der Platine bestückt. Optional kann ein zweiter Taster (Schließer) parallel zu S1 angeschlossen werden, z. B. innen an der Tür. Nicht an J8 anschließen.":"Bedrading: niet nodig – S1 zit op de printplaat. Optioneel kan een tweede drukknop (maakcontact) parallel aan S1 worden aangesloten, bijv. aan de binnenkant van de deur. Niet op J8 aansluiten.","Im Menü: 1 Fach auffüllen · 2 alle leeren auffüllen · 3 Fach öffnen · 4 leere Fächer öffnen · 5 sperren/entsperren · 6 Geldfach (falls erlaubt) · 0 Übersicht · * beenden. Nach 10 Minuten ohne Taste endet es von selbst.":"In het menu: 1 vak bijvullen · 2 alle lege bijvullen · 3 vak openen · 4 lege vakken openen · 5 blokkeren/vrijgeven · 6 geldvak (indien toegestaan) · 0 overzicht · * afsluiten. Na 10 minuten zonder toets stopt het vanzelf.","Service-Menü speichern":"Servicemenu opslaan","Die Service-PIN muss genau 4 Ziffern haben – es wurde NICHTS gespeichert.":"De service-pincode moet precies 4 cijfers hebben – er is NIETS opgeslagen.","Ereignisse":"Gebeurtenissen","Zahlungen, Preise, Fehler und Admin-Aktionen der letzten ca. 3 Tage. Neueste oben.":"Betalingen, prijzen, fouten en beheeracties van de laatste ca. 3 dagen. Nieuwste boven.","Live-Log":"Live-log","Technische Details, nur die letzten Zeilen seit dem Start. Neueste unten.":"Technische details, alleen de laatste regels sinds de start. Nieuwste onder.","Suchen, z. B. Fach 5 oder SumUp":"Zoeken, bijv. vak 5 of SumUp","Nur Fehler & Warnungen":"Alleen fouten & waarschuwingen","Heute":"Vandaag","Gestern":"Gisteren","Keine Treffer.":"Geen resultaten.","Keine Einträge.":"Geen regels.","Abholfach %d · ohne Code – # vergibt einen neuen":"Afhaalvak %d · geen code – # geeft een nieuwe","Neuen Abhol-Code vergeben?":"Nieuwe afhaalcode toewijzen?","Das Abholfach hat keinen Code. Ware einlegen, dann Code vergeben und dem Kunden mitteilen.":"Dit afhaalvak heeft geen code. Leg de waren erin, wijs dan een code toe en geef die aan de klant.","* Zurück":"* Terug","Neuen Code eingeben":"Nieuwe code invoeren","4 Ziffern · wird dem Kunden mitgeteilt":"4 cijfers · wordt aan de klant doorgegeven","Bitte genau 4 Ziffern eingeben":"Voer precies 4 cijfers in","Abholfach %d ist bereit":"Afhaalvak %d is klaar","Code notieren und dem Kunden geben":"Noteer de code en geef hem aan de klant","Der Code steht auch im Webif":"De code staat ook in de webinterface","Zufällig":"Willekeurig","Eingeben":"Invoeren","Fertig":"Klaar","🔑 HANIMAT: Abholfach %d hat im Service-Menü einen neuen Code bekommen (im Webif unter Slot Config einsehbar).":"🔑 HANIMAT: Afhaalvak %d heeft in het servicemenu een nieuwe code gekregen (zie Slot Config in de webinterface)."})HJSON";
static const char* const LANG_GEN_WEB[] = { nullptr, LANG_GEN_WEB_EN, LANG_GEN_WEB_NL };
