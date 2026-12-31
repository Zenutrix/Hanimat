// =================================================================
//  SERVICE-MENUE AM AUTOMATEN (siehe service.h)
// =================================================================
#include "service.h"
#include "state.h"
#include "log.h"
#include "util.h"
#include "i18n.h"
#include "audio.h"
#include "display.h"
#include "keypad.h"
#include "network.h"
#include "relay.h"
#include "slots.h"
#include "settings.h"
#include "status.h"

static constexpr unsigned long SVC_IDLE_TIMEOUT_MS = 10UL * 60UL * 1000UL; // ohne Taste -> Ende
static constexpr int           SVC_PIN_MAX_FAILS   = 5;
static constexpr unsigned long SVC_PIN_LOCK_MS     = 5UL * 60UL * 1000UL;
static constexpr unsigned long SVC_PROGRESS_MS     = 100;                  // Fortschrittsbalken

enum class St : uint8_t { OFF, PIN, MENU, ENTRY, DONE, LOCKVIEW, CONFIRM_ALL, NOTICE, OPENING, SEQ,
                          CASH_CONFIRM, TILES, PROBLEMS, CODE_ASK, CODE_ENTRY, CODE_DONE };
enum class Act : uint8_t { REFILL, OPEN, LOCK };
enum class DoneNext : uint8_t { MENU, ENTRY, AFTER_SEQ }; // was nach dem Erfolgs-Screen kommt

static St            st = St::OFF;
static Act           action = Act::REFILL;
static DoneNext      doneNext = DoneNext::MENU;
static InputBuffer<3> input;
static InputBuffer<4> pinBuf;
static InputBuffer<4> codeBuf;   // neuer Abhol-Code (sichtbar, die Vertretung gibt ihn weiter)
static int           codeSlot = -1;
static char          statusText[64];
static uint8_t       statusStyle = MSG_MUTED;
static bool          entered = false;     // PIN geschafft bzw. keine PIN -> Zusammenfassung beim Ende
static unsigned long startMs = 0, lastKeyMs = 0, lastProgressMs = 0;
static int           cntRefilled = 0, cntLocked = 0, cntUnlocked = 0, cntOpened = 0;
static int           lockSlot = -1;
static int           openSlot = -1;       // laufende Einzel-Oeffnung (Fach oder Geldfach)
static unsigned long openStart = 0;
static int           seqTotal = 0, seqShown = -1;
static bool          seqAborted = false;
static int           tilePage = 0;

// PIN-Sperre nur im RAM (nach einem Neustart wieder frei)
static int           pinFails = 0;
static bool          pinLockActive = false;
static unsigned long pinLockStart = 0;

bool serviceMenuActive() { return st != St::OFF; }

SvcSlot serviceSlotState(int slot) {
  if (isCashSlot(slot))      return SvcSlot::CASH;
  if (slotLocked[slot])      return SvcSlot::LOCKED;
  if (slotIsPickup[slot])    return SvcSlot::PICKUP;
  if (!slotAvailable[slot])  return SvcSlot::EMPTY;
  return SvcSlot::READY;
}

static int countState(SvcSlot s) {
  int n = 0;
  for (int i = 0; i < activeSlots; i++) if (serviceSlotState(i) == s) n++;
  return n;
}

/** @brief Konkreter Hinweis, warum ein Fach nur im Webif bedient wird (Geldfach oder Abholfach). */
static String onlyWebifMsg(int slot) {
  return isCashSlot(slot) ? trf(S_SVC_IS_CASH_FMT, slot + 1) : trf(S_SVC_IS_PICKUP_FMT, slot + 1);
}

static bool cashItemVisible() { return serviceMenuCashAllowed && cashSlotIndex >= 0 && cashSlotIndex < activeSlots; }

/** @brief Kauf, Kartenzahlung, Ausgabe, Update oder Relais-Test laufen -> kein Service-Start. */
static bool machineBusy() {
  return dispenseJob.active || isSumUpTransactionActive || netSumUpBusy() || otaUpdateInProgress ||
         currentSystemState == CurrentSystemState::OTA_UPDATE || relayTestsActive();
}

static unsigned long pinLockRemainingMs() {
  if (!pinLockActive) return 0;
  unsigned long el = millis() - pinLockStart;
  if (el >= SVC_PIN_LOCK_MS) { pinLockActive = false; return 0; }
  return SVC_PIN_LOCK_MS - el;
}

