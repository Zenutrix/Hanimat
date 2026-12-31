// =================================================================
//  UPDATES: Online-Update (Firmware + WebIF von hanimat.at) und Datei-Upload im Webif
// =================================================================
#include "web.h"
#include <LittleFS.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <Update.h>
#include <ArduinoJson.h>
#include <esp_partition.h>
#include <esp_ota_ops.h>
#include "state.h"
#include "settings.h"
#include "log.h"
#include "util.h"
#include "display.h"
#include "keypad.h"
#include "network.h"
#include "i18n.h"
#include "payment.h"
#include "relay.h"
#include "logic.h"
#include "service.h"

// LittleFS-Image: Der Superblock mit dem Text "littlefs" steht ab Byte 8 in Block 0 oder Block 1
// (je 4096 Bytes). Deshalb werden zuerst der ganze Block 0 und der Anfang von Block 1 gelesen und
// geprueft - erst danach wird die Partition geloescht.
static const size_t LFS_BLOCK_SIZE = 4096;
static const size_t FS_HEAD_SIZE   = LFS_BLOCK_SIZE + 512;
static const size_t FS_WBUF_SIZE   = 512;  // Schreibpuffer, Vielfaches von 4
// Multipart-Upload: Content-Length enthaelt zusaetzlich Trennzeilen und Feldkoepfe
static const size_t UPLOAD_OVERHEAD = 4096;

enum class FsImageCheck { OK, FIRMWARE, INVALID };

/** @brief Sieht der Anfang einer Datei wie ein LittleFS-Image aus? (Firmware-Images beginnen mit 0xE9) */
static FsImageCheck checkLittleFsImage(const uint8_t* buf, size_t len) {
  if (len >= 16 && memcmp(buf + 8, "littlefs", 8) == 0) return FsImageCheck::OK;
  if (len >= LFS_BLOCK_SIZE + 16 && memcmp(buf + LFS_BLOCK_SIZE + 8, "littlefs", 8) == 0) return FsImageCheck::OK;
  if (len > 0 && buf[0] == 0xE9) return FsImageCheck::FIRMWARE;
  return FsImageCheck::INVALID;
}

static const esp_partition_t* findFsPartition() {
  return esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, NULL);
}

// -----------------------------------------------------------------
//  Verkaufs- und Ereignis-Log ueber ein WebIF-Update retten: vor dem Loeschen der Partition ins
//  RAM, nach dem Schreiben des neuen Images wieder zurueck. Bei Stromausfall dazwischen oder zu
//  wenig Speicher sind die Logs weg.
// -----------------------------------------------------------------
static const size_t LOG_BACKUP_MAX_FILE     = 12 * 1024;
static const size_t LOG_BACKUP_HEAP_RESERVE = 20000; // bleibt fuer TLS/Webserver frei

struct LogBackup { const char* path; uint8_t* data; size_t len; };
static LogBackup logBackups[] = {
  { SALE_LOG_FILE,      nullptr, 0 },
  { EVENT_LOG_FILE,     nullptr, 0 },
  { EVENT_LOG_FILE_OLD, nullptr, 0 },
};

/** @brief Logs ins RAM lesen (LittleFS gemountet, Ereignis-Log bereits angehalten). */
static void backupLogs() {
  for (LogBackup &b : logBackups) {
    free(b.data);
    b.data = nullptr;
    if (!LittleFS.exists(b.path)) continue;
    File f = LittleFS.open(b.path, "r");
    if (!f) continue;
    size_t len = f.size();
    if (len > 0) {
      if (len <= LOG_BACKUP_MAX_FILE && ESP.getMaxAllocHeap() > len &&
          ESP.getFreeHeap() > len + LOG_BACKUP_HEAP_RESERVE) {
        b.data = (uint8_t*)malloc(len);
      }
      if (b.data && f.read(b.data, len) != len) {
        free(b.data);
        b.data = nullptr;
      }
      b.len = len;
      if (!b.data) logEventf("Update: %s kann nicht gesichert werden (%u Bytes, Speicher zu knapp) - geht verloren.",
                             b.path, (unsigned)len);
    }
    f.close();
  }
}

/** @brief Gesicherte Logs ins (neue) Dateisystem zurueckschreiben. Ohne Sicherung passiert nichts. */
static void restoreLogs() {
  bool mounted = LittleFS.begin(false); // nie formatieren - sonst waere das neue WebIF weg
  for (LogBackup &b : logBackups) {
    if (!b.data) continue;
    bool ok = false;
    if (mounted) {
      File f = LittleFS.open(b.path, "w");
      if (f) {
        ok = f.write(b.data, b.len) == b.len;
        f.close();
      }
    }
    if (!ok) logEventf("Update: %s konnte nicht wiederhergestellt werden.", b.path);
    free(b.data);
    b.data = nullptr;
  }
}

/**
 * @brief Darf jetzt ein Update starten? Waehrend Ausgabe, Relais-Test oder laufender Kartenzahlung
 *        nicht - der Download blockiert loop() minutenlang. Auch kein zweites Update.
 *        Eine Nachkontrolle blockiert nicht mehr: sie steht im NVS und laeuft nach dem Neustart
 *        weiter (sumUpRestorePending). Nur ein gerade laufender SumUp-Auftrag oder ein noch nicht
 *        im NVS gesicherter Stand (sumUpNvsUnsaved) blockiert.
 * @return Grund als deutscher Text (Uebersetzungs-Schluessel) oder nullptr, wenn alles frei ist.
 */
