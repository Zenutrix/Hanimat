// =================================================================
//  FERNZUGRIFF UEBER WIREGUARD (siehe wg_tunnel.h)
//
//  Bewusst NICHT die Klasse WireGuard der Bibliothek: die setzt die Tunnel-Schnittstelle als
//  lwIP-Standardroute (dann liefe SumUp/Telegram/NTP durch den Tunnel), erlaubt 0.0.0.0/0 und
//  blockiert bis zu 10 s auf DNS. Hier wird die C-Schnittstelle direkt benutzt:
//  - Netzmaske = VPN-Netz (z.B. /24): lwIP schickt nur Pakete in dieses Netz (und Antworten mit
//    der Tunnel-IP als Absender) ueber den Tunnel, alles andere bleibt auf dem WLAN.
//  - Alle lwIP-Aufrufe laufen per tcpip_api_call() im lwIP-Task (lwIP ist nicht thread-sicher).
//  - Handshake-Wiederholung und Keepalive erledigt der Timer der Bibliothek selbst.
// =================================================================
#include "wg_tunnel.h"
#include <WiFi.h>
#include <time.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <lwip/netdb.h>
#include <lwip/netif.h>
#include <lwip/ip.h>
#include <lwip/tcpip.h>
#include <lwip/priv/tcpip_priv.h>
extern "C" {
#include "wireguardif.h"
#include "wireguard-platform.h"
#include "wireguard.h"
#include "crypto.h"
}
#include "state.h"
#include "log.h"

static const uint32_t      WG_TASK_STACK        = 6144;
static const time_t        WG_MIN_VALID_EPOCH   = 1700000000;              // Nov. 2023: Uhrzeit ist per NTP gestellt
static const unsigned long WG_TIME_LOG_AFTER_MS = 2UL * 60UL * 1000UL;     // erst dann ins Ereignis-Log
static const unsigned long WG_CHECK_MS          = 5000;                    // Zustand pruefen
static const unsigned long WG_REDNS_AFTER_MS    = 3UL * 60UL * 1000UL;     // so lange getrennt -> Name neu aufloesen (DynDNS)
static const unsigned long WG_DNS_RETRY_MIN_MS  = 5000;
static const unsigned long WG_DNS_RETRY_MAX_MS  = 5UL * 60UL * 1000UL;

// Fehlertexte: deutsch mit Umlauten, dienen im Webif als Uebersetzungs-Schluessel
static const char* const WG_ERR_START   = "Tunnel konnte nicht gestartet werden.";
static const char* const WG_ERR_DNS     = "Server-Adresse nicht auflösbar, neuer Versuch läuft.";

// --- Zustand fuer das Webif (Task schreibt, loop() liest) ---
static portMUX_TYPE  wgMux    = portMUX_INITIALIZER_UNLOCKED;
static WgStatus      wgStatus = { WgState::OFF, 0, 0, 0, "" };
static TaskHandle_t  wgTask   = nullptr;
static char          wgPubKeyCache[48] = "";

// --- Kopie der Einstellungen fuer den Task (die String-Variablen gehoeren dem loop()-Task) ---
struct WgConfig {
  char     privKey[48];
  char     peerPub[48];
  char     host[64];
  uint32_t addr;      // lwIP-Byte-Reihenfolge
  uint32_t mask;
  uint16_t port;
  uint16_t keepalive;
};
static WgConfig wgCfg;

// --- lwIP-Schnittstelle (nur im lwIP-Task anfassen) ---
static struct netif wgNetif;
static struct netif *wgNetifPtr = nullptr;
static uint8_t      wgPeerIndex = WIREGUARDIF_INVALID_INDEX;

static void setState(WgState s, const char* err = "") {
  portENTER_CRITICAL(&wgMux);
  wgStatus.state = s;
  wgStatus.error = err;
  if (s != WgState::UP) wgStatus.upSince = 0;
  portEXIT_CRITICAL(&wgMux);
}

WgStatus wgTunnelStatus() {
  portENTER_CRITICAL(&wgMux);
  WgStatus copy = wgStatus;
  portEXIT_CRITICAL(&wgMux);
  return copy;
}

// =================================================================
//  SCHLUESSEL & PRUEFUNG
// =================================================================

bool wgIsValidKey(const String &s) {
  if (s.length() != 44 || s[43] != '=') return false;
  uint8_t key[WIREGUARD_PUBLIC_KEY_LEN];
  size_t len = sizeof(key);
  return wireguard_base64_decode(s.c_str(), key, &len) && len == sizeof(key);
}