static size_t maxDigits() { return activeSlots > 99 ? 3 : 2; }

static String rangeStr() {
  char buf[12];
  snprintf(buf, sizeof(buf), "1\xE2\x80\x93%d", activeSlots);
  return buf;
}

// ─── Anzeigen ──────────────────────────────────────────────────────────
static void showPin(const char *caption, bool warn) {
  displayServicePin((int)pinBuf.length(), caption, warn);
}

static void showMenu() {
  st = St::MENU;
  displayServiceMenu(cashItemVisible());
}

static const char *actionTitle() {
  return tr(action == Act::REFILL ? S_SVC_M_REFILL : action == Act::OPEN ? S_SVC_M_OPEN : S_SVC_M_LOCK);
}

static void setStatus(const char *text, uint8_t style) {
  strlcpy(statusText, text, sizeof(statusText));
  statusStyle = style;
}
static void setStatus(const String &text, uint8_t style) { setStatus(text.c_str(), style); }

static void showInput() {
  st = St::ENTRY;
  char kick[64];
  snprintf(kick, sizeof(kick), tr(S_SVC_KICK_FMT), actionTitle());
  const char *act = tr(action == Act::REFILL ? S_KEY_REFILL : action == Act::OPEN ? S_KEY_OPEN : S_KEY_CONFIRM);
  displayServiceInput(kick, input.c_str(), statusText, statusStyle, act, input.length() > 0);
}

/** @brief Zustand der eingegebenen Nummer in der Statuszeile ("Fach 5 · Leer"). */
static void statusForInput() {
  if (input.isEmpty()) { setStatus(tr(S_SVC_ENTER_SLOT), MSG_MUTED); return; }
  int n = input.toInt();
  if (n < 1 || n > activeSlots) { setStatus(trf(S_SVC_INVALID_FMT, activeSlots), MSG_WARN); return; }
  int s = n - 1;
  switch (serviceSlotState(s)) {
    case SvcSlot::CASH:
    case SvcSlot::PICKUP: setStatus(onlyWebifMsg(s), MSG_MUTED); break;
    case SvcSlot::LOCKED: setStatus(trf(S_SVC_ST_LOCKED_FMT, n), MSG_MUTED); break;
    case SvcSlot::EMPTY:  setStatus(trf(S_SVC_ST_EMPTY_FMT, n), MSG_WARN); break;
    case SvcSlot::READY:  setStatus(trf(S_SVC_ST_READY_FMT, n), MSG_OK); break;
  }
  if (slotIsPickup[s] && !isCashSlot(s)) {
    // Abholfach: nur einzeln auffuellen (braucht einen im Webif gesetzten Code), sonst nur im Webif
    if (action != Act::REFILL)       setStatus(onlyWebifMsg(s), MSG_MUTED);
    else if (slotLocked[s])          setStatus(trf(S_SVC_ST_LOCKED_FMT, n), MSG_MUTED);
    else if (isPickupSlotEmpty(s))   setStatus(trf(S_SVC_PICKUP_NO_CODE_FMT, n), MSG_WARN);
    else if (!slotAvailable[s])      setStatus(trf(S_SVC_ST_EMPTY_FMT, n), MSG_WARN);
    else                             setStatus(trf(S_SVC_ST_READY_FMT, n), MSG_OK);
  }
}

static void startInput(Act a) {
  action = a;
  input.clear();
  statusForInput();
  showInput();
}

static void notice(const char *title, const char *body, uint8_t style) {
  st = St::NOTICE;
  displayServiceMessage(tr(S_SVC), title, body, nullptr, nullptr, style, "*", tr(S_KEY_BACK));
}

/** @brief Relais frei? Sonst Hinweis/Statuszeile und false. */
static bool relayReady(bool asNotice) {
  const char *why = nullptr;
  if (relayFaultActive())                                     why = tr(S_SVC_RELAY_ERR);
  else if (dispenseJob.active || relayTestsActive() || otaUpdateInProgress) why = tr(S_SVC_BUSY);
  if (!why) return true;
  playErrorSound();
  if (asNotice) notice(tr(S_ERR_RELAY), why, MSG_WARN);
  else { setStatus(why, MSG_WARN); showInput(); }
  return false;
}