static const char* updateBlockedReason() {
  if (otaUpdateInProgress) return "Es läuft bereits ein Update.";
  // Service-Menue offen: ein fehlgeschlagenes Update wuerde es unsichtbar weiterlaufen lassen
  if (serviceMenuActive()) return "Service-Menü am Automaten ist offen – Update bitte später starten.";
  if (dispenseJob.active || relayTestsActive()) return "Ausgabe oder Relais-Test läuft gerade – Update bitte später starten.";
  if (isSumUpTransactionActive || netSumUpBusy() || sumUpNvsUnsaved()) return "Kartenzahlung läuft bzw. wird noch geprüft – Update bitte später starten.";
  return nullptr;
}

/**
 * @brief Fehlermeldung am Display kurz stehen lassen. Der Webserver wird dabei NICHT bedient
 *        (frueher: verschachteltes handleClient() - konnte z.B. ein zweites Update starten).
 */
static void waitShowingError(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    feedWatchdog();
    delay(20);
  }
}

/** @brief Gemeinsamer Abbruch des Online-Updates: Log, Telegram, Display, Zustand zuruecksetzen. */
static void abortOnlineUpdate(bool fsPart, const String &errMsg) {
  logf("Online-Update: %s Fehler: %s", fsPart ? "LittleFS" : "Firmware", errMsg.c_str());
  sendTelegramMessage(trf(fsPart ? T_FS_ERROR : T_FW_ERROR, errMsg.c_str()), true);
  displayErrorMessage(tr(S_UPD_ERROR), errMsg.substring(0, 25));
  waitShowingError(4000);
  otaUpdateInProgress = false;
  currentSystemState  = CurrentSystemState::IDLE;
  resetDisplayToDefault();
}

/**
 * @brief Liest genau 'want' Bytes aus dem Download (oder bis die Verbindung endet bzw. idleMs lang
 *        nichts kommt). Fuettert dabei den Watchdog.
 * @return Anzahl gelesener Bytes.
 */
static size_t readStreamBytes(HTTPClient &http, WiFiClient *stream, uint8_t *buf, size_t want, unsigned long idleMs) {
  size_t got = 0;
  unsigned long last = millis();
  while (got < want && (http.connected() || stream->available())) {
    size_t avail = stream->available();
    if (avail) {
      got += stream->readBytes(buf + got, min(avail, want - got));
      last = millis();
    } else if (millis() - last > idleMs) {
      break;
    } else {
      delay(1);
    }
    feedWatchdog();
  }
  return got;
}

void handleCheckOnlineUpdate() {
    if (!requireAuth()) return;

    // Die Abfrage blockiert loop() bis zu ~20 s - nicht waehrend einer Ausgabe (Relais-Zeit)
    if (dispenseJob.active) {
        server.send(409, "text/plain; charset=UTF-8", "Ausgabe läuft gerade – bitte gleich erneut versuchen.");
        return;
    }

    if (digitalRead(OFFLINE_MODE_PIN) == LOW) {
        server.send(503, "application/json", "{\"error\":\"Offline-Modus aktiv\"}");
        return;
    }

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(10000);
    client.setHandshakeTimeout(TLS_HANDSHAKE_TIMEOUT_S);
    HTTPClient http;
    http.setReuse(false);
    http.setTimeout(10000);
    feedWatchdog();

    logf("Online-Update: Pruefe Version auf %s", UPDATE_VERSION_URL);

    if (!http.begin(client, UPDATE_VERSION_URL)) {
        server.send(502, "application/json", "{\"error\":\"Verbindung fehlgeschlagen\"}");
        return;
    }

    int httpCode = http.GET();
    if (httpCode != 200) {
        http.end();
        server.send(502, "application/json",
            "{\"error\":\"HTTP " + String(httpCode) + "\"}");
        return;
    }

    String payload = http.getString();
    http.end();

    JsonDocument doc;
    if (deserializeJson(doc, payload)) {
        server.send(500, "application/json", "{\"error\":\"JSON ungültig\"}");
        return;
    }

    String remoteFw    = doc["version"]    | "";
    String remoteFsVer = doc["fs_version"] | "";
    String changelog   = doc["changelog"]  | "";

    if (remoteFw.isEmpty()) {
        server.send(500, "application/json", "{\"error\":\"'version' fehlt in version.json\"}");
        return;
    }

    // Nur echte neuere Versionen anbieten (kein Downgrade, wenn der Server einen aelteren Stand hat)
    bool fwNeedsUpdate = isNewerVersion(remoteFw.c_str(), FIRMWARE_VERSION);
    bool fsNeedsUpdate = !remoteFsVer.isEmpty() && isNewerVersion(remoteFsVer.c_str(), installedFsVersion.c_str());
    bool updateAvail   = fwNeedsUpdate || fsNeedsUpdate;

    // jsonEscape (web.cpp): auch Zeilenumbrueche/Steuerzeichen im Changelog -> gueltiges JSON
    String json = "{";
    json += "\"fw_installed\":\""   + jsonEscape(FIRMWARE_VERSION)    + "\",";
    json += "\"fw_online\":\""      + jsonEscape(remoteFw)            + "\",";
    json += String("\"fw_needs_update\":") + (fwNeedsUpdate ? "true" : "false") + ",";
    json += "\"fs_installed\":\""   + jsonEscape(installedFsVersion)  + "\",";
    json += "\"fs_online\":\""      + jsonEscape(remoteFsVer)         + "\",";
    json += String("\"fs_needs_update\":") + (fsNeedsUpdate ? "true" : "false") + ",";
    json += "\"changelog\":\""      + jsonEscape(changelog)           + "\",";
    json += String("\"update_available\":") + (updateAvail ? "true" : "false");
    json += "}";

    server.send(200, "application/json", json);
}

