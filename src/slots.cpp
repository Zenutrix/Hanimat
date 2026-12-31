// =================================================================
//  FACH-AKTIONEN (siehe slots.h)
// =================================================================
#include "slots.h"
#include "state.h"
#include "settings.h"
#include "status.h"

RefillResult slotRefill(int slot) {
  if (isCashSlot(slot))        return RefillResult::CASH_SLOT;
  // Abholfach ohne Code: "verfuegbar" waere inkonsistent (Keypad/Display melden weiterhin "leer")
  if (isPickupSlotEmpty(slot)) return RefillResult::PICKUP_NO_CODE;
  if (slotLocked[slot])        return RefillResult::LOCKED;
  slotAvailable[slot] = true;
  saveSlotData();
  checkOverallStockLevel();
  displayNeedsUpdate = true;
  return RefillResult::OK;
}

int slotRefillAll(bool includePickups, int &skippedPickups) {
  skippedPickups = 0;
  int refilled = 0;
  for (int i = 0; i < activeSlots; i++) {
    if (isCashSlot(i)) continue;
    if (slotIsPickup[i] && !includePickups) continue;
    if (isPickupSlotEmpty(i)) { skippedPickups++; continue; } // braucht neuen Code statt "Auffuellen"
    if (slotLocked[i]) continue;
    if (!slotAvailable[i]) refilled++;
    slotAvailable[i] = true;
  }
  saveSlotData();
  checkOverallStockLevel();
  displayNeedsUpdate = true;
  return refilled;
}

bool slotToggleLock(int slot) {
  if (isCashSlot(slot)) return false;
  slotLocked[slot] = !slotLocked[slot];
  saveSlotData();
  displayNeedsUpdate = true;
  return true;
}
