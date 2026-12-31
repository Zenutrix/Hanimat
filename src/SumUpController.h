#ifndef SUMUP_CONTROLLER_H
#define SUMUP_CONTROLLER_H

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

// Verknüpfung zur Log-Funktion, die in main.cpp definiert ist
extern void logMessage(const String& msg);

class SumUpController {
private:
    String apiKey;
    String merchantId;
    String readerId;
    
    // Leitet interne SumUp-Logs ans Hanimat-System weiter
    void log(String msg) {
        logMessage("SumUp: " + msg);
    }

public:
    SumUpController(const String& key, const String& mId, const String& rId = "") {
        // Leerzeichen/Zeilenumbrueche (z.B. beim Kopieren aus dem SumUp-Portal) fuehren zu HTTP 403
        apiKey = key;      apiKey.trim();
        merchantId = mId;  merchantId.trim();
        readerId = rId;    readerId.trim();
    }

    void setReaderId(const String& id) { readerId = id; readerId.trim(); }

    /**
     * @brief Kurze Fehlerursache aus einer SumUp-Fehlerantwort (JSON) fuer das Log:
     *        errors.detail / detail / message / error_code (errors als Objekt oder Liste).
     *        Ohne verwertbares JSON: Anfang der Antwort. Max. maxLen Zeichen.
     */
    static String errorDetail(const String& response, size_t maxLen = 70) {
        String out;
        JsonDocument d;
        if (!deserializeJson(d, response)) {
            JsonVariantConst e = d["errors"];
            if (e.is<JsonArrayConst>()) e = e[0];
            const char* keys[] = { "detail", "message", "error_code", "type" };
            for (const char* k : keys) {
                if (e[k].is<const char*>()) { out = e[k].as<const char*>(); break; }
            }
            if (out.length() == 0) {
                for (const char* k : keys) {
                    if (d[k].is<const char*>()) { out = d[k].as<const char*>(); break; }
                }
            }
        }
        if (out.length() == 0) out = response;
        out.replace("\r", " ");
        out.replace("\n", " ");
        out.trim();
        if (out.length() > maxLen) out = out.substring(0, maxLen) + "...";
        return out;
    }
    String getReaderId() { return readerId; }

    /**
     * @brief Begrenzte Timeouts fuer jeden API-Aufruf. Ohne sie blockiert ein haengender
     *        TLS-Handshake bis zu 120 s die komplette Loop (Keypad, Webif, Watchdog).
     *        Worst Case je Aufruf: ~5 s Verbindung + 8 s Handshake + 5 s Antwort.
     */
    static void configureClient(WiFiClientSecure &client, HTTPClient &http) {
        client.setInsecure();
        client.setHandshakeTimeout(8);
        http.setConnectTimeout(5000);
        http.setTimeout(5000);
    }