/**
 * @brief Stellt nach einem fehlgeschlagenen WebIF-Update einen nutzbaren Zustand her:
 *        mountet LittleFS wieder (formatiert notfalls, sonst bleiben Webif und
 *        Ereignis-Log tot) und verwirft eine bereits geflashte, aber noch nicht
 *        gebootete Firmware (verhindert Ueberraschungs-Boot beim naechsten Stromausfall).
 */
static void recoverAfterFsUpdateFail(bool remountFs, bool revertBoot) {
    if (remountFs) {
        LittleFS.begin(true);
        restoreLogs();
    }
    logResumeFileWrites();
    if (revertBoot) {
        esp_ota_set_boot_partition(esp_ota_get_running_partition());
        // fwVerNvs wurde nach dem Firmware-Download schon auf die neue Version gesetzt - zuruecknehmen,
        // sonst haelt der naechste Start die laufende Firmware fuer "neu geflasht"
        preferences.begin(NVS_NAMESPACE, false);
        preferences.putString("fwVerNvs", FIRMWARE_VERSION);
        preferences.end();
    }
}

void handleStartFullUpdate() {
    if (!requireAuth()) return;

    const char* busy = updateBlockedReason();
    if (busy) {
        logf("Online-Update abgelehnt: %s", busy);
        server.send(409, "text/plain; charset=UTF-8", busy);
        return;
    }

    if (digitalRead(OFFLINE_MODE_PIN) == LOW || WiFi.status() != WL_CONNECTED) {
        server.send(503, "text/plain", "Fehler: Offline oder kein WLAN.");
        return;
    }

    logMessage("Online-Update: Lade version.json...");
    displayOTAMessageTFT(tr(S_SYSTEM_UPDATE), tr(S_UPD_CONNECTING));

    WiFiClientSecure vClient;
    vClient.setInsecure();
    vClient.setTimeout(10000);
    vClient.setHandshakeTimeout(TLS_HANDSHAKE_TIMEOUT_S);
    feedWatchdog();
    HTTPClient vHttp;
    vHttp.setTimeout(10000);

    if (!vHttp.begin(vClient, UPDATE_VERSION_URL)) {
        server.send(502, "text/plain", "Fehler: Verbindung zu version.json fehlgeschlagen.");
        resetDisplayToDefault();
        return;
    }
    int vCode = vHttp.GET();
    if (vCode != 200) {
        vHttp.end();
        server.send(502, "text/plain", "Fehler: version.json HTTP " + String(vCode));
        resetDisplayToDefault();
        return;
    }
    String vPayload = vHttp.getString();
    vHttp.end();

    JsonDocument vDoc;
    if (deserializeJson(vDoc, vPayload)) {
        server.send(500, "text/plain; charset=UTF-8", "Fehler: version.json JSON ungültig.");
        resetDisplayToDefault();
        return;
    }

    String remoteFw  = vDoc["version"]    | "";
    String fsVersion = vDoc["fs_version"] | "";

    // Nur aktualisieren, wenn online wirklich neuer ist (unlesbare Versionsangabe = kein Update)
    bool doFs = !fsVersion.isEmpty() && isNewerVersion(fsVersion.c_str(), installedFsVersion.c_str());
    bool doFw = !remoteFw.isEmpty()  && isNewerVersion(remoteFw.c_str(), FIRMWARE_VERSION);

    if (!doFs && !doFw) {
        server.send(200, "text/plain", "Alles aktuell. Kein Update notwendig.");
        resetDisplayToDefault();
        return;
    }

    // Antwort senden bevor blockierender Prozess startet
    String msg = "Update:";
    if (doFs) msg += " WebIF(" + fsVersion + ")";
    if (doFw) msg += " Firmware(" + remoteFw + ")";
    msg += ". Gerät startet neu...";
    server.send(200, "text/plain; charset=UTF-8", msg);
    delay(300);

    sendTelegramMessage(trf(T_UPDATE_START, (" " + msg).c_str()));

    otaUpdateInProgress = true;
    currentSystemState  = CurrentSystemState::OTA_UPDATE;
    // Scheinpruefer sperren: loop() laeuft waehrend des Downloads nicht (processBillAcceptorPulses
    // haelt die Sperre sonst selbst). Ein Schein waere sonst nach dem Neustart verloren.
    digitalWrite(BILL_INHIBIT_PIN, HIGH);

    httpUpdate.onProgress([](int cur, int total) {
        if (total > 0) displayOTAProgressTFT((cur * 100) / total);
    });
    // Kein auto-reboot durch httpUpdate – wir steuern den Neustart selbst,
    // damit LittleFS und Firmware in einem Durchgang geflasht werden können.
    httpUpdate.rebootOnUpdate(false);

    bool fsOk = !doFs;  // wenn kein FS-Update nötig, gilt es als "OK"
    bool fwOk = !doFw;
    // ── Firmware flashen (direkt via ESP-IDF OTA API) ──
    if (doFw) {
        logf("Online-Update: Flashe Firmware '%s'...", remoteFw.c_str());
        displayOTAMessageTFT(tr(S_SYSTEM_UPDATE), tr(S_UPD_LOAD_FW), remoteFw.c_str());

        WiFiClientSecure fwClient;
        fwClient.setInsecure();
        fwClient.setHandshakeTimeout(TLS_HANDSHAKE_TIMEOUT_S);
        HTTPClient fwHttp;
        fwHttp.setTimeout(10000); // Verbindung + Handshake + Antwort muessen unter dem 30-s-Watchdog bleiben
        fwHttp.begin(fwClient, UPDATE_FIRMWARE_URL);
        feedWatchdog();
        int fwHttpCode = fwHttp.GET();

        if (fwHttpCode != 200) {
            fwHttp.end();
            abortOnlineUpdate(false, "HTTP " + String(fwHttpCode));
            return;
        }

        int fwSize = fwHttp.getSize();
        logf("Online-Update: Firmware Download OK, Groesse: %d Bytes", fwSize);

        const esp_partition_t* fwPart = esp_ota_get_next_update_partition(NULL);
        if (!fwPart) {
            fwHttp.end();
            abortOnlineUpdate(false, "Keine OTA-Partition");
            return;
        }
        logf("Online-Update: OTA-Partition @ 0x%X", fwPart->address);
        if (fwSize > 0 && (size_t)fwSize > fwPart->size) {
            fwHttp.end();
            abortOnlineUpdate(false, "Firmware zu gross: " + String(fwSize));
            return;
        }

        esp_ota_handle_t otaHandle = 0;
        if (esp_ota_begin(fwPart, OTA_WITH_SEQUENTIAL_WRITES, &otaHandle) != ESP_OK) {
            fwHttp.end();
            abortOnlineUpdate(false, "esp_ota_begin fehlgeschlagen");
            return;
        }

        WiFiClient* stream = fwHttp.getStreamPtr();
        size_t written = 0;
        uint8_t* fwBuf = (uint8_t*)malloc(512);
        unsigned long dlStart = millis();
        bool fwWriteError = false;

        if (fwBuf) {
            while (fwHttp.connected() && (fwSize < 0 || (int)written < fwSize)) {
                size_t avail = stream->available();
                if (avail) {
                    size_t n = stream->readBytes(fwBuf, min(avail, (size_t)512));
                    if (esp_ota_write(otaHandle, fwBuf, n) != ESP_OK) {
                        fwWriteError = true;
                        break;
                    }
                    written += n;
                    if (fwSize > 0) displayOTAProgressTFT((written * 100) / fwSize);
                    dlStart = millis();
                } else if (millis() - dlStart > 30000) {
                    break;
                }
                feedWatchdog(); // Download dauert oft laenger als der 30-s-Watchdog
                yield();
            }
            free(fwBuf);
        } else {
            fwWriteError = true;
        }
        fwHttp.end();

        logf("Online-Update: Firmware Bytes geschrieben: %d / %d", (int)written, fwSize);

        String fwErrMsg = "";
        if (fwWriteError) {
            fwErrMsg = "esp_ota_write Fehler";
        } else if (fwSize > 0 && (int)written != fwSize) {
            fwErrMsg = "Groesse falsch: " + String((int)written) + "/" + String(fwSize);
        } else {
            esp_err_t endErr = esp_ota_end(otaHandle);
            if (endErr != ESP_OK) {
                fwErrMsg = "esp_ota_end 0x" + String(endErr, HEX);
            } else {
                esp_err_t bootErr = esp_ota_set_boot_partition(fwPart);
                if (bootErr != ESP_OK) {
                    fwErrMsg = "set_boot 0x" + String(bootErr, HEX);
                } else {
                    // fwVerNvs mitschreiben damit setup() keinen FS-Reset auslöst
                    preferences.begin("hanimat", false);
                    preferences.putString("fwVerNvs", remoteFw);
                    preferences.end();
                    logMessage("Online-Update: Firmware OK.");
                    fwOk = true;
                }
            }
        }
        if (!fwOk && fwErrMsg.isEmpty()) fwErrMsg = "Unbekannt";

        if (!fwOk) {
            if (fwWriteError || (fwSize > 0 && (int)written != fwSize)) esp_ota_abort(otaHandle);
            abortOnlineUpdate(false, fwErrMsg);
            return;
        }
    }


    // ── LittleFS flashen (direkt via IDF Partition-API, Update.h hat Probleme mit LittleFS) ──
    if (doFs) {
        logf("Online-Update: Flashe LittleFS '%s'...", fsVersion.c_str());
        displayOTAMessageTFT(tr(S_SYSTEM_UPDATE), tr(S_UPD_LOAD_FS), fsVersion.c_str());

        WiFiClientSecure fsClient;
        fsClient.setInsecure();
        fsClient.setTimeout(30);
        fsClient.setHandshakeTimeout(TLS_HANDSHAKE_TIMEOUT_S);
        HTTPClient fsHttp;
        fsHttp.setTimeout(10000); // Verbindung + Handshake + Antwort muessen unter dem 30-s-Watchdog bleiben
        fsHttp.begin(fsClient, UPDATE_FS_URL);
        feedWatchdog();
        int fsHttpCode = fsHttp.GET();

        if (fsHttpCode != 200) {
            fsHttp.end();
            recoverAfterFsUpdateFail(false, doFw && fwOk);
            abortOnlineUpdate(true, "HTTP " + String(fsHttpCode));
            return;
        }

        int fsSize = fsHttp.getSize();
        logf("Online-Update: LittleFS Download OK, Groesse: %d Bytes", fsSize);

        const esp_partition_t* fsPart = findFsPartition();
        if (!fsPart) {
            fsHttp.end();
            recoverAfterFsUpdateFail(false, doFw && fwOk);
            abortOnlineUpdate(true, "LittleFS Partition nicht gefunden");
            return;
        }
        logf("Online-Update: Partition gefunden @ 0x%X, %d Bytes", fsPart->address, fsPart->size);

        // Groesse pruefen, BEVOR geloescht wird (ohne bekannte Groesse kein Update - sonst
        // waere das alte WebIF schon weg, wenn der Download scheitert)
        if (fsSize <= 0 || (size_t)fsSize > fsPart->size) {
            fsHttp.end();
            recoverAfterFsUpdateFail(false, doFw && fwOk);
            abortOnlineUpdate(true, "Groesse ungueltig: " + String(fsSize));
            return;
        }

        uint8_t* wBuf = (uint8_t*)malloc(FS_HEAD_SIZE);
        if (!wBuf) {
            fsHttp.end();
            recoverAfterFsUpdateFail(false, doFw && fwOk);
            abortOnlineUpdate(true, "Kein Heap fuer Puffer");
            return;
        }

        // Anfang laden und als LittleFS-Image pruefen - noch ist nichts geloescht
        WiFiClient* stream = fsHttp.getStreamPtr();
        size_t headWant = min((size_t)fsSize, FS_HEAD_SIZE);
        size_t headLen  = readStreamBytes(fsHttp, stream, wBuf, headWant, 30000);
        String headErr;
        if (headLen != headWant) headErr = "Download abgebrochen (" + String(headLen) + ")";
        else if (checkLittleFsImage(wBuf, headLen) != FsImageCheck::OK) headErr = "Kein LittleFS-Image";
        if (headErr.length() > 0) {
            free(wBuf);
            fsHttp.end();
            recoverAfterFsUpdateFail(false, doFw && fwOk);
            abortOnlineUpdate(true, headErr);
            return;
        }

        logSuspendFileWrites(); // Ereignis-Log darf jetzt nicht ins Dateisystem schreiben
        backupLogs();
        LittleFS.end();

        bool writeError = false;
        String errMsg;
        if (esp_partition_erase_range(fsPart, 0, fsPart->size) != ESP_OK) {
            errMsg = "Partition-Erase fehlgeschlagen";
            writeError = true;
        } else {
            // Kopf schreiben (Laenge auf Vielfaches von 4 auffuellen - nur beim letzten Stueck noetig)
            size_t toWrite = (headLen + 3) & ~(size_t)3;
            if (toWrite > headLen) memset(wBuf + headLen, 0xFF, toWrite - headLen);
            if (esp_partition_write(fsPart, 0, wBuf, toWrite) != ESP_OK) {
                errMsg = "Schreibfehler";
                writeError = true;
            }
        }

        size_t written = writeError ? 0 : headLen;
        size_t wBufPos = 0;
        unsigned long dlStart = millis();
        while (!writeError && (int)(written + wBufPos) < fsSize && (fsHttp.connected() || stream->available())) {
            size_t avail = stream->available();
            if (avail) {
                size_t toRead = min(avail, FS_WBUF_SIZE - wBufPos);
                wBufPos += stream->readBytes(wBuf + wBufPos, toRead);
                dlStart = millis();

                bool lastChunk = ((int)(written + wBufPos) >= fsSize);
                if (wBufPos == FS_WBUF_SIZE || lastChunk) {
                    size_t toWrite = (wBufPos + 3) & ~(size_t)3;
                    if (toWrite > wBufPos) memset(wBuf + wBufPos, 0xFF, toWrite - wBufPos);
                    if (esp_partition_write(fsPart, written, wBuf, toWrite) != ESP_OK) {
                        errMsg = "Schreibfehler";
                        writeError = true;
                        break;
                    }
                    written += wBufPos;
                    wBufPos = 0;
                    displayOTAProgressTFT((written * 100) / fsSize);
                }
            } else if (millis() - dlStart > 30000) {
                break;
            } else {
                delay(1);
            }
            feedWatchdog();
        }
        fsHttp.end();
        free(wBuf);

        if (!writeError && (int)written == fsSize) {
            preferences.begin("hanimat", false);
            preferences.putString("fsFwVer", fsVersion);
            preferences.end();
            installedFsVersion = fsVersion;
            restoreLogs();
            if (LittleFS.begin(false)) logResumeFileWrites();
            logMessage("Online-Update: LittleFS OK.");
            fsOk = true;
        } else {
            if (errMsg.isEmpty()) errMsg = "Unvollstaendig (" + String(written) + "/" + String(fsSize) + ")";
            recoverAfterFsUpdateFail(true, doFw && fwOk);
            abortOnlineUpdate(true, errMsg);
            return;
        }
    }

    // ── Neustart nach erfolgreichem Update ──
    if (fsOk && fwOk) {
        String doneMsg;
        if (doFs) doneMsg += " WebIF " + fsVersion;
        if (doFw) doneMsg += " Firmware " + remoteFw;
        sendTelegramMessage(trf(T_UPDATE_OK, doneMsg.c_str()));
        displayOTAMessageTFT(tr(S_SYSTEM_UPDATE), tr(S_UPD_OK), tr(S_UPD_RESTART));
        delay(1500);
        safeRestart("Online-Update");
    }
}

