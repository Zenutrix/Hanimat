#pragma once
// =================================================================
//  FERNZUGRIFF UEBER WIREGUARD
//  Der Automat verbindet sich als Client mit dem WireGuard-Server des Betreibers. Danach ist das
//  Webif ueber die Tunnel-IP erreichbar (z.B. http://10.8.0.2). Nur das VPN-Netz laeuft durch den
//  Tunnel - SumUp, Telegram, NTP und Updates gehen weiter direkt ueber das WLAN.
//
//  Ablauf in einem eigenen Task (niedrige Prioritaet, blockiert weder loop() noch den Netzwerk-Task):
//  gueltige Uhrzeit abwarten (der Server lehnt Handshakes mit rueckwaerts laufender Zeit ab) ->
//  Server-Namen aufloesen -> Tunnel-Schnittstelle anlegen -> alle 5 s den Zustand pruefen.
//  Einstellungen aendern startet den Automaten neu (kein Abbau zur Laufzeit noetig).
// =================================================================
#include <Arduino.h>

enum class WgState : uint8_t {
  OFF,        // ausgeschaltet
  WAIT_WIFI,  // eingeschaltet, WLAN noch ohne IP
  WAIT_TIME,  // warte auf NTP-Uhrzeit
  RESOLVING,  // Server-Name wird aufgeloest
  CONNECTING, // Handshake laeuft / Verbindung verloren
  UP,         // Verbindung steht
  ERROR       // Einstellungen unvollstaendig oder Tunnel konnte nicht starten
};

struct WgStatus {
  WgState     state;
  uint32_t    endpointIp;   // aufgeloeste Server-IP (lwIP-Byte-Reihenfolge, 0 = unbekannt)
  uint16_t    endpointPort;
  time_t      upSince;      // Uhrzeit des Verbindungsaufbaus (0 = nicht verbunden)
  const char* error;        // deutscher Text (Webif-Uebersetzungsschluessel), "" = keiner
};

/** @brief Einstellungen pruefen und Ausgangszustand setzen (nach loadSettings()). */
void wgTunnelInit();

/**
 * @brief Startet den Tunnel-Task einmalig, sobald das WLAN (STA) eine IP hat. Aus loop() aufrufen;
 *        weitere Aufrufe (WLAN-Reconnect) tun nichts - die Schnittstelle bleibt bestehen.
 */
void wgTunnelStart();

/** @brief Aktueller Zustand (Kopie, aus jedem Task lesbar). */
WgStatus wgTunnelStatus();

/** @brief Oeffentlicher Schluessel zum gespeicherten privaten Schluessel ("" wenn keiner). */
String wgTunnelPublicKey();

/** @brief Nach einer Aenderung von wgPrivateKey den angezeigten oeffentlichen Schluessel neu berechnen. */
void wgTunnelKeyChanged();

/** @brief true, wenn s ein WireGuard-Schluessel ist (Base64, 44 Zeichen, genau 32 Byte). */
bool wgIsValidKey(const String &s);

/** @brief Server-Name: 1-63 Zeichen A-Z, a-z, 0-9, "." und "-" (nicht am Anfang/Ende) - oder eine IP. */
bool wgIsValidHost(const String &s);

/** @brief Tunnel-IP gueltig fuer das VPN-Netz /prefix (keine Netz-/Broadcast-Adresse)? */
bool wgIsValidAddress(const String &ip, int prefix);

/** @brief Erzeugt einen neuen privaten Schluessel (Base64) aus dem Hardware-Zufallsgenerator. */
String wgGeneratePrivateKey();

/** @brief Fehlt etwas fuer den Tunnel? nullptr = vollstaendig, sonst deutscher Hinweis. */
const char* wgConfigProblem();
