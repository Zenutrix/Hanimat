// =================================================================
//  UEBERWACHUNG (siehe status.h)
// =================================================================
#include "status.h"
#include "util.h"
#include <nvs.h>
#include "state.h"
#include "settings.h"
#include "log.h"
#include "i18n.h"
#include "network.h"
#include "display.h"
#include "payment.h"
#include "relay.h"

static const unsigned long HEAP_CHECK_INTERVAL = 60000; // 60 s
static const uint32_t      HEAP_WARN_THRESHOLD = 30000; // Warnung unter 30 KB
static const uint8_t       HEAP_LOW_STREAK     = 3;     // erst 3 Messungen in Folge zaehlen (TLS braucht kurz viel)
static uint8_t lowFreeStreak = 0;
static uint8_t lowBlockStreak = 0;     // groesster Block unter der Warnschwelle
static uint8_t criticalBlockStreak = 0; // ... unter der Neustart-Schwelle
static unsigned long lastHeapCheckTime = 0;
static bool heapWarningSent = false;
static bool almostEmptyNotificationSent = false;
static bool emptyNotificationSent = false;

int countAvailableSlots() {
  int count = 0;
  for (int i = 0; i < activeSlots; i++) {
    if (slotAvailable[i] && !slotLocked[i] && !isCashSlot(i)) count++;
  }
  return count;
}

int countEmptySlots() {
  int count = 0;
  for (int i = 0; i < activeSlots; i++) {
    if (!slotAvailable[i] && !slotLocked[i] && !isCashSlot(i)) count++;
  }
  return count;
}

/** @brief Prüft Gesamtbestand und meldet per Telegram, wenn er fast leer oder leer ist. */
void checkOverallStockLevel() {
  int totalAvailable = countAvailableSlots();

  if (telegramNotifyEmpty && totalAvailable == 0) {
    if (!emptyNotificationSent) {
      sendTelegramMessage(trf(T_SOLD_OUT), true);
      emptyNotificationSent       = true;
      almostEmptyNotificationSent = true;
      logEvent("Telegram: Alarm 'Ausverkauft' gesendet.");
    }
  } else if (telegramNotifyAlmostEmpty && totalAvailable > 0 && totalAvailable <= almostEmptyThreshold) {
    if (!almostEmptyNotificationSent) {
      sendTelegramMessage(trf(T_ALMOST_EMPTY, totalAvailable));
      almostEmptyNotificationSent = true;
      logEventf("Telegram: Info 'Fast leer' gesendet (%d uebrig).", totalAvailable);
    }
  } else if (totalAvailable > almostEmptyThreshold) {
    if (almostEmptyNotificationSent || emptyNotificationSent) {
      logEventf("Bestand wieder ok (%d Faecher verfuegbar).", totalAvailable);
    }
    almostEmptyNotificationSent = false;
    emptyNotificationSent       = false;
  }
}

// Groesster zusammenhaengender Block: HTTPS (TLS) braucht ~16-20 KB am Stueck. Ist der Heap
// zerstueckelt, schlagen Telegram/SumUp/Updates fehl, obwohl insgesamt noch genug frei ist.
static const uint32_t      HEAP_BLOCK_WARN_THRESHOLD    = 20000;
static const uint32_t      HEAP_BLOCK_RESTART_THRESHOLD = 12000;
static const unsigned long MAINTENANCE_RESTART_IDLE_MS  = 5UL * 60UL * 1000UL; // 5 min ungenutzt
static bool heapBlockWarningSent = false;

/**
 * @brief Darf der Automat jetzt neu starten, ohne jemanden zu stoeren oder etwas zu verlieren?
 *        (kein Kauf/Zahlung/Update, Guthaben gesichert, Telegram-Queue leer, 5 min keine Bedienung)
 */
static bool isSafeForMaintenanceRestart() {
  // SumUp-Nachkontrollen blockieren nicht: sie stehen im NVS und laufen nach dem Neustart weiter
  return currentSystemState == CurrentSystemState::IDLE &&
         !dispenseJob.active && !isSumUpTransactionActive && !netSumUpBusy() && !sumUpNvsUnsaved() &&
         !otaUpdateInProgress && creditCents == lastCreditSavedCents && cashBoxCents == lastCashBoxSavedCents &&
         networkIdle() &&
         millis() - lastUserInteractionTime > MAINTENANCE_RESTART_IDLE_MS &&
         millis() - lastActivityTimeWeb    > MAINTENANCE_RESTART_IDLE_MS;
}

/**
 * @brief Überwacht freien Heap und Fragmentierung (Intervall: HEAP_CHECK_INTERVAL). Warnt bei
 *        Unterschreitung und startet bei kritischem Heap im Leerlauf kontrolliert neu.
 */