    // --- PAIRING ---
    /** @brief Verbindet das physische Terminal mit diesem Controller. */
    String pairReader(const String& pairingCode) {
        if (apiKey.length() < 5 || merchantId.length() < 3) return "";
        WiFiClientSecure client;
        HTTPClient http;
        configureClient(client, http);
        String url = "https://api.sumup.com/v0.1/merchants/" + merchantId + "/readers";
        
        if (!http.begin(client, url)) return "";
        http.addHeader("Authorization", "Bearer " + apiKey);
        http.addHeader("Content-Type", "application/json");

        JsonDocument doc;
        doc["pairing_code"] = pairingCode;
        doc["name"] = "Hanimat-Terminal"; 
        String requestBody; serializeJson(doc, requestBody);

        int httpCode = http.POST(requestBody);
        String response = http.getString();
        String newId = "";

        if (httpCode == 200 || httpCode == 201) {
            JsonDocument res; deserializeJson(res, response);
            if (res["id"].is<String>()) {
                newId = res["id"].as<String>();
                readerId = newId;
                log("Kopplung OK, Reader-ID " + newId);
            }
        } else {
            log("Kopplung fehlgeschlagen, HTTP " + String(httpCode) + ": " + errorDetail(response));
        }
        http.end();
        return newId;
    }

// --- READER ENTKOPPELN (API DELETE) ---
/** @brief Löscht die Verknüpfung auf den SumUp-Servern und lokal. */
bool unpairReader() {
    // Ohne vorhandene ID gilt der Vorgang bereits als erledigt
    if (readerId.length() < 3) {
        log("Keine Reader-ID vorhanden, Entkoppeln ohne API-Aufruf.");
        readerId = "";
        return true; 
    }

    WiFiClientSecure client;
    client.setInsecure(); // Verbindung verschlüsselt, Zertifikatskette nicht geprüft
    HTTPClient http;
    configureClient(client, http);

    // Endpunkt: DELETE /merchants/{mid}/readers/{rid}
    String url = "https://api.sumup.com/v0.1/merchants/" + merchantId + "/readers/" + readerId;

    log("Entkoppeln (DELETE) " + url);

    if (http.begin(client, url)) {
        http.addHeader("Authorization", "Bearer " + apiKey);
        
        // WICHTIG: Manche APIs erwarten bei DELETE explizit Content-Length 0
        http.addHeader("Content-Length", "0");
        
        // Timeout erhöhen, da Cloud-Requests manchmal einen Moment dauern
        http.setTimeout(5000); 

        int httpCode = http.sendRequest("DELETE");
        String response = http.getString();
        
        http.end();

        // 204/200 = erfolgreich gelöscht, 404 = war schon gelöscht -> ebenfalls Erfolg
        if (httpCode == 204 || httpCode == 200 || httpCode == 404) {
            log("Entkoppeln erfolgreich (HTTP " + String(httpCode) + ")");
            readerId = ""; // Lokal löschen
            return true;
        } else {
            log("Entkoppeln: API-Fehler HTTP " + String(httpCode) + ": " + errorDetail(response));
            
            // ID trotzdem lokal löschen, damit das System nicht blockiert
            readerId = ""; 
            return false; 
        }
    } else {
        log("Entkoppeln: keine Verbindung zur API.");
        readerId = ""; // Fallback Löschung
        return false;
    }
}
    // --- READER STATUS PRÜFEN ---
    /** @brief Prüft, ob die gespeicherte Reader-ID noch auf SumUp-Servern existiert. */
    bool checkReader() {
        if (apiKey.length() < 5 || merchantId.length() < 3 || readerId.length() < 5) {
            log("Terminal-Pruefung: Konfiguration unvollstaendig.");
            return false;
        }
        WiFiClientSecure client;
        HTTPClient http;
        configureClient(client, http);
        String url = "https://api.sumup.com/v0.1/merchants/" + merchantId + "/readers/" + readerId;
        log("GET -> " + url);
        if (!http.begin(client, url)) { log("Terminal-Pruefung: Verbindung fehlgeschlagen."); return false; }
        http.addHeader("Authorization", "Bearer " + apiKey);
        int httpCode = http.GET();
        String response = http.getString();
        http.end();
        if (httpCode == 200) {
            log("Terminal-Pruefung: Reader ist aktiv.");
            return true;
        } else {
            log("Terminal-Pruefung: HTTP " + String(httpCode) + ": " + errorDetail(response));
            return false;
        }
    }