/** @brief Zeigt die OTA-Update-Seite an. */
void handleOTAUpdatePage() {
  // Das eigentliche HTML wird per showDashboard()-JS erzeugt, hier wird nur weitergeleitet.
  server.sendHeader("Location", "/#ota-update-section", true);
  server.send(302, "text/plain", "");
}

// =================================================================
//  DATEI-UPLOAD (Firmware bzw. WebIF)
//  Der WebServer ruft den Upload-Handler stueckweise auf (START, WRITE..., END) und erst danach
//  handleOTAUploadDone(). Ablehnungen werden hier gemerkt und dort beantwortet.
// =================================================================
static int         uploadReplyCode = 0;       // 0 = noch kein Ergebnis
static const char* uploadReplyMsg  = "";
static String      uploadReplyArg;
static bool        uploadOwnsOta   = false;   // dieser Upload hat otaUpdateInProgress gesetzt

static void uploadResultReset() {
  uploadReplyCode = 0;
  uploadReplyMsg  = "";
  uploadReplyArg  = "";
}

/** @brief Merkt das Ergebnis; der erste Fehler bleibt stehen. */
static void setUploadResult(int code, const char* msg, const String &arg = String()) {
  if (uploadReplyCode >= 400) return;
  uploadReplyCode = code;
  uploadReplyMsg  = msg;
  uploadReplyArg  = arg;
}