void checkHeapMonitor() {
  if (millis() - lastHeapCheckTime < HEAP_CHECK_INTERVAL) return;
  lastHeapCheckTime = millis();

  uint32_t freeHeap = ESP.getFreeHeap();
  uint32_t maxBlock = ESP.getMaxAllocHeap();
  logf("Heap: %u B frei (Min: %u, groesster Block: %u)", freeHeap, ESP.getMinFreeHeap(), maxBlock);

  // LVGL hat einen eigenen, fest reservierten Speicher (LV_MEM_SIZE in include/lv_conf.h)
  static bool lvglWarnSent = false;
  uint32_t lvUsed, lvPeak, lvTotal;
  displayMemUsage(lvUsed, lvPeak, lvTotal);
  logf("LVGL: %u B belegt, Spitze %u von %u B", lvUsed, lvPeak, lvTotal);
  if (!lvglWarnSent && lvPeak * 100 > lvTotal * 85) {
    logEventf("LVGL-Speicher fast voll (Spitze %u von %u B) - LV_MEM_SIZE erhoehen.", lvPeak, lvTotal);
    lvglWarnSent = true;
  }

  auto streak = [](uint8_t &count, bool low) {
    if (!low) count = 0;
    else if (count < HEAP_LOW_STREAK) count++;
    return count >= HEAP_LOW_STREAK;
  };
  bool freeLow       = streak(lowFreeStreak,       freeHeap < HEAP_WARN_THRESHOLD);
  bool blockLow      = streak(lowBlockStreak,      maxBlock < HEAP_BLOCK_WARN_THRESHOLD);
  bool blockCritical = streak(criticalBlockStreak, maxBlock < HEAP_BLOCK_RESTART_THRESHOLD);

  if (freeLow) {
    if (!heapWarningSent) {
      sendTelegramMessage(trf(T_HEAP_WARN, (unsigned)(freeHeap / 1024)));
      heapWarningSent = true;
      logEventf("Heap-Warnung gesendet (%u Bytes frei).", freeHeap);
    }
  } else if (freeHeap >= HEAP_WARN_THRESHOLD) {
    heapWarningSent = false; // Reset, sobald Heap sich erholt hat
  }

  if (blockLow) {
    if (!heapBlockWarningSent) {
      logEventf("Heap fragmentiert: groesster Block nur %u Bytes (%u frei).", maxBlock, freeHeap);
      heapBlockWarningSent = true;
    }
  } else if (maxBlock >= HEAP_BLOCK_WARN_THRESHOLD) {
    heapBlockWarningSent = false;
  }

  // Schutznetz: ein stark zerstueckelter Heap fuehrt frueher oder spaeter zu Abstuerzen oder
  // Haengern. Dann lieber kontrolliert neu starten - aber nur, wenn gerade niemand den Automaten nutzt.
  if ((freeLow || blockCritical) && isSafeForMaintenanceRestart()) {
    logEventf("Wartungs-Neustart: Heap kritisch (%u B frei, groesster Block %u B), Automat im Leerlauf.",
              freeHeap, maxBlock);
    safeRestart("Wartung (Heap kritisch)");
  }
}

// =================================================================
//  NETZWERK-TASK
// =================================================================
static const unsigned long NET_SUMUP_JOB_MAX_MS = 60000;  // SumUp-Auftrag ohne Ergebnis
static const unsigned long NET_STALL_MAX_MS     = 90000;  // Task ohne Lebenszeichen
static const unsigned long NET_RESTART_MS       = 180000; // haengt so lange -> Neustart im Leerlauf

void checkNetworkTask() {
  static bool reported = false;
  unsigned long stall = netTaskStallMs();
  unsigned long job   = netSumUpAgeMs();

  if (stall <= NET_STALL_MAX_MS && job <= NET_SUMUP_JOB_MAX_MS) {
    reported = false;
    return;
  }
  if (!reported) {
    reported = true;
    logEventf("Netzwerk-Task antwortet nicht (Lebenszeichen vor %lu s, SumUp-Auftrag seit %lu s).",
              stall / 1000UL, job / 1000UL);
  }
  if (isSumUpTransactionActive) {
    logEvent("SumUp: Kartenzahlung wird wegen haengendem Netzwerk-Task abgebrochen.");
    sumUpAbortStuck();
  }
  if ((stall > NET_RESTART_MS || job > NET_RESTART_MS) &&
      currentSystemState == CurrentSystemState::IDLE && !dispenseJob.active &&
      !isSumUpTransactionActive && !relayTestsActive() && !otaUpdateInProgress) {
    safeRestart("Netzwerk-Task haengt");
  }
}

// =================================================================
//  NVS-ÜBERWACHUNG
// =================================================================
static const int NVS_ENTRIES_PER_PAGE = 126; // Eintraege je 4-KB-Seite; eine Seite haelt NVS fuer die Bereinigung frei
static bool nvsErrorTelegramSent = false;    // Schreibfehler-Warnung max. einmal pro Boot
static bool nvsUsageWarningSent  = false;

/**
 * @brief Liefert die NVS-Belegung. usableEntries zieht die intern reservierte Seite ab,
 *        die NVS nie fuer Daten freigibt.
 */
bool getNvsUsage(int &usedEntries, int &usableEntries) {
  nvs_stats_t stats;
  if (nvs_get_stats(NULL, &stats) != ESP_OK) return false;
  usedEntries   = (int)stats.used_entries;
  usableEntries = (int)stats.total_entries - NVS_ENTRIES_PER_PAGE;
  if (usableEntries < 1) usableEntries = 1;
  return true;
}

/** @brief Meldet NVS-Schreibfehler sofort und hohe NVS-Belegung periodisch (Log + Telegram). */
void checkNvsHealth() {
  if (nvsWriteErrorCount > 0 && !nvsErrorTelegramSent) {
    sendTelegramMessage(trf(T_NVS_ERROR), true);
    nvsErrorTelegramSent = true;
  }

  static unsigned long lastNvsCheck = 0;
  if (millis() - lastNvsCheck < HEAP_CHECK_INTERVAL) return;
  lastNvsCheck = millis();

  int used, usable;
  if (!getNvsUsage(used, usable)) return;
  int percent = used * 100 / usable;
  if (percent >= 90) {
    if (!nvsUsageWarningSent) {
      logEventf("NVS-Warnung: Speicher zu %d%% belegt (%d/%d Eintraege).", percent, used, usable);
      sendTelegramMessage(trf(T_NVS_USAGE, percent));
      nvsUsageWarningSent = true;
    }
  } else if (percent < 80) {
    nvsUsageWarningSent = false;
  }
}

