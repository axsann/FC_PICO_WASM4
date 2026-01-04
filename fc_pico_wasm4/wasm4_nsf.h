/*
 * wasm4_nsf.h - NSF (NES Sound Format) Driver for FC PICO
 *
 * Plays NSF music files using a lightweight 6502 emulator.
 * APU register writes are captured and sent to the real Famicom APU.
 */

#ifndef WASM4_NSF_H
#define WASM4_NSF_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// NSF File Format Constants
// ============================================================================

#define NSF_HEADER_SIZE     128
#define NSF_MAGIC           "NESM\x1A"
#define NSF_MAX_SIZE        (64 * 1024)  // 64KB max NSF data

// ============================================================================
// Public API
// ============================================================================

/**
 * Initialize the NSF driver.
 * Call once at startup.
 */
void w4_nsfInit(void);

/**
 * Load an NSF file from memory.
 * @param data Pointer to NSF file data
 * @param size Size of the NSF file in bytes
 * @return 1 on success, 0 on failure
 */
uint32_t w4_nsfLoad(const uint8_t* data, uint32_t size);

/**
 * Start playing a track.
 * @param track Track number (0-based, will be converted to 1-based for NSF)
 */
void w4_nsfPlay(uint32_t track);

/**
 * Stop playback.
 */
void w4_nsfStop(void);

/**
 * Pause playback.
 */
void w4_nsfPause(void);

/**
 * Resume playback.
 */
void w4_nsfResume(void);

/**
 * Update the NSF player. Call once per frame (60Hz).
 * This runs the NSF play routine and updates APU registers.
 */
void w4_nsfUpdate(void);

/**
 * Check if NSF is currently playing.
 * @return 1 if playing, 0 if stopped/paused
 */
uint32_t w4_nsfIsPlaying(void);

/**
 * Get the number of tracks in the loaded NSF.
 * @return Number of tracks, or 0 if no NSF loaded
 */
uint32_t w4_nsfTrackCount(void);

/**
 * Get the current track number.
 * @return Current track (0-based)
 */
uint32_t w4_nsfCurrentTrack(void);

/**
 * Get NSF metadata.
 * @param title Output buffer for title (32 bytes)
 * @param artist Output buffer for artist (32 bytes)
 * @param copyright Output buffer for copyright (32 bytes)
 */
void w4_nsfGetInfo(char* title, char* artist, char* copyright);

/**
 * Get APU register value (for visualizer).
 * @param reg Register index (0-23, corresponding to $4000-$4017)
 * @return Register value, or 0 if reg is out of range
 *
 * APU Register Map:
 *   0-3  ($4000-$4003): Pulse 1 - Volume/Duty, Sweep, Period Lo, Period Hi
 *   4-7  ($4004-$4007): Pulse 2 - Volume/Duty, Sweep, Period Lo, Period Hi
 *   8-11 ($4008-$400B): Triangle - Linear Counter, unused, Period Lo, Period Hi
 *  12-15 ($400C-$400F): Noise - Volume, unused, Mode/Period, Length
 *  16-19 ($4010-$4013): DMC
 *  21   ($4015): Status
 *  23   ($4017): Frame Counter
 */
uint32_t w4_nsfGetApuReg(uint32_t reg);

#ifdef __cplusplus
}
#endif

#endif // WASM4_NSF_H