bool wgIsValidHost(const String &s) {
  if (s.length() == 0 || s.length() > 63) return false;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (!isalnum((unsigned char)c) && c != '.' && c != '-') return false;
  }
  char first = s[0], last = s[s.length() - 1];
  return first != '.' && first != '-' && last != '.' && last != '-';
}

bool wgIsValidAddress(const String &ip, int prefix) {
  IPAddress a;
  if (prefix < RANGE_WG_PREFIX.lo || prefix > RANGE_WG_PREFIX.hi) return false;
  if (!a.fromString(ip)) return false;
  uint32_t v    = ((uint32_t)a[0] << 24) | ((uint32_t)a[1] << 16) | ((uint32_t)a[2] << 8) | (uint32_t)a[3];
  uint32_t mask = 0xFFFFFFFFUL << (32 - prefix);
  uint32_t host = v & ~mask;
  return v != 0 && host != 0 && host != ~mask; // nicht Netz- oder Broadcast-Adresse
}

const char* wgConfigProblem() {
  if (!wgIsValidAddress(wgAddress, wgPrefix)) return "Tunnel-IP fehlt oder ist ungültig.";
  if (!wgIsValidHost(wgEndpointHost))         return "Server (Host) fehlt oder ist ungültig.";
  if (!wgIsValidKey(wgPeerPublicKey))         return "Server-Public-Key fehlt oder ist ungültig.";
  if (!wgIsValidKey(wgPrivateKey))            return "Eigener privater Schlüssel fehlt – bitte Schlüsselpaar erzeugen.";
  return nullptr;
}

/** @brief Oeffentlichen Schluessel aus dem privaten berechnen (X25519 mit Basispunkt 9). */
static bool derivePublicKey(const String &privB64, char *out, size_t outLen) {
  uint8_t priv[WIREGUARD_PRIVATE_KEY_LEN], pub[WIREGUARD_PUBLIC_KEY_LEN];
  static const uint8_t basepoint[32] = { 9 };
  size_t len = sizeof(priv);
  if (!wgIsValidKey(privB64) || !wireguard_base64_decode(privB64.c_str(), priv, &len)) return false;
  wireguard_x25519(pub, priv, basepoint);
  memset(priv, 0, sizeof(priv));
  size_t outSize = outLen;
  return wireguard_base64_encode(pub, sizeof(pub), out, &outSize);
}

String wgGeneratePrivateKey() {
  uint8_t key[WIREGUARD_PRIVATE_KEY_LEN];
  esp_fill_random(key, sizeof(key)); // Hardware-Zufallsgenerator (bei aktivem WLAN echter Zufall)
  key[0]  &= 248;                    // Clamping nach Curve25519
  key[31] &= 127;
  key[31] |= 64;
  char b64[48];
  size_t outSize = sizeof(b64);
  bool ok = wireguard_base64_encode(key, sizeof(key), b64, &outSize);
  memset(key, 0, sizeof(key));
  return ok ? String(b64) : String();
}

void wgTunnelKeyChanged() {
  if (!derivePublicKey(wgPrivateKey, wgPubKeyCache, sizeof(wgPubKeyCache))) wgPubKeyCache[0] = '\0';
}

String wgTunnelPublicKey() {
  return String(wgPubKeyCache);
}

// =================================================================
//  LWIP-AUFRUFE (laufen im lwIP-Task)
// =================================================================
enum class WgOp : uint8_t { BRING_UP, QUERY, SET_ENDPOINT };
struct WgCall {
  struct tcpip_api_call_data base; // muss vorne stehen (lwIP castet darauf)
  WgOp      op;
  ip_addr_t ip;     // BRING_UP/SET_ENDPOINT: Server-IP, QUERY: aktuelle Gegenstelle
  uint16_t  port;
  bool      up;
};

