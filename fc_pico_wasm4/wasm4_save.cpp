/*
 * wasm4_save.cpp - WASM-4 Auto-Save System
 *
 * Provides persistent storage for WASM-4 diskr/diskw using LittleFS.
 * Auto-saves when dirty flag is set after a configurable delay.
 */

#include "Arduino.h"
#include "wasm4_save.h"
#include "wasm4_config.h"
#include <LittleFS.h>
#include <string.h>

// ============================================================================
// Configuration
// ============================================================================

// Save directory
#define SAVE_DIR "/saves"

// Maximum path length
#define SAVE_PATH_MAX 64

// Maximum save data size (WASM-4 spec: 1024 bytes)
#define SAVE_MAX_SIZE 1024

// Auto-save delay in frames (60 frames = 1 second at 60fps)
#define AUTOSAVE_DELAY_FRAMES 60

// ============================================================================
// Internal State
// ============================================================================

// Save file path (generated from game name)
static char s_savePath[SAVE_PATH_MAX];

// Save data buffer (in-memory copy)
static uint8_t s_saveData[SAVE_MAX_SIZE];
static uint32_t s_saveSize = 0;

// Dirty flag and auto-save counter
static bool s_dirty = false;
static uint32_t s_dirtyFrameCount = 0;

// Initialization flag
static bool s_initialized = false;

// ============================================================================
// Internal Functions
// ============================================================================

// Load save data from LittleFS
static bool loadFromFlash(void)
{
    if (!LittleFS.exists(s_savePath))
    {
        Serial.printf("[SAVE] No save file found: %s\n", s_savePath);
        return false;
    }

    File f = LittleFS.open(s_savePath, "r");
    if (!f)
    {
        Serial.println("[SAVE] Failed to open save file for reading");
        return false;
    }

    s_saveSize = f.read(s_saveData, SAVE_MAX_SIZE);
    f.close();

    Serial.printf("[SAVE] Loaded %u bytes from %s\n", s_saveSize, s_savePath);
    return true;
}

// Save data to LittleFS
static bool saveToFlash(void)
{
    // Ensure saves directory exists
    if (!LittleFS.exists(SAVE_DIR))
    {
        LittleFS.mkdir(SAVE_DIR);
    }

    File f = LittleFS.open(s_savePath, "w");
    if (!f)
    {
        Serial.println("[SAVE] Failed to open save file for writing");
        return false;
    }

    size_t written = f.write(s_saveData, s_saveSize);
    f.close();

    if (written != s_saveSize)
    {
        Serial.printf("[SAVE] Write error: expected %u, wrote %u\n", s_saveSize, written);
        return false;
    }

    Serial.printf("[SAVE] Saved %u bytes to %s\n", s_saveSize, s_savePath);
    return true;
}

// ============================================================================
// Public API
// ============================================================================

void w4_saveInit(void)
{
    // Generate save path from game name
    snprintf(s_savePath, SAVE_PATH_MAX, "%s/%s.sav", SAVE_DIR, WASM4_GAME_NAME);

    // Clear buffer
    memset(s_saveData, 0, SAVE_MAX_SIZE);
    s_saveSize = 0;
    s_dirty = false;
    s_dirtyFrameCount = 0;

    // Load existing save data
    loadFromFlash();

    s_initialized = true;
    Serial.printf("[SAVE] Auto-save initialized for game: %s\n", WASM4_GAME_NAME);
}

uint32_t w4_saveRead(void *dest, uint32_t size)
{
    if (!s_initialized)
    {
        Serial.println("[SAVE] Warning: read before init");
        return 0;
    }

    // Limit to actual saved size
    if (size > s_saveSize)
    {
        size = s_saveSize;
    }

    memcpy(dest, s_saveData, size);
    return size;
}