    /**
     * @brief Online-Status des Terminals (GET .../readers/{id}/status).
     * @param batteryPct Akkustand in % oder -1, wenn SumUp keinen meldet
     * @return 1 = online, 0 = offline, -1 = Status nicht abfragbar (Netz, HTTP-Fehler, Format)
     */
    int readerOnlineStatus(int &batteryPct) {
        batteryPct = -1;
        if (apiKey.length() < 5 || merchantId.length() < 3 || readerId.length() < 5) return -1;
        WiFiClientSecure client;
        HTTPClient http;
        configureClient(client, http);
        String url = "https://api.sumup.com/v0.1/merchants/" + merchantId + "/readers/" + readerId + "/status";
        if (!http.begin(client, url)) { log("Terminal-Status: Verbindung fehlgeschlagen."); return -1; }
        http.addHeader("Authorization", "Bearer " + apiKey);
        int httpCode = http.GET();
        String response = http.getString();
        http.end();
        if (httpCode != 200) {
            log("Terminal-Status: HTTP " + String(httpCode) + ": " + errorDetail(response));
            return -1;
        }
        JsonDocument d;
        if (deserializeJson(d, response)) { log("Terminal-Status: Antwort nicht lesbar."); return -1; }
        JsonVariantConst data = d.as<JsonVariantConst>();
        if (!d["data"].isNull()) data = d["data"];
        String st = data["status"] | "";
        st.toUpperCase();
        if (data["battery_level"].is<float>()) {
            int b = (int)(data["battery_level"].as<float>() + 0.5f);
            if (b >= 0 && b <= 100) batteryPct = b;
        }
        String state = data["state"] | "";
        log("Terminal-Status: " + (st.length() ? st : String("?")) +
            (state.length() ? ", " + state : String("")) +
            (batteryPct >= 0 ? ", Akku " + String(batteryPct) + " %" : String("")));
        if (st == "ONLINE")  return 1;
        if (st == "OFFLINE") return 0;
        return -1;
    }

    // --- ZAHLUNG STARTEN ---
    /**
     * @brief Sendet den Zahlungsbefehl an die SumUp Cloud.
     * @param amountCents Zu zahlender Betrag in Cent (z.B. 510 = 5,10 EUR)
     */
    bool startPayment(int amountCents, String &outId, int *outHttpCode = nullptr) {
        if (outHttpCode) *outHttpCode = 0;
        // Pflichtfelder prüfen — leere merchantId erzeugt URL ".../merchants//readers/..." → 404
        if (apiKey.length() < 5 || merchantId.length() < 3 || readerId.length() < 5) {
            log("Zahlung nicht gestartet: Konfiguration unvollstaendig!"
                " apiKey=" + String(apiKey.length()) +
                " mid=" + String(merchantId.length()) +
                " rid=" + String(readerId.length()));
            return false;
        }
        WiFiClientSecure client;
        HTTPClient http;
        configureClient(client, http);
        String url = "https://api.sumup.com/v0.1/merchants/" + merchantId + "/readers/" + readerId + "/checkout";

        // Diagnose-Log: zeigt die exakte URL und die ersten Zeichen des API-Keys
        log("POST -> " + url);

        if (!http.begin(client, url)) { log("Verbindung fehlgeschlagen."); return false; }
        http.addHeader("Authorization", "Bearer " + apiKey);
        http.addHeader("Content-Type", "application/json");

        JsonDocument doc;
        // SumUp API erwartet den Betrag bereits in Cent (minor_unit = 2)
        doc["total_amount"]["value"] = amountCents;
        doc["total_amount"]["currency"] = "EUR";
        doc["total_amount"]["minor_unit"] = 2;
        doc["checkout_reference"] = "HANI-" + String(random(10000, 99999));
        doc["description"] = "Hanimat " + String(amountCents / 100) + "." + String(amountCents % 100 < 10 ? "0" : "") + String(amountCents % 100) + " EUR";
        doc["return_url"] = "https://sumup.com"; 

        String body; serializeJson(doc, body);
        int httpCode = http.POST(body);
        if (outHttpCode) *outHttpCode = httpCode;
        String response = http.getString();
        bool success = false;

        if (httpCode == 200 || httpCode == 201) {
            JsonDocument res; deserializeJson(res, response);
            // ID extrahieren (wichtig für spätere Verlaufs-Suche)
            if (res["data"]["client_transaction_id"].is<String>()) {
                outId = res["data"]["client_transaction_id"].as<String>();
                success = true;
            } else if (res["id"].is<String>()) {
                outId = res["id"].as<String>();
                success = true;
            }
            if(success) log("Checkout gestartet, ID " + outId);
            else log("Keine ID in der Antwort gefunden!");
        } else {
            // Nur die Ursache loggen - die ganze Antwort passt nicht in eine Log-Zeile
            log("Checkout-Fehler HTTP " + String(httpCode) + ": " + errorDetail(response));
        }
        http.end();
        return success;
    }