/** @brief Upload-Start pruefen (Anmeldung, Herkunft, Automat frei). false = nicht annehmen. */
static bool uploadMayStart(const char* what) {
  uploadResultReset();
  if (!isAuth() || !requestFromOwnPage()) return false; // Antwort (401/403) gibt handleOTAUploadDone
  const char* busy = updateBlockedReason();
  if (busy) {
    logf("OTA: %s-Upload abgelehnt: %s", what, busy);
    setUploadResult(409, busy);
    return false;
  }
  return true;
}

static void uploadTakeOta() {
  otaUpdateInProgress = true;
  uploadOwnsOta       = true;
  // loop() laeuft waehrend des Uploads nicht - Scheinpruefer selbst sperren (wie beim Online-Update)
  digitalWrite(BILL_INHIBIT_PIN, HIGH);
}

static void uploadReleaseOta() {
  if (uploadOwnsOta) otaUpdateInProgress = false;
  uploadOwnsOta = false;
}

static bool   fwUploadActive = false; // Update.begin() war erfolgreich
static size_t fwUploadBytes  = 0;

/** @brief Verarbeitet den binären Datei-Upload für OTA-Updates. */
void handleOTAFileUpload() {
  HTTPUpload& upload = server.upload();

  if (upload.status == UPLOAD_FILE_START) {
    fwUploadActive = false;
    fwUploadBytes  = 0;
    if (!uploadMayStart("Firmware")) return;
    lastActivityTimeWeb = millis();

    // Groesse vor dem Start pruefen: passt die Datei nicht in die OTA-Partition, gar nicht beginnen
    const esp_partition_t* part = esp_ota_get_next_update_partition(NULL);
    int contentLen = server.clientContentLength();
    if (part && contentLen > 0 && (size_t)contentLen > part->size + UPLOAD_OVERHEAD) {
      logf("OTA: Firmware-Upload abgelehnt - Datei zu gross (%d Bytes).", contentLen);
      setUploadResult(413, "Datei zu groß – das ist keine passende Datei für diesen Automaten.");
      return;
    }

    uploadTakeOta();
    logf("OTA: Firmware-Upload gestartet: %s", upload.filename.c_str());
    displayOTAMessageTFT(tr(S_UPD_STARTED), tr(S_UPD_DONT_SWITCH_OFF));
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
      logf("OTA: FEHLER beim Start (Update.begin, Code %d).", Update.getError());
      displayOTAMessageTFT(tr(S_UPD_FAILED), tr(S_UPD_START_FAILED), tr(S_UPD_SEE_LOG));
      setUploadResult(500, "Firmware-Update fehlgeschlagen (%1) – siehe Log.", "begin " + String(Update.getError()));
      uploadReleaseOta();
      return;
    }
    fwUploadActive = true;

  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (!fwUploadActive) return;
    feedWatchdog(); // gesamter Upload laeuft in einem einzigen handleClient()-Aufruf
    lastActivityTimeWeb = millis();
    // Erstes Byte eines ESP32-Firmware-Images ist 0xE9 - sonst (z.B. WebIF-Datei) gleich abbrechen
    if (fwUploadBytes == 0 && upload.currentSize > 0 && upload.buf[0] != 0xE9) {
      logMessage("OTA: Firmware-Upload abgelehnt - keine Firmware-Datei.");
      Update.abort();
      fwUploadActive = false;
      uploadReleaseOta();
      resetDisplayToDefault();
      setUploadResult(400, "Keine gültige Firmware-Datei – für das Web-Interface bitte „LittleFS (Web-Interface)“ wählen.");
      return;
    }
    fwUploadBytes += upload.currentSize;
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      Update.printError(Serial);
      logf("OTA: FEHLER beim Schreiben (Update.write, Code %d).", Update.getError());
      displayOTAMessageTFT(tr(S_UPD_FAILED), tr(S_UPD_WRITE_ERROR), tr(S_UPD_SEE_LOG));
      setUploadResult(500, "Firmware-Update fehlgeschlagen (%1) – siehe Log.", "write " + String(Update.getError()));
      Update.abort();
      fwUploadActive = false;
      uploadReleaseOta();
    }

  } else if (upload.status == UPLOAD_FILE_END) {
    if (fwUploadActive) {
      fwUploadActive = false;
      if (Update.end(true)) {
        logEvent("OTA: Firmware-Upload erfolgreich, Neustart.");
        displayOTAMessageTFT(tr(S_UPD_DONE), tr(S_UPD_MACHINE_RESTART));
        webReply(200, "Firmware-Update erfolgreich – der Automat startet neu.", "", "ota-update-section", REPLY_RESTART);
        delay(3000);
        safeRestart("Firmware-Upload");
      }
      Update.printError(Serial);
      logf("OTA: FEHLER beim Abschluss (Update.end, Code %d).", Update.getError());
      displayOTAMessageTFT(tr(S_UPD_FAILED), tr(S_UPD_FINISH_FAILED), tr(S_UPD_SEE_LOG));
      setUploadResult(500, "Firmware-Update fehlgeschlagen (%1) – siehe Log.", "end " + String(Update.getError()));
    }
    uploadReleaseOta();

  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    logMessage("OTA: Upload vom Browser abgebrochen.");
    if (fwUploadActive) Update.abort();
    fwUploadActive = false;
    uploadReleaseOta();
  }
}