// ─── Start / Ende ──────────────────────────────────────────────────────
static void enterMenu() {
  entered = true;
  logEvent("Service: Menue geoeffnet.");
  showMenu();
}

static void startSession() {
  resetDisplayToDefault();                 // Fachauswahl/Eingabe eines Kunden verwerfen
  currentSystemState = CurrentSystemState::USER_INTERACTION; // kein Leerlauf: keine Auto-Resets/Neustarts
  errorDisplayActive = false;
  digitalWrite(BILL_INHIBIT_PIN, HIGH);    // sofort; processBillAcceptorPulses() haelt die Sperre
  entered = false;
  cntRefilled = cntLocked = cntUnlocked = cntOpened = 0;
  startMs = lastKeyMs = millis();
  lastUserInteractionTime = startMs;
  pinBuf.clear();
  input.clear();
  logEventf("Service: Taster S1 - Service-Menue gestartet (Guthaben %s EUR bleibt).", centsToEurStr(creditCents).c_str());
  if (serviceMenuPin.length() > 0) {
    st = St::PIN;
    showPin(tr(S_SVC_PIN_HINT), false);
  } else {
    enterMenu();
  }
}

void serviceButtonShortPress() {
  if (serviceMenuActive()) { logMessage("Service: Taster S1 im Service-Menue ignoriert."); return; }
  if (machineBusy()) {
    logMessage("Service: Taster S1 - Automat beschaeftigt (Kauf/Zahlung/Update), kein Service-Menue.");
    playErrorSound();
    return;
  }
  if (!serviceMenuEnabled) {
    logMessage("Service: Taster S1 - Service-Menue ist im Webif ausgeschaltet.");
    resetDisplayToDefault();
    playKeyPressBeep();
    displayServiceDisabled();
    return;
  }
  unsigned long lockLeft = pinLockRemainingMs();
  if (lockLeft > 0) {
    logMessage("Service: Taster S1 - PIN-Eingabe noch gesperrt.");
    resetDisplayToDefault();
    playErrorSound();
    displayServicePinLocked((int)((lockLeft + 59999UL) / 60000UL));
    return;
  }
  playKeyPressBeep();
  startSession();
}

void serviceExit(const char *reason, ServiceExit mode) {
  if (st == St::OFF) return;
  if (st == St::OPENING || st == St::SEQ) relayAbortTests(); // nur bei Reset-Menue/Update moeglich
  bool wasEntered = entered;
  st = St::OFF;
  entered = false;
  int minutes = (int)((millis() - startMs + 30000UL) / 60000UL);

  if (wasEntered) {
    logEventf("Service: beendet (%s) - %d aufgefuellt, %d gesperrt, %d entsperrt, %d geoeffnet, Dauer %d min.",
              reason, cntRefilled, cntLocked, cntUnlocked, cntOpened, minutes);
    sendTelegramMessage(trf(T_SVC_END, cntRefilled, cntLocked, cntUnlocked, cntOpened, minutes));
  } else {
    logEventf("Service: beendet (%s), ohne Menue.", reason);
  }

  if (mode == ServiceExit::KEEP) { displayServiceClose(); return; }
  resetDisplayToDefault();
  if (mode == ServiceExit::NORMAL && wasEntered) {
    String sum;
    auto add = [&sum](int n, StrId fmt) {
      if (n <= 0) return;
      if (sum.length()) sum += " \xC2\xB7 ";
      sum += trf(fmt, n);
    };
    add(cntRefilled, S_SVC_SUM_REFILLED_FMT);
    add(cntLocked,   S_SVC_SUM_LOCKED_FMT);
    add(cntUnlocked, S_SVC_SUM_UNLOCKED_FMT);
    add(cntOpened,   S_SVC_SUM_OPENED_FMT);
    if (!sum.length()) sum = tr(S_SVC_NO_CHANGES);
    displayServiceEnded(String(tr(S_SVC_SALES_RUN)) + "\n" + sum);
  } else {
    displayServiceClose();
  }
}

// ─── Aktionen ──────────────────────────────────────────────────────────
// Abholfach ohne Code (Kunde hat abgeholt): neuen Code vergeben = Fach neu befuellt
static void codeKicker(char *buf, size_t len) { snprintf(buf, len, tr(S_SVC_KICK_FMT), trf(S_PICKUP_SLOT_FMT, codeSlot + 1).c_str()); }