uint32_t w4_saveWrite(const void *src, uint32_t size)
{
    if (!s_initialized)
    {
        Serial.println("[SAVE] Warning: write before init");
        return 0;
    }

    // Limit to max size
    if (size > SAVE_MAX_SIZE)
    {
        size = SAVE_MAX_SIZE;
    }

    // Copy to buffer
    memcpy(s_saveData, src, size);
    s_saveSize = size;

    // Set dirty flag and reset counter
    s_dirty = true;
    s_dirtyFrameCount = 0;

    return size;
}

void w4_saveUpdate(void)
{
    if (!s_initialized || !s_dirty)
    {
        return;
    }

    // Increment frame counter
    s_dirtyFrameCount++;

    // Auto-save after delay
    if (s_dirtyFrameCount >= AUTOSAVE_DELAY_FRAMES)
    {
        if (saveToFlash())
        {
            s_dirty = false;
            s_dirtyFrameCount = 0;
        }
        else
        {
            // Retry next frame
            s_dirtyFrameCount = AUTOSAVE_DELAY_FRAMES - 1;
        }
    }
}

void w4_saveFlush(void)
{
    if (!s_initialized || !s_dirty)
    {
        return;
    }

    if (saveToFlash())
    {
        s_dirty = false;
        s_dirtyFrameCount = 0;
    }
}

bool w4_saveIsDirty(void)
{
    return s_dirty;
}

void w4_saveDump(void)
{
    Serial.println("=== SAVE DATA DUMP ===");
    Serial.printf("Game: %s\n", WASM4_GAME_NAME);
    Serial.printf("Path: %s\n", s_savePath);
    Serial.printf("Size: %u bytes\n", s_saveSize);

    if (s_saveSize == 0)
    {
        Serial.println("(no save data)");
        Serial.println("=== END DUMP ===");
        return;
    }

    Serial.println("Data (hex):");
    for (uint32_t i = 0; i < s_saveSize; i++)
    {
        Serial.printf("%02X ", s_saveData[i]);
        if ((i + 1) % 16 == 0)
        {
            Serial.println();
        }
    }
    if (s_saveSize % 16 != 0)
    {
        Serial.println();
    }
    Serial.println("=== END DUMP ===");
}

void w4_saveList(void)
{
    Serial.println("=== SAVE FILES ===");
    if (!LittleFS.exists(SAVE_DIR))
    {
        Serial.println("(no saves directory)");
        Serial.println("=== END LIST ===");
        return;
    }

    Dir dir = LittleFS.openDir(SAVE_DIR);
    int count = 0;
    while (dir.next())
    {
        Serial.printf("  %s/%s (%u bytes)\n",
                      SAVE_DIR, dir.fileName().c_str(), dir.fileSize());
        count++;
    }

    if (count == 0)
    {
        Serial.println("(no save files)");
    }
    else
    {
        Serial.printf("Total: %d file(s)\n", count);
    }
    Serial.println("=== END LIST ===");
}

void w4_saveProcessSerial(void)
{
    static char cmdBuffer[32];
    static int cmdIndex = 0;

    while (Serial.available())
    {
        char c = Serial.read();

        if (c == '\n' || c == '\r')
        {
            if (cmdIndex > 0)
            {
                cmdBuffer[cmdIndex] = '\0';

                // Process command
                if (strcmp(cmdBuffer, "dump") == 0)
                {
                    w4_saveDump();
                }
                else if (strcmp(cmdBuffer, "list") == 0)
                {
                    w4_saveList();
                }
                else if (strcmp(cmdBuffer, "help") == 0)
                {
                    Serial.println("=== SAVE COMMANDS ===");
                    Serial.println("  dump  - Dump current save data");
                    Serial.println("  list  - List all save files");
                    Serial.println("  help  - Show this help");
                    Serial.println("=====================");
                }

                cmdIndex = 0;
            }
        }
        else if (cmdIndex < 31)
        {
            cmdBuffer[cmdIndex++] = c;
        }
    }
}