// --- WebIF-Upload ---
static const esp_partition_t* fsUploadPart = nullptr;
static uint8_t* fsUploadBuf     = nullptr; // erst Kopf (FS_HEAD_SIZE), danach Schreibpuffer
static size_t   fsUploadBufPos  = 0;
static size_t   fsUploadWritten = 0;
static bool     fsUploadActive  = false;   // Upload wird angenommen
static bool     fsUploadErased  = false;   // Partition ist geloescht (altes WebIF weg)
static bool     fsUploadError   = false;

/** @brief Aufraeumen nach Fehler/Abbruch: Puffer frei, Dateisystem wieder nutzbar, Sperre frei. */
static void fsUploadCleanup() {
  if (fsUploadBuf) { free(fsUploadBuf); fsUploadBuf = nullptr; }
  if (fsUploadErased) {
    // Partition war schon geloescht -> neu einhaengen (formatiert notfalls), sonst bleibt das Log tot
    LittleFS.begin(true);
    restoreLogs();
    logResumeFileWrites();
  }
  fsUploadErased = false;
  fsUploadActive = false;
  uploadReleaseOta();
}

static void fsUploadFail(int code, const char* msg, const String &arg = String()) {
  fsUploadError = true;
  setUploadResult(code, msg, arg);
}

/**
 * @brief Kopf pruefen, dann (erst jetzt) die Partition loeschen und den Kopf schreiben.
 * @return false bei ungueltiger Datei oder Flash-Fehler (Ergebnis ist gesetzt).
 */