static void startCodeAsk(int slot) {
  codeSlot = slot;
  codeBuf.clear();
  st = St::CODE_ASK;
  char kick[48];
  codeKicker(kick, sizeof(kick));
  displayServiceMessage(kick, tr(S_SVC_CODE_Q), tr(S_SVC_CODE_Q_INFO), nullptr, tr(S_SVC_CODE_Q_BACK), MSG_ACCENT,
                        "#", tr(S_KEY_RANDOM), "1", tr(S_KEY_ENTER_OWN));
}

static void showCodeEntry(bool warn = false) {
  st = St::CODE_ENTRY;
  char kick[48];
  codeKicker(kick, sizeof(kick));
  displayServiceCode(kick, tr(S_SVC_CODE_ENTER), codeBuf.c_str(), (int)codeBuf.length(),
                     tr(warn ? S_SVC_CODE_4_DIGITS : S_SVC_CODE_HINT), warn ? MSG_WARN : MSG_MUTED, "",
                     "#", tr(S_KEY_SAVE), "*", tr(codeBuf.isEmpty() ? S_KEY_BACK : S_KEY_DELETE));
}

/** @brief Zufallscode: Hardware-Zufall, keine 4 gleichen Ziffern und keine einfache Reihe (1234/4321). */
static void randomCode(char out[5]) {
  for (;;) {
    snprintf(out, 5, "%04u", (unsigned)(esp_random() % 10000));
    bool same = out[0] == out[1] && out[1] == out[2] && out[2] == out[3];
    bool up = true, down = true;
    for (int i = 1; i < 4; i++) {
      if (out[i] != out[i - 1] + 1) up = false;
      if (out[i] != out[i - 1] - 1) down = false;
    }
    if (!same && !up && !down) return;
  }
}

static void saveCode(const char *code) {
  if (codeSlot < 0 || codeSlot >= activeSlots || !slotIsPickup[codeSlot]) { showMenu(); return; }
  strlcpy(slotPinCode[codeSlot], code, sizeof(slotPinCode[codeSlot]));
  slotAvailable[codeSlot] = true; // neuer Code = frisch befuellt (wie im Webif)
  bool saved = saveSlotData();
  checkOverallStockLevel();
  cntRefilled++;
  // Code nicht ins Log/Telegram: beides kann von mehreren Personen gelesen werden (Webif zeigt ihn)
  if (saved) {
    logEventf("Service: Neuer Abholcode fuer Fach %d vergeben.", codeSlot + 1);
    sendTelegramMessage(trf(T_SVC_PICKUP_CODE, codeSlot + 1));
  } else {
    // NVS voll: der Code gilt nur bis zum Neustart (die NVS-Warnung per Telegram kommt ueber status.cpp)
    logEventf("Service: FEHLER - Abholcode fuer Fach %d konnte nicht gespeichert werden (NVS voll).", codeSlot + 1);
  }
  st = St::CODE_DONE;
  char kick[48];
  codeKicker(kick, sizeof(kick));
  String title = trf(S_SVC_CODE_READY_FMT, codeSlot + 1);
  displayServiceCode(kick, title.c_str(), code, -1, tr(S_SVC_CODE_TELL), MSG_TEXT, tr(S_SVC_CODE_WEBIF),
                     "#", tr(S_KEY_DONE));
  playKeyPressBeep();
}

static void showRefilledDone(int slot, bool wasEmpty) {
  st = St::DONE;
  doneNext = DoneNext::ENTRY;
  String title = trf(S_SVC_REFILLED_FMT, slot + 1);
  String range = rangeStr();
  displayServiceDone(title.c_str(), tr(wasEmpty ? S_SVC_EMPTY_TO_READY : S_SVC_WAS_READY),
                     wasEmpty ? MSG_OK : MSG_MUTED, tr(S_SVC_NEXT_SLOT_HINT),
                     range.c_str(), tr(S_SVC_NEXT_SLOT), "*", tr(S_KEY_MENU));
}

