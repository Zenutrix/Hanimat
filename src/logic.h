#pragma once
// =================================================================
//  REINE RECHENLOGIK (ohne Hardware, ohne globale Variablen)
//  Wird von der Firmware benutzt UND in test/test_logic geprueft. Hier nur Funktionen ablegen,
//  die allein aus ihren Parametern rechnen - dann sind sie testbar.
// =================================================================
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

enum class PaymentMethod { CASH, SUMUP, PICKUP, MIXED, MANUAL }; // MIXED = Karte + Rest bar/Gutschrift, MANUAL = Gutschrift

/** @brief Wie ein Verkauf bezahlt wurde: Anteile in Cent und daraus die Zahlungsart. */
struct SaleSplit {
  int cardCents;
  int manualCents;
  int cashCents;
  PaymentMethod method;
};

/**
 * @brief Teilt einen Verkauf auf die Herkunft des Guthabens auf.
 *        Verbrauchsreihenfolge: Karte, dann Gutschrift (manuelles Guthaben), dann Bargeld.
 *        Zahlungsart: Karte beteiligt -> SUMUP (nur Karte) bzw. MIXED; sonst Gutschrift beteiligt
 *        -> MANUAL; sonst CASH.
 */
inline SaleSplit splitSalePayment(int saleCents, int cardCreditCents, int manualCreditCents) {
  SaleSplit s;
  if (saleCents < 0) saleCents = 0;
  if (cardCreditCents < 0) cardCreditCents = 0;
  if (manualCreditCents < 0) manualCreditCents = 0;
  s.cardCents   = cardCreditCents < saleCents ? cardCreditCents : saleCents;
  int rest      = saleCents - s.cardCents;
  s.manualCents = manualCreditCents < rest ? manualCreditCents : rest;
  s.cashCents   = rest - s.manualCents;
  if (s.cardCents > 0)        s.method = (s.cardCents < saleCents) ? PaymentMethod::MIXED : PaymentMethod::SUMUP;
  else if (s.manualCents > 0) s.method = PaymentMethod::MANUAL;
  else                        s.method = PaymentMethod::CASH;
  return s;
}

/**
 * @brief Haelt die Herkunfts-Anteile gueltig: Karte + Gutschrift koennen nie mehr sein als das
 *        Guthaben selbst und nie negativ.
 */
inline void clampCreditOrigins(int creditCents, int &cardCents, int &manualCents) {
  if (creditCents < 0) creditCents = 0;
  if (cardCents > creditCents) cardCents = creditCents;
  if (cardCents < 0) cardCents = 0;
  if (manualCents > creditCents - cardCents) manualCents = creditCents - cardCents;
  if (manualCents < 0) manualCents = 0;
}

/**
 * @brief Liest einen Euro-Betrag ("5", "5.50", "5,50", " 2,05 ", auch negativ) als Cent.
 * @return false bei leer, ungueltig oder ausserhalb [loCents, hiCents] (Toleranz 0,5 Cent).
 */
inline bool parseEuroCents(const char* text, long loCents, long hiCents, long &outCents) {
  if (!text) return false;
  while (isspace((unsigned char)*text)) text++;
  char buf[24];
  size_t n = 0;
  for (; *text && n < sizeof(buf) - 1; text++) buf[n++] = (*text == ',') ? '.' : *text;
  if (*text) return false; // zu lang
  while (n > 0 && isspace((unsigned char)buf[n - 1])) n--;
  buf[n] = '\0';
  if (n == 0) return false;
  char *end = nullptr;
  double eur = strtod(buf, &end);
  if (*end != '\0' || !isfinite(eur)) return false;
  double cents = eur * 100.0;
  if (cents < (double)loCents - 0.5 || cents > (double)hiCents + 0.5) return false;
  outCents = lround(cents);
  return true;
}

// -----------------------------------------------------------------
//  VERSIONSVERGLEICH (Online-Update)
// -----------------------------------------------------------------

/**
 * @brief Zerlegt "V1.6.2", "V1.6.2-ec" oder "V1.6.2-fs1" in 5 Zahlen: bis zu 4 Stellen
 *        (fehlende = 0) und an Position 4 die Zahl am Ende eines Zusatzes ("-fs1" -> 1).
 *        Ein Zusatz ohne Zahl am Ende ("-ec" = Variante) zaehlt als 0.
 * @return false, wenn die Angabe nicht lesbar ist (leer, keine Zahl, Fremdzeichen).
 */
inline bool parseVersionParts(const char* s, long out[5]) {
  if (!s) return false;
  for (int i = 0; i < 5; i++) out[i] = 0;
  while (isspace((unsigned char)*s)) s++;
  if (*s == 'V' || *s == 'v') s++;
  int n = 0;
  for (;;) {
    if (n >= 4 || !isdigit((unsigned char)*s)) return false;
    char *end = nullptr;
    long v = strtol(s, &end, 10);
    if (v < 0 || v > 99999 || end - s > 5) return false;
    out[n++] = v;
    s = end;
    if (*s != '.') break;
    s++;
  }
  if (*s == '-') {
    s++;
    if (!isalnum((unsigned char)*s)) return false;
    const char* digits = nullptr; // Beginn der letzten Ziffernfolge
    for (; isalnum((unsigned char)*s); s++) {
      if (isdigit((unsigned char)*s)) { if (!digits) digits = s; }
      else digits = nullptr;
    }
    if (digits) {
      if (s - digits > 5) return false;
      out[4] = strtol(digits, nullptr, 10);
    }
  }
  while (isspace((unsigned char)*s)) s++;
  return *s == '\0';
}

/**
 * @brief Prueft und normalisiert einen Netzwerknamen (WLAN-Hostname / mDNS "<name>.local").
 *        Leerzeichen am Rand werden entfernt, Grossbuchstaben klein geschrieben.
 *        Gueltig: 1-32 Zeichen, nur a-z, 0-9 und '-', nicht mit '-' am Anfang/Ende.
 * @param out Puffer fuer den normalisierten Namen (mind. 33 Byte); nur bei true gueltig.
 */
inline bool normalizeHostname(const char* in, char* out, size_t outLen) {
  if (!in || !out || outLen < 2) return false;
  while (isspace((unsigned char)*in)) in++;
  size_t len = strlen(in);
  while (len > 0 && isspace((unsigned char)in[len - 1])) len--;
  if (len < 1 || len > 32 || len >= outLen) return false;
  for (size_t i = 0; i < len; i++) {
    char c = (char)tolower((unsigned char)in[i]);
    bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
    if (!ok) return false;
    out[i] = c;
  }
  out[len] = '\0';
  return out[0] != '-' && out[len - 1] != '-';
}

/**
 * @brief Ist 'remote' neuer als 'local'? Nur dann wird ein Update angeboten/ausgefuehrt.
 *        Unlesbare Online-Version -> false (kein Update). Unlesbare lokale Version (z.B. leer
 *        nach Werksreset) -> true, sofern die Online-Version lesbar ist.
 */
inline bool isNewerVersion(const char* remote, const char* local) {
  long r[5], l[5];
  if (!parseVersionParts(remote, r)) return false;
  if (!parseVersionParts(local, l)) return true;
  for (int i = 0; i < 5; i++) {
    if (r[i] != l[i]) return r[i] > l[i];
  }
  return false;
}

/** @brief Service-PIN (Service-Menue am Automaten): genau 4 Ziffern. */
inline bool isValidServicePin(const char* pin) {
  if (!pin || strlen(pin) != 4) return false;
  for (int i = 0; i < 4; i++) {
    if (pin[i] < '0' || pin[i] > '9') return false;
  }
  return true;
}