static bool fsUploadCommitHead() {
  FsImageCheck chk = checkLittleFsImage(fsUploadBuf, fsUploadBufPos);
  if (chk != FsImageCheck::OK) {
    logMessage("OTA: WebIF-Upload abgelehnt - kein LittleFS-Image, nichts geloescht.");
    resetDisplayToDefault();
    if (chk == FsImageCheck::FIRMWARE) fsUploadFail(400, "Das ist eine Firmware-Datei – bitte oben „Firmware“ wählen. Es wurde nichts verändert.");
    else                               fsUploadFail(400, "Keine gültige WebIF-Datei (LittleFS-Image) – es wurde nichts verändert.");
    return false;
  }
  logSuspendFileWrites(); // Ereignis-Log darf jetzt nicht ins Dateisystem schreiben
  backupLogs();
  LittleFS.end();
  fsUploadErased = true;
  if (esp_partition_erase_range(fsUploadPart, 0, fsUploadPart->size) != ESP_OK) {
    logMessage("OTA: WebIF FEHLER - Partition loeschen fehlgeschlagen.");
    displayOTAMessageTFT(tr(S_UPD_WEBIF_FAILED), tr(S_UPD_ERASE_FAILED), tr(S_UPD_SEE_LOG));
    fsUploadFail(500, "WebIF-Update fehlgeschlagen (%1) – siehe Log.", "erase");
    return false;
  }
  size_t toWrite = (fsUploadBufPos + 3) & ~(size_t)3;
  if (toWrite > fsUploadBufPos) memset(fsUploadBuf + fsUploadBufPos, 0xFF, toWrite - fsUploadBufPos);
  if (esp_partition_write(fsUploadPart, 0, fsUploadBuf, toWrite) != ESP_OK) {
    logMessage("OTA: WebIF FEHLER - Schreibfehler.");
    displayOTAMessageTFT(tr(S_UPD_WEBIF_FAILED), tr(S_UPD_WRITE_ERROR), tr(S_UPD_SEE_LOG));
    fsUploadFail(500, "WebIF-Update fehlgeschlagen (%1) – siehe Log.", "write");
    return false;
  }
  fsUploadWritten = fsUploadBufPos;
  fsUploadBufPos  = 0;
  return true;
}

/**
 * @brief WebIF-Version des gerade geschriebenen Images: Datei /fs_version.txt (legt
 *        tools/gzip_data.py beim Build an). Fehlt sie bei einem gz-Image (V1.6.0/1.6.1), gilt
 *        FS_VERSION dieser Firmware. Altes unkomprimiertes WebIF (<= V1.5.x) -> "" (unbekannt),
 *        damit das Online-Update das passende WebIF wieder anbietet (frueher: faelschlich FS_VERSION).
 */
static String readUploadedFsVersion() {
  LittleFS.begin(false);
  return detectFsImageVersion(String(FS_VERSION));
}