static void startOpenSlot(int slot, bool isCash) {
  if (!relayReady(isCash)) return;
  if (!checkRelayBoardOnline(slot) || !relayStartSingle(slot, DISPENSE_RELAY_ON_TIME)) {
    logEventf("Service: %sFach %d konnte nicht geoeffnet werden - Relais-Fehler.", isCash ? "Geldfach, " : "", slot + 1);
    playErrorSound();
    if (isCash) notice(tr(S_ERR_RELAY), tr(S_SVC_RELAY_ERR), MSG_WARN);
    else { setStatus(tr(S_SVC_RELAY_ERR), MSG_WARN); showInput(); }
    return;
  }
  cntOpened++;
  openSlot  = slot;
  openStart = millis();
  st = St::OPENING;
  char kick[64], big[8];
  if (isCash) {
    logEventf("Service: Geldfach (Fach %d) geoeffnet. Kassenstand: %s EUR.", slot + 1, centsToEurStr(cashBoxCents).c_str());
    sendTelegramMessage(trf(T_SVC_CASH_OPENED, centsToEurStr(cashBoxCents).c_str()), true);
    snprintf(kick, sizeof(kick), tr(S_SVC_KICK_FMT), tr(S_SVC_CASH_KICK));
    displayServiceOpen(kick, tr(S_SVC_CASH_KICK), false, tr(S_SVC_CASH_OPENING), tr(S_SVC_CASH_RESET_WEBIF));
  } else {
    logEventf("Service: Fach %d geoeffnet.", slot + 1);
    snprintf(kick, sizeof(kick), tr(S_SVC_KICK_FMT), tr(S_SVC_M_OPEN));
    snprintf(big, sizeof(big), "%d", slot + 1);
    displayServiceOpen(kick, big, false, tr(S_SVC_OPENING), tr(S_SVC_STATUS_KEPT));
  }
}

static void openFinished() {
  bool isCash = isCashSlot(openSlot);
  if (isCash) {
    st = St::DONE;
    doneNext = DoneNext::MENU;
    String bal = trf(S_SVC_CASH_BAL_FMT, moneyStr(cashBoxCents).c_str());
    displayServiceDone(tr(S_SVC_CASH_OPENED), bal.c_str(), MSG_TEXT, tr(S_SVC_CASH_RESET_WEBIF), "*", tr(S_KEY_MENU));
  } else {
    input.clear();
    setStatus(trf(S_SVC_OPENED_FMT, openSlot + 1), MSG_OK);
    showInput();
  }
  openSlot = -1;
}

static void startOpenEmpty() {
  int total = countState(SvcSlot::EMPTY);
  if (total == 0) { notice(tr(S_SVC_NONE_EMPTY), tr(S_SVC_NONE_EMPTY_INFO), MSG_MUTED); return; }
  if (!relayReady(true)) return;
  if (!relayStartSequence(true, true)) { notice(tr(S_SVC_NONE_EMPTY), tr(S_SVC_NONE_EMPTY_INFO), MSG_MUTED); return; }
  logEventf("Service: %d leere Faecher werden nacheinander geoeffnet.", total);
  st = St::SEQ;
  seqTotal = total;
  seqShown = -1;
  seqAborted = false;
  char kick[64];
  snprintf(kick, sizeof(kick), tr(S_SVC_KICK_FMT), tr(S_SVC_M_OPEN_EMPTY));
  displayServiceOpen(kick, "", true, "", tr(S_SVC_OPEN_EMPTY_HINT));
  lastProgressMs = 0;
}

static void seqFinished() {
  int opened = relaySequenceOpened();
  if (opened > seqTotal) opened = seqTotal;
  cntOpened += opened;
  logEventf("Service: %d von %d leeren Faechern geoeffnet%s.", opened, seqTotal, seqAborted ? " (abgebrochen)" : "");
  st = St::DONE;
  doneNext = DoneNext::AFTER_SEQ;
  String title = seqAborted ? trf(S_SVC_ABORTED_FMT, opened, seqTotal) : trf(S_SVC_OPENED_N_FMT, opened);
  displayServiceDone(title.c_str(), "", MSG_MUTED, tr(S_SVC_AFTER_OPEN_HINT), "2", tr(S_KEY_REFILL_ALL), "*", tr(S_KEY_MENU));
}