static err_t wgCallFn(struct tcpip_api_call_data *data) {
  WgCall *c = (WgCall*)data;
  switch (c->op) {
    case WgOp::BRING_UP: {
      // Init-Daten nur waehrend netif_add() noetig (der Schluessel wird dort dekodiert)
      struct wireguardif_init_data init = {};
      init.private_key = wgCfg.privKey;
      init.listen_port = 0;          // beliebiger lokaler Port - der Automat ist nur Client
      init.bind_netif  = nullptr;    // Weg zum Server ueber die normale Routing-Tabelle (WLAN)
      ip4_addr_t addr, mask, gw;
      ip4_addr_set_u32(&addr, wgCfg.addr);
      ip4_addr_set_u32(&mask, wgCfg.mask);
      ip4_addr_set_u32(&gw, 0);
      memset(&wgNetif, 0, sizeof(wgNetif));
      wgNetifPtr = netif_add(&wgNetif, &addr, &mask, &gw, &init, &wireguardif_init, &ip_input);
      if (!wgNetifPtr) return ERR_IF;
      // KEIN netif_set_default(): nur das VPN-Netz soll durch den Tunnel
      netif_set_up(wgNetifPtr);

      struct wireguardif_peer peer;
      wireguardif_peer_init(&peer);
      peer.public_key    = wgCfg.peerPub;
      peer.preshared_key = nullptr;
      ip_addr_set_ip4_u32(&peer.allowed_ip, wgCfg.addr & wgCfg.mask); // nur das VPN-Netz
      ip_addr_set_ip4_u32(&peer.allowed_mask, wgCfg.mask);
      peer.endpoint_ip  = c->ip;
      peer.endport_port = c->port;
      peer.keep_alive   = wgCfg.keepalive;
      if (wireguardif_add_peer(wgNetifPtr, &peer, &wgPeerIndex) != ERR_OK ||
          wgPeerIndex == WIREGUARDIF_INVALID_INDEX) return ERR_ARG;
      return wireguardif_connect(wgNetifPtr, wgPeerIndex);
    }
    case WgOp::QUERY: {
      if (!wgNetifPtr) return ERR_IF;
      c->up = (wireguardif_peer_is_up(wgNetifPtr, wgPeerIndex, &c->ip, &c->port) == ERR_OK);
      return ERR_OK;
    }
    case WgOp::SET_ENDPOINT: {
      if (!wgNetifPtr) return ERR_IF;
      err_t e = wireguardif_update_endpoint(wgNetifPtr, wgPeerIndex, &c->ip, c->port);
      // connect() uebernimmt die neue Adresse auch fuer die naechsten Handshakes
      return (e == ERR_OK) ? wireguardif_connect(wgNetifPtr, wgPeerIndex) : e;
    }
  }
  return ERR_ARG;
}

static err_t wgCall(WgCall &c) {
  return tcpip_api_call(wgCallFn, &c.base);
}

// =================================================================
//  TASK
// =================================================================

/** @brief Server-Namen aufloesen (blockiert einige Sekunden, nur im Tunnel-Task). */
static bool resolveHost(const char *host, uint32_t &ipOut) {
  struct addrinfo hints = {};
  hints.ai_family = AF_INET;
  struct addrinfo *res = nullptr;
  if (lwip_getaddrinfo(host, nullptr, &hints, &res) != 0 || !res) return false;
  ipOut = ((struct sockaddr_in*)res->ai_addr)->sin_addr.s_addr;
  lwip_freeaddrinfo(res);
  return ipOut != 0;
}

static void setEndpoint(uint32_t ip, uint16_t port) {
  portENTER_CRITICAL(&wgMux);
  wgStatus.endpointIp   = ip;
  wgStatus.endpointPort = port;
  portEXIT_CRITICAL(&wgMux);
}

