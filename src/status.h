#pragma once
// =================================================================
//  UEBERWACHUNG: Bestand, Heap, NVS
// =================================================================
int  countAvailableSlots();  // verkaufsbereite Faecher (ohne Geldfach)
int  countEmptySlots();
void checkOverallStockLevel(); // Telegram bei "fast leer"/"leer"
void checkHeapMonitor();       // Warnung + Wartungs-Neustart bei kritischem Heap
void checkNvsHealth();         // Warnung bei Schreibfehlern / hoher Belegung
void checkNetworkTask();       // haengenden Netzwerk-Task erkennen (Zahlung abbrechen, notfalls Neustart)
bool getNvsUsage(int &usedEntries, int &usableEntries);
