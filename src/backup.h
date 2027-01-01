#pragma once
// =================================================================
//  EINSTELLUNGEN SICHERN / WIEDERHERSTELLEN - siehe backup.cpp
// =================================================================

/** @brief GET /api/backup[?secrets=1]: alle Einstellungen als JSON-Datei zum Herunterladen. */
void handleBackupDownload();
/** @brief POST /api/restore (JSON im Body): Einstellungen zurueckschreiben, danach Neustart. */
void handleBackupRestore();