static void wgTaskMain(void*) {
  // 1. Gueltige Uhrzeit abwarten: der Handshake enthaelt einen Zeitstempel, den der Server nur
  //    akzeptiert, wenn er groesser ist als der letzte (nach dem Boot ohne NTP: 1970).
  setState(WgState::WAIT_TIME);
  unsigned long waitStart = millis();
  bool timeLogged = false;
  while (time(nullptr) < WG_MIN_VALID_EPOCH) {
    if (!timeLogged && millis() - waitStart > WG_TIME_LOG_AFTER_MS) {
      logEvent("WireGuard: Warte auf gueltige Uhrzeit (NTP) - Tunnel startet danach.");
      timeLogged = true;
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }

  // 2. Server-Namen aufloesen - nie aufgeben (Router/Internet evtl. noch nicht da)
  setState(WgState::RESOLVING);
  uint32_t ip = 0;
  unsigned long retryMs = WG_DNS_RETRY_MIN_MS;
  bool dnsLogged = false;
  while (!resolveHost(wgCfg.host, ip)) {
    setState(WgState::RESOLVING, WG_ERR_DNS);
    if (!dnsLogged) {
      logf("WireGuard: Server '%s' nicht aufloesbar, neuer Versuch laeuft.", wgCfg.host);
      dnsLogged = true;
    }
    vTaskDelay(pdMS_TO_TICKS(retryMs));
    retryMs = min(retryMs * 2, WG_DNS_RETRY_MAX_MS);
  }
  setEndpoint(ip, wgCfg.port);

  // 3. Schnittstelle + Gegenstelle anlegen
  wireguard_platform_init(); // Zufallsgenerator der Bibliothek (Sitzungsschluessel)
  WgCall c = {};
  c.op = WgOp::BRING_UP;
  ip_addr_set_ip4_u32(&c.ip, ip);
  c.port = wgCfg.port;
  if (wgCall(c) != ERR_OK) {
    logEvent("WireGuard: Tunnel konnte nicht gestartet werden.");
    setState(WgState::ERROR, WG_ERR_START);
    wgTask = nullptr;
    vTaskDelete(nullptr);
    return;
  }
  setState(WgState::CONNECTING);
  logf("WireGuard: Tunnel %s gestartet, verbinde mit %s:%u.", IPAddress(wgCfg.addr).toString().c_str(),
       IPAddress(ip).toString().c_str(), (unsigned)wgCfg.port);

  // 4. Ueberwachen
  bool up = false;
  unsigned long downSince = millis();
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(WG_CHECK_MS));
    WgCall q = {};
    q.op = WgOp::QUERY;
    if (wgCall(q) != ERR_OK) continue;

    if (q.up && !up) {
      up = true;
      uint32_t peerIp = ip_addr_get_ip4_u32(&q.ip);
      setEndpoint(peerIp, q.port);
      portENTER_CRITICAL(&wgMux);
      wgStatus.state   = WgState::UP;
      wgStatus.error   = "";
      wgStatus.upSince = time(nullptr);
      portEXIT_CRITICAL(&wgMux);
      logEventf("WireGuard verbunden (Server %s:%u, Tunnel-IP %s).", IPAddress(peerIp).toString().c_str(),
                (unsigned)q.port, IPAddress(wgCfg.addr).toString().c_str());
    } else if (!q.up && up) {
      up = false;
      downSince = millis();
      setState(WgState::CONNECTING);
      logEvent("WireGuard getrennt - verbinde neu.");
    }

    // Lange keine Verbindung: Server-IP koennte sich geaendert haben (DynDNS) -> neu aufloesen
    if (!up && millis() - downSince > WG_REDNS_AFTER_MS) {
      downSince = millis();
      uint32_t newIp = 0;
      if (WiFi.status() == WL_CONNECTED && resolveHost(wgCfg.host, newIp) && newIp != ip) {
        WgCall u = {};
        u.op = WgOp::SET_ENDPOINT;
        ip_addr_set_ip4_u32(&u.ip, newIp);
        u.port = wgCfg.port;
        if (wgCall(u) == ERR_OK) {
          logf("WireGuard: Neue Server-Adresse %s.", IPAddress(newIp).toString().c_str());
          ip = newIp;
          setEndpoint(ip, wgCfg.port);
        }
      }
    }
  }
}

// =================================================================
//  START
// =================================================================

void wgTunnelInit() {
  wgTunnelKeyChanged();
  if (!wgEnabled) {
    setState(WgState::OFF);
    return;
  }
  const char *problem = wgConfigProblem();
  if (problem) {
    logEvent("WireGuard: Eingeschaltet, aber Einstellungen unvollstaendig - Tunnel startet nicht.");
    setState(WgState::ERROR, problem); // Hinweis, was fehlt, steht im Webif
    return;
  }
  setState(WgState::WAIT_WIFI);
}

void wgTunnelStart() {
  static bool started = false; // nur einmal pro Boot: die Schnittstelle uebersteht WLAN-Reconnects
  if (started || wgTunnelStatus().state != WgState::WAIT_WIFI) return;
  started = true;

  IPAddress a;
  a.fromString(wgAddress);
  strlcpy(wgCfg.privKey, wgPrivateKey.c_str(),    sizeof(wgCfg.privKey));
  strlcpy(wgCfg.peerPub, wgPeerPublicKey.c_str(), sizeof(wgCfg.peerPub));
  strlcpy(wgCfg.host,    wgEndpointHost.c_str(),  sizeof(wgCfg.host));
  wgCfg.addr      = (uint32_t)a; // IPAddress liefert bereits lwIP-Byte-Reihenfolge
  wgCfg.mask      = lwip_htonl(0xFFFFFFFFUL << (32 - wgPrefix));
  wgCfg.port      = (uint16_t)wgPort;
  wgCfg.keepalive = (uint16_t)wgKeepalive;

  // Niedrige Prioritaet, Kern 0 (wie WLAN-Stack und Netzwerk-Task); wartet fast nur
  if (xTaskCreatePinnedToCore(wgTaskMain, "wg", WG_TASK_STACK, nullptr, 1, &wgTask, 0) != pdPASS) {
    wgTask = nullptr;
    logEvent("WireGuard: Task konnte nicht gestartet werden (zu wenig Speicher).");
    setState(WgState::ERROR, WG_ERR_START);
  }
}