static void confirmRefillAll() {
  int n = countState(SvcSlot::EMPTY);
  if (n == 0) { notice(tr(S_SVC_NONE_EMPTY), tr(S_SVC_NONE_EMPTY_INFO), MSG_MUTED); return; }
  String list;
  int listed = 0;
  for (int i = 0; i < activeSlots && listed < 10; i++) {
    if (serviceSlotState(i) != SvcSlot::EMPTY) continue;
    if (listed) list += ", ";
    list += String(i + 1);
    listed++;
  }
  if (n > listed) list += " \xE2\x80\xA6";
  st = St::CONFIRM_ALL;
  String title = n == 1 ? String(tr(S_SVC_REFILL_ONE_Q)) : trf(S_SVC_REFILL_ALL_Q_FMT, n);
  String body  = trf(n == 1 ? S_SVC_REFILL_ONE_BODY_FMT : S_SVC_REFILL_ALL_BODY_FMT, list.c_str());
  displayServiceMessage(tr(S_SVC), title.c_str(), body, nullptr, nullptr, MSG_ACCENT,
                        "#", tr(S_KEY_YES_REFILL), "*", tr(S_KEY_NO));
}

static void showCashConfirm() {
  st = St::CASH_CONFIRM;
  char kick[64];
  snprintf(kick, sizeof(kick), tr(S_SVC_KICK_FMT), tr(S_SVC_CASH_KICK));
  displayServiceMessage(kick, tr(S_SVC_CASH_Q), tr(S_SVC_CASH_BALANCE), moneyStr(cashBoxCents).c_str(),
                        tr(S_SVC_CASH_RESET_WEBIF), MSG_ACCENT, "#", tr(S_KEY_OPEN), "*", tr(S_KEY_BACK));
}

static void showOverview() {
  if (activeSlots <= 16) { st = St::TILES; tilePage = 0; displayServiceTiles(0); }
  else                   { st = St::PROBLEMS; displayServiceProblems(); }
}

/** @brief # in der Fachnummer-Eingabe: Aktion fuer das Fach ausfuehren. */
static void runAction() {
  if (input.isEmpty()) { playErrorSound(); return; }
  int n = input.toInt();
  if (n < 1 || n > activeSlots) {
    setStatus(trf(S_SVC_INVALID_FMT, activeSlots), MSG_WARN);
    input.clear();
    playErrorSound();
    showInput();
    return;
  }
  int slot = n - 1;
  // Abholfaecher nur einzeln auffuellen (nicht oeffnen/sperren); Geldfach nie ueber 1-5
  if (isCashSlot(slot) || (slotIsPickup[slot] && action != Act::REFILL)) {
    setStatus(onlyWebifMsg(slot), MSG_WARN);
    playErrorSound();
    showInput();
    return;
  }
  switch (action) {
    case Act::REFILL: {
      if (isPickupSlotEmpty(slot) && !slotLocked[slot]) { startCodeAsk(slot); break; }
      bool wasEmpty = !slotAvailable[slot];
      RefillResult r = slotRefill(slot);
      if (r == RefillResult::OK) {
        cntRefilled++;
        logEventf("Service: Fach %d aufgefuellt.", slot + 1);
        input.clear();
        showRefilledDone(slot, wasEmpty);
      } else {
        if (r == RefillResult::LOCKED)              setStatus(tr(S_SVC_LOCKED_FIRST), MSG_WARN);
        else if (r == RefillResult::PICKUP_NO_CODE) setStatus(trf(S_SVC_PICKUP_NO_CODE_FMT, slot + 1), MSG_WARN);
        else                                        setStatus(onlyWebifMsg(slot), MSG_WARN);
        playErrorSound();
        showInput();
      }
      break;
    }
    case Act::OPEN:
      input.clear();
      startOpenSlot(slot, false);
      break;
    case Act::LOCK:
      input.clear();
      lockSlot = slot;
      st = St::LOCKVIEW;
      displayServiceLock(slot);
      break;
  }
}

static void inputDigit(char key) {
  if (input.length() >= maxDigits()) input.clear(); // Eingabe voll -> neue Nummer beginnt
  input.append(key);
  statusForInput();
  showInput();
}

