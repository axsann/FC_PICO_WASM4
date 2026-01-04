/*
 * wasm4_save.h - WASM-4 Auto-Save System
 *
 * Provides persistent storage for WASM-4 diskr/diskw using LittleFS.
 * Implements auto-save with dirty flag tracking.
 */

#ifndef WASM4_SAVE_H
#define WASM4_SAVE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize save system (call during setup after LittleFS.begin())
void w4_saveInit(void);

// Read save data into buffer (replaces w4_diskr)
// Returns: bytes actually read
uint32_t w4_saveRead(void* dest, uint32_t size);

// Write save data from buffer (replaces w4_diskw)
// Sets dirty flag for auto-save
// Returns: bytes written
uint32_t w4_saveWrite(const void* src, uint32_t size);

// Update save system (call once per frame)
// Performs auto-save if dirty flag is set and delay has passed
void w4_saveUpdate(void);

// Force immediate save (if dirty)
void w4_saveFlush(void);

// Check if save is pending
bool w4_saveIsDirty(void);

// Dump save data to Serial (hex format)
void w4_saveDump(void);

// List all save files
void w4_saveList(void);

// Process Serial commands (call in loop)
void w4_saveProcessSerial(void);

#ifdef __cplusplus
}
#endif

#endif // WASM4_SAVE_H