    // --- STATUS PRÜFEN (robuste Verlaufs-Suche) ---
    /** @brief Anzahl der durchsuchten History-Eintraege (frueher 5: bei Betrieb auf demselben
     *         SumUp-Konto, z.B. weiteren Terminals, fiel die eigene Zahlung dort heraus). */
    static const int HISTORY_LIMIT = 25;

    /**
     * @brief Sucht die Transaktions-ID in der Historie des Händlers.
     * @return "SUCCESSFUL", "FAILED", "PENDING" (Abfrage ok, noch nicht gefunden/offen),
     *         "ERROR" (Abfrage fehlgeschlagen: Netz, HTTP-Fehler, JSON) oder "UNKNOWN" (keine ID).
     */
    String checkStatus(const String& trackingId) {
        if (trackingId.length() < 5) return "UNKNOWN";
        WiFiClientSecure client;
        HTTPClient http;
        configureClient(client, http);
        // HTTP/1.0: keine "chunked"-Antwort -> das JSON kann direkt aus dem Stream gelesen werden,
        // ohne die ganze Antwort (25 Eintraege, mehrere KB) als String in den Heap zu laden.
        http.useHTTP10(true);
        String status = "ERROR";

        String url = "https://api.sumup.com/v0.1/me/transactions/history?limit=" + String(HISTORY_LIMIT) + "&order=descending";

        if (http.begin(client, url)) {
            http.addHeader("Authorization", "Bearer " + apiKey);
            int httpCode = http.GET();

            if (httpCode == 200) {
                WiFiClient &stream = http.getStream();
                // Erstes Zeichen bestimmt das Format: Objekt mit "items" (laut API) oder reine Liste.
                // peek() wartet hoechstens den Stream-Timeout ab und entnimmt nichts.
                int first = stream.peek();
                while (first == ' ' || first == '\r' || first == '\n' || first == '\t') {
                    stream.read();
                    first = stream.peek();
                }
                JsonDocument d;

                // Nur die benoetigten Felder parsen: spart bei der 2-s-Abfrage viel Heap
                // (die History-Eintraege enthalten sonst u.a. Links, Produkte, Karten-Details).
                JsonDocument filter;
                JsonObject itemFilter = (first == '[') ? filter[0].to<JsonObject>()
                                                       : filter["items"][0].to<JsonObject>();
                itemFilter["id"]                    = true;
                itemFilter["client_transaction_id"] = true;
                itemFilter["status"]                = true;
                itemFilter["error_message"]         = true;

                // JSON-Antwort direkt aus dem Stream parsen
                DeserializationError err = deserializeJson(d, stream, DeserializationOption::Filter(filter));

                if (!err) {
                    status = "PENDING"; // Abfrage gelungen: ohne Treffer gilt die Zahlung als noch offen
                    JsonArray items;
                    // Flexible Handhabung der JSON-Struktur
                    if (d["items"].is<JsonArray>()) items = d["items"].as<JsonArray>();
                    else if (d.is<JsonArray>()) items = d.as<JsonArray>();

                    if (!items.isNull()) {
                        bool found = false;
                        for (JsonObject t : items) {
                            String cId = "";
                            if (!t["client_transaction_id"].isNull()) cId = t["client_transaction_id"].as<String>();
                            
                            String id = t["id"].as<String>();
                            
                            // Abgleich mit unserer Tracking-ID
                            if (cId == trackingId || id == trackingId) {
                                String rawStatus = t["status"].as<String>();
                                log("Transaktion gefunden, Status " + rawStatus);
                                
                                if (rawStatus == "SUCCESSFUL") status = "SUCCESSFUL";
                                else if (rawStatus == "FAILED" || rawStatus == "CANCELLED") {
                                    status = "FAILED";
                                    if (!t["error_message"].isNull()) log("Grund: " + t["error_message"].as<String>());
                                }
                                found = true;
                                break; 
                            }
                        }
                        if (!found) {
                            // ID noch nicht in der History aufgetaucht (normal kurz nach Start)
                        }
                    } else {
                        log("Transaktionsliste leer.");
                    }
                } else {
                    log("Statusabfrage: JSON-Fehler (" + String(err.c_str()) + ").");
                }
            } else {
                log("Statusabfrage: HTTP " + String(httpCode));
            }
            http.end();
        } else {
            log("Statusabfrage: Verbindung fehlgeschlagen.");
        }
        return status;
    }