// ─── Tasten ────────────────────────────────────────────────────────────
static void handleKey(char key) {
  switch (st) {
    case St::PIN:
      if (isdigit(key)) {
        if (pinBuf.length() < 4) pinBuf.append(key);
        showPin(tr(S_SVC_PIN_HINT), false);
      } else if (key == '#') {
        if (pinBuf == serviceMenuPin.c_str()) {
          pinFails = 0;
          pinBuf.clear();
          enterMenu();
        } else {
          pinFails++;
          pinBuf.clear();
          logf("Service: PIN falsch (%d/%d).", pinFails, SVC_PIN_MAX_FAILS);
          playErrorSound();
          if (pinFails >= SVC_PIN_MAX_FAILS) {
            pinFails = 0;
            pinLockActive = true;
            pinLockStart = millis();
            int minutes = (int)(SVC_PIN_LOCK_MS / 60000UL);
            logEventf("SICHERHEIT: Service-PIN %d-mal falsch - Service-Menue %d min gesperrt.", SVC_PIN_MAX_FAILS, minutes);
            if (telegramNotifyBruteForce) sendTelegramMessage(trf(T_SVC_PIN_LOCKED, SVC_PIN_MAX_FAILS, minutes), true);
            serviceExit("PIN gesperrt", ServiceExit::SILENT);
            displayServicePinLocked(minutes);
          } else {
            showPin(trf(S_SVC_PIN_WRONG_FMT, SVC_PIN_MAX_FAILS - pinFails).c_str(), true);
          }
        }
      } else if (key == '*') {
        serviceExit("PIN-Eingabe abgebrochen", ServiceExit::SILENT);
      }
      break;

    case St::MENU:
      switch (key) {
        case '1': startInput(Act::REFILL); break;
        case '2': confirmRefillAll(); break;
        case '3': startInput(Act::OPEN); break;
        case '4': startOpenEmpty(); break;
        case '5': startInput(Act::LOCK); break;
        case '6': if (cashItemVisible()) showCashConfirm(); break;
        case '0': showOverview(); break;
        case '*': serviceExit("Taste *", ServiceExit::NORMAL); break;
        default: break;
      }
      break;

    case St::ENTRY:
      if (isdigit(key))      inputDigit(key);
      else if (key == '#')   runAction();
      else if (key == '*') {
        if (input.isEmpty()) { showMenu(); break; }
        input.clear();
        statusForInput();
        showInput();
      }
      break;

    case St::CODE_ASK:
      if (key == '#') { char c[5]; randomCode(c); saveCode(c); }
      else if (key == '1') { codeBuf.clear(); showCodeEntry(); }
      else if (key == '*') { statusForInput(); showInput(); }
      break;

    case St::CODE_ENTRY:
      if (isdigit(key)) { if (codeBuf.length() < 4) codeBuf.append(key); showCodeEntry(); }
      else if (key == '#') {
        if (codeBuf.length() == 4) saveCode(codeBuf.c_str());
        else { playErrorSound(); showCodeEntry(true); }
      } else if (key == '*') {
        if (codeBuf.isEmpty()) { startCodeAsk(codeSlot); break; }
        codeBuf.clear();
        showCodeEntry();
      }
      break;

    case St::CODE_DONE:
      if (key == '#' || key == '*') { input.clear(); statusForInput(); showInput(); }
      break;

    case St::DONE:
      if (doneNext == DoneNext::ENTRY && isdigit(key)) { input.clear(); inputDigit(key); st = St::ENTRY; }
      else if (doneNext == DoneNext::AFTER_SEQ && key == '2') confirmRefillAll();
      else if (key == '*' || key == '#') showMenu();
      break;

    case St::LOCKVIEW:
      if (key == '#') {
        if (lockSlot < 0 || lockSlot >= activeSlots || !slotToggleLock(lockSlot)) { showMenu(); break; }
        bool nowLocked = slotLocked[lockSlot];
        if (nowLocked) cntLocked++; else cntUnlocked++;
        logEventf("Service: Fach %d %s.", lockSlot + 1, nowLocked ? "gesperrt" : "entsperrt");
        setStatus(trf(nowLocked ? S_SVC_LOCKED_FMT : S_SVC_UNLOCKED_FMT, lockSlot + 1), nowLocked ? MSG_MUTED : MSG_OK);
        input.clear();
        showInput();
      } else if (key == '*') {
        statusForInput();
        showInput();
      }
      break;

    case St::CONFIRM_ALL:
      if (key == '#') {
        int skipped;
        int n = slotRefillAll(false, skipped);
        cntRefilled += n;
        logEventf("Service: Alle leeren Faecher aufgefuellt (%d).", n);
        st = St::DONE;
        doneNext = DoneNext::MENU;
        displayServiceDone(trf(S_SVC_REFILLED_N_FMT, n).c_str(), "", MSG_MUTED, "", "*", tr(S_KEY_MENU));
      } else if (key == '*') {
        showMenu();
      }
      break;

    case St::NOTICE:
      if (key == '*' || key == '#') showMenu();
      break;

    case St::CASH_CONFIRM:
      if (key == '#' && cashItemVisible()) startOpenSlot(cashSlotIndex, true);
      else if (key == '*') showMenu();
      break;

    case St::OPENING:
      break; // Taste waehrend der Oeffnung ohne Wirkung

    case St::SEQ:
      if (key == '*' && !seqAborted) {
        seqAborted = true;
        relayStopSequenceAfterCurrent();
        logMessage("Service: Leere Faecher oeffnen - Abbruch nach dem laufenden Fach.");
      }
      break;

    case St::TILES: {
      int pages = activeSlots <= 16 ? 1 : (activeSlots + 31) / 32;
      if (key == '#' && pages > 1) { tilePage = (tilePage + 1) % pages; displayServiceTiles(tilePage); }
      else if (key == '*') {
        if (activeSlots > 16) { st = St::PROBLEMS; displayServiceProblems(); }
        else                  showMenu();
      }
      break;
    }

    case St::PROBLEMS:
      if (key == '#')      { st = St::TILES; tilePage = 0; displayServiceTiles(0); }
      else if (key == '*') showMenu();
      break;

    case St::OFF:
      break;
  }
}