void handleOTAFileUploadFs() {
  HTTPUpload& upload = server.upload();

  if (upload.status == UPLOAD_FILE_START) {
    fsUploadActive  = false;
    fsUploadErased  = false;
    fsUploadError   = false;
    fsUploadBufPos  = 0;
    fsUploadWritten = 0;
    if (!uploadMayStart("WebIF")) return;
    lastActivityTimeWeb = millis();

    fsUploadPart = findFsPartition();
    if (!fsUploadPart) {
      logMessage("OTA: WebIF FEHLER - Partition nicht gefunden.");
      setUploadResult(500, "WebIF-Update fehlgeschlagen (%1) – siehe Log.", "partition");
      return;
    }
    // Groesse pruefen, bevor irgendetwas passiert (das Image ist so gross wie die Partition)
    int contentLen = server.clientContentLength();
    if (contentLen > 0 && (size_t)contentLen > fsUploadPart->size + UPLOAD_OVERHEAD) {
      logf("OTA: WebIF-Upload abgelehnt - Datei zu gross (%d Bytes, Partition %u).", contentLen, (unsigned)fsUploadPart->size);
      setUploadResult(413, "Datei zu groß – das ist keine passende Datei für diesen Automaten.");
      return;
    }
    fsUploadBuf = (uint8_t*)malloc(FS_HEAD_SIZE);
    if (!fsUploadBuf) {
      logMessage("OTA: WebIF FEHLER - malloc fehlgeschlagen.");
      setUploadResult(500, "WebIF-Update fehlgeschlagen (%1) – siehe Log.", "malloc");
      return;
    }
    uploadTakeOta();
    fsUploadActive = true;
    logf("OTA: WebIF-Upload gestartet: %s", upload.filename.c_str());
    displayOTAMessageTFT(tr(S_UPD_WEBIF), tr(S_UPD_DONT_SWITCH_OFF));

  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (!fsUploadActive || fsUploadError) return;
    feedWatchdog(); // gesamter Upload laeuft in einem einzigen handleClient()-Aufruf
    lastActivityTimeWeb = millis();
    size_t remaining = upload.currentSize;
    uint8_t* src = upload.buf;
    while (remaining > 0) {
      if (!fsUploadErased) {
        // Kopf sammeln, erst danach pruefen und loeschen
        size_t copy = min(remaining, FS_HEAD_SIZE - fsUploadBufPos);
        memcpy(fsUploadBuf + fsUploadBufPos, src, copy);
        fsUploadBufPos += copy; src += copy; remaining -= copy;
        if (fsUploadBufPos == FS_HEAD_SIZE && !fsUploadCommitHead()) return;
        continue;
      }
      if (fsUploadWritten + fsUploadBufPos + remaining > fsUploadPart->size) {
        logMessage("OTA: WebIF FEHLER - Datei groesser als die Partition.");
        fsUploadFail(413, "Datei zu groß – das ist keine passende Datei für diesen Automaten.");
        return;
      }
      size_t copy = min(remaining, FS_WBUF_SIZE - fsUploadBufPos);
      memcpy(fsUploadBuf + fsUploadBufPos, src, copy);
      fsUploadBufPos += copy; src += copy; remaining -= copy;
      if (fsUploadBufPos == FS_WBUF_SIZE) {
        if (esp_partition_write(fsUploadPart, fsUploadWritten, fsUploadBuf, FS_WBUF_SIZE) != ESP_OK) {
          logMessage("OTA: WebIF FEHLER - Schreibfehler.");
          displayOTAMessageTFT(tr(S_UPD_WEBIF_FAILED), tr(S_UPD_WRITE_ERROR), tr(S_UPD_SEE_LOG));
          fsUploadFail(500, "WebIF-Update fehlgeschlagen (%1) – siehe Log.", "write");
          return;
        }
        fsUploadWritten += FS_WBUF_SIZE;
        fsUploadBufPos   = 0;
      }
    }

  } else if (upload.status == UPLOAD_FILE_END) {
    if (!fsUploadActive) { uploadReleaseOta(); return; }
    // Kleine Datei: Kopf noch nicht geprueft
    if (!fsUploadError && !fsUploadErased) fsUploadCommitHead();
    if (!fsUploadError && fsUploadBufPos > 0) {
      size_t toWrite = (fsUploadBufPos + 3) & ~(size_t)3;
      memset(fsUploadBuf + fsUploadBufPos, 0xFF, toWrite - fsUploadBufPos);
      if (esp_partition_write(fsUploadPart, fsUploadWritten, fsUploadBuf, toWrite) != ESP_OK) {
        logMessage("OTA: WebIF FEHLER - Letzter Schreibfehler.");
        fsUploadFail(500, "WebIF-Update fehlgeschlagen (%1) – siehe Log.", "write");
      } else {
        fsUploadWritten += fsUploadBufPos;
        fsUploadBufPos   = 0;
      }
    }
    if (!fsUploadError) {
      if (fsUploadBuf) { free(fsUploadBuf); fsUploadBuf = nullptr; }
      String newFsVersion = readUploadedFsVersion();
      restoreLogs();
      if (LittleFS.begin(false)) logResumeFileWrites();
      preferences.begin("hanimat", false);
      preferences.putString("fsFwVer", newFsVersion);
      preferences.end();
      installedFsVersion = newFsVersion;
      logEventf("OTA: WebIF-Upload erfolgreich (%s, %u Bytes), Neustart.", newFsVersion.c_str(), (unsigned)fsUploadWritten);
      displayOTAMessageTFT(tr(S_UPD_WEBIF), tr(S_UPD_SUCCESS), tr(S_UPD_RESTART));
      webReply(200, "WebIF-Update erfolgreich – der Automat startet neu.", "", "ota-update-section", REPLY_RESTART);
      delay(2000);
      safeRestart("WebIF-Upload");
    }
    fsUploadCleanup();

  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    logMessage("OTA: WebIF-Upload abgebrochen.");
    fsUploadCleanup();
    fsUploadError = false;
  }
}


/**
 * @brief Abschluss eines Datei-Uploads: Ergebnis an das Webif (JSON fuer app.js, sonst kurze
 *        Seite mit Weiterleitung zur Update-Seite). Bei Erfolg ist der Automat schon im Neustart.
 */
void handleOTAUploadDone() {
  if (!requireAuth()) return; // 401 bzw. 403 (CSRF) - der Upload wurde dann gar nicht angenommen
  if (uploadReplyCode == 0) {
    webReply(400, "Keine Datei empfangen.", "", "ota-update-section");
    return;
  }
  webReply(uploadReplyCode, uploadReplyMsg, uploadReplyArg, "ota-update-section");
  uploadResultReset();
}
