// =================================================================
//  GEMEINSAMER LAUFZEIT-ZUSTAND (Definitionen, Beschreibung siehe state.h)
// =================================================================
#include "state.h"

unsigned long COIN_PROCESSING_DELAY            = 150;
unsigned long BILL_ISR_DEBOUNCE_MS             = 75;
unsigned long BILL_GROUP_PROCESSING_TIMEOUT_MS = 1500;
unsigned long DISPENSE_RELAY_ON_TIME           = 5000;
unsigned long DISPENSE_DISPLAY_TIME            = 5000; // Anzeigedauer der Ausgabe
unsigned long KEYPAD_INPUT_TIMEOUT             = 3000;
unsigned long WEB_TIMEOUT                      = 600000;
unsigned long SLOT_SELECTION_TIMEOUT           = 10000;
unsigned long DISPLAY_TIMEOUT                  = 20000;

CurrentSystemState currentSystemState = CurrentSystemState::IDLE;
String        installedFsVersion      = "";
String        deviceHostname          = DEFAULT_HOSTNAME;
bool          otaUpdateInProgress     = false;
unsigned long bootTime                = 0;
unsigned long lastUserInteractionTime = 0;
unsigned long lastActivityTimeWeb     = 0;
bool          displayNeedsUpdate      = true;
DrawnMode     lastDrawnMode           = DrawnMode::NONE;
bool          errorDisplayActive      = false;
unsigned long errorDisplayStart       = 0;

String lastResetReason      = "Unbekannt";
bool   wasUnexpectedReset   = false;
int    crashCount           = 0;
bool   pendingCrashTelegram = false;
bool   crashThrottled       = false;

int  activeSlots = 16;
int  slotPriceCents[MAX_SLOTS];
bool slotAvailable[MAX_SLOTS];
bool slotLocked[MAX_SLOTS];
int  slotSalesCount[MAX_SLOTS] = {0};
bool  *slotIsPickup  = nullptr;
char (*slotPinCode)[7] = nullptr;
int  cashSlotIndex = -1;

InputBuffer<3> keypadInputBuffer;
unsigned long lastKeypadInputTime = 0;
int           selectedSlot        = -1;
unsigned long slotSelectedTime    = 0;
InputBuffer<6> pinEntryBuffer;

int  creditCents            = 0;
int  cardCreditCents        = 0;
int  manualCreditCents      = 0;
int  maxCreditCents         = 10000;
int  maxTopUpCents          = 5000;
int  lastCreditSavedCents   = 0;
unsigned long lastCreditChangeTime = 0;
int  cashBoxCents           = 0;
int  lastCashBoxSavedCents  = 0;
int  totalRevenueCents      = 0;
bool autoCreditResetEnabled = false;
int  autoCreditResetHour    = 3;
int  autoCreditResetMinute  = 0;
bool idleCreditResetEnabled = false;
int  idleCreditResetMinutes = 10;

int  pulseValues[7];
int  billValues[17];
bool coinAcceptorEnabled = true;
bool billAcceptorEnabled = true;
volatile unsigned long lastRelayChangeTime = 0;
DispenseJob dispenseJob = { false, -1, 0, false, false, PaymentMethod::CASH, 0 };

String sumupApiKey      = "";
String sumupMerchantId  = "";
String sumupReaderId    = "";
bool   sumupEnabled     = false;
unsigned long sumupTimeout = 80000;
SumUpController sumUp("", "", "");
bool   isSumUpTransactionActive = false;
String currentSumUpTxId         = "";
int    pendingSumUpAmountCents  = 0;
int    pendingSumUpPriceCents   = 0;
bool   pendingSumUpWasMixed     = false;
int    pendingSumUpSlot         = -1;
unsigned long sumUpStartTime     = 0;
unsigned long lastSumUpCheckTime = 0;

bool   telegramEnabled               = false;
String telegramBotToken              = "";
String telegramChatId                = "";
bool   telegramNotifyOnSale          = false;
bool   telegramNotifyAlmostEmpty     = true;
bool   telegramNotifyEmpty           = true;
bool   telegramNotifyCrash           = true;
bool   telegramNotifyBruteForce      = true;
bool   telegramNotifyCreditThreshold = false;
int    creditWarnThresholdCents      = 5000;
int    almostEmptyThreshold          = 5;
bool   statusEnabled                 = true;

String displaySlogan    = "";
String displayFooter    = "www.hanimat.at";
bool   displayWhiteMode = false;
bool   soundEnabled     = true;

bool   serviceMenuEnabled   = false;
String serviceMenuPin       = "";
bool   serviceMenuCashAllowed = false;

bool   wgEnabled       = false;
String wgAddress       = "";
int    wgPrefix        = 24;
String wgPrivateKey    = "";
String wgPeerPublicKey = "";
String wgEndpointHost  = "";
int    wgPort          = 51820;
int    wgKeepalive     = 25;

String savedPassword = DEFAULT_PASSWORD;