void processServiceMenu() {
  if (st == St::OFF) return;
  unsigned long now = millis();

  // Update gestartet (Webif): Service sofort beenden, Anzeige gehoert dem Update
  if (otaUpdateInProgress || currentSystemState == CurrentSystemState::OTA_UPDATE) {
    serviceExit("Update", ServiceExit::KEEP);
    return;
  }
  // Kein Leerlauf waehrend des Service (sonst Auto-Reset des Guthabens, Wartungs-Neustart ...).
  // Webif-Aktionen wie resetDisplayToDefault() setzen IDLE - hier wieder zuruecknehmen.
  if (currentSystemState == CurrentSystemState::IDLE || currentSystemState == CurrentSystemState::ERROR_DISPLAY) {
    currentSystemState = CurrentSystemState::USER_INTERACTION;
  }
  errorDisplayActive = false;
  displayNeedsUpdate = false; // Hauptanzeige zeichnet erst nach dem Service wieder (z.B. Muenze)

  // Fortschritt laufender Relais-Aktionen
  if (st == St::OPENING) {
    if (!relayTestsActive()) { openFinished(); return; }
    if (now - lastProgressMs >= SVC_PROGRESS_MS) {
      lastProgressMs = now;
      unsigned long el = now - openStart;
      int pm = DISPENSE_RELAY_ON_TIME ? (int)((uint64_t)el * 1000ULL / DISPENSE_RELAY_ON_TIME) : 1000;
      displayServiceProgress(pm, nullptr);
    }
    lastKeyMs = now;
  } else if (st == St::SEQ) {
    if (!relaySequenceActive()) { seqFinished(); return; }
    int opened = relaySequenceOpened();
    if (opened != seqShown) {
      seqShown = opened;
      if (opened > seqTotal) opened = seqTotal;
      String line = trf(S_SVC_OPEN_PROGRESS_FMT, opened, seqTotal);
      String big  = trf(S_SLOT_FMT, relaySequenceSlot() + 1);
      displayServiceProgress(seqTotal ? opened * 1000 / seqTotal : 1000, line.c_str(),
                             relaySequenceSlot() >= 0 ? big.c_str() : nullptr);
    }
    lastKeyMs = now;
  }

  if (now - lastKeyMs >= SVC_IDLE_TIMEOUT_MS) {
    logEvent("Service: 10 min ohne Taste - automatisch beendet.");
    serviceExit("Zeit abgelaufen", ServiceExit::NORMAL);
    return;
  }

  char key = manualGetKeyState();
  if (key == 0) return;
  lastKeyMs = now;
  lastUserInteractionTime = now;
  playKeyPressBeep();
  handleKey(key);
}