    // --- VORBEREITET, UNGETESTET: Status direkt abfragen statt ueber die History ---
    /**
     * @brief Fragt genau diese eine Transaktion ab (GET /v2.1/merchants/{mid}/transactions
     *        ?client_transaction_id=...). Vorteil gegenueber checkStatus(): kein Durchsuchen der
     *        letzten History-Eintraege - bei viel Betrieb auf dem Konto kann eine Zahlung dort
     *        herausfallen (deshalb dort inzwischen HISTORY_LIMIT Eintraege). Wird noch NICHT
     *        verwendet: Endpunkt und Antwortformat muessen erst mit einem echten Terminal
     *        geprueft werden. Liefert "SUCCESSFUL", "FAILED" oder "PENDING".
     */
    String checkStatusDirect(const String& trackingId) {
        if (trackingId.length() < 5 || merchantId.length() < 3) return "UNKNOWN";
        WiFiClientSecure client;
        HTTPClient http;
        configureClient(client, http);
        String url = "https://api.sumup.com/v2.1/merchants/" + merchantId +
                     "/transactions?client_transaction_id=" + trackingId;
        if (!http.begin(client, url)) { log("Direkt-Status: Verbindung fehlgeschlagen."); return "PENDING"; }
        http.addHeader("Authorization", "Bearer " + apiKey);
        int httpCode = http.GET();
        String status = "PENDING"; // 404 = Transaktion existiert noch nicht -> weiter warten
        if (httpCode == 200) {
            JsonDocument filter;
            filter["status"] = true;
            JsonDocument d;
            if (!deserializeJson(d, http.getStream(), DeserializationOption::Filter(filter))) {
                String raw = d["status"] | "";
                if (raw == "SUCCESSFUL") status = "SUCCESSFUL";
                else if (raw == "FAILED" || raw == "CANCELLED") status = "FAILED";
            }
        } else if (httpCode != 404) {
            log("Direkt-Status: HTTP " + String(httpCode));
        }
        http.end();
        return status;
    }

    // --- ABBRUCH / TIMEOUT ---
    /**
     * @brief Bricht den Vorgang am Terminal ab (Reset in Idle).
     * @return true, wenn SumUp den Abbruch bestaetigt hat (HTTP 2xx). Bei false kann das Terminal
     *         den Betrag evtl. noch anzeigen -> der Aufrufer prueft dann laenger nach.
     */
    bool cancel() {
        if (readerId.length() < 5) return false;
        WiFiClientSecure client;
        HTTPClient http;
        configureClient(client, http);
        // Zwingt Terminal in den Idle-Modus
        String url = "https://api.sumup.com/v0.1/merchants/" + merchantId + "/readers/" + readerId + "/terminate";
        log("Breche Zahlung am Terminal ab...");
        bool ok = false;
        if (http.begin(client, url)) {
            http.addHeader("Authorization", "Bearer " + apiKey);
            int code = http.POST("");
            log("Abbruch am Terminal: HTTP " + String(code));
            ok = (code >= 200 && code < 300);
            http.end();
        } else {
            log("Abbruch am Terminal: keine Verbindung zur API.");
        }
        return ok;
    }
};
#endif