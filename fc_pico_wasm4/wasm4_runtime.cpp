/*
    wasm4_runtime.cpp - WASM-4 runtime for FC PICO

    Manages memory initialization, gamepad input, and frame updates.
*/

#include "Arduino.h"
#include "wasm4_config.h"
#include "wasm4_env.h"
#include "wasm4_save.h"
#include "rp_system.h"
#include "ap_wasm4.h"
#include <string.h>
#include <math.h>

#if WASM4_USE_WASM2C
// When using wasm2c-converted cart, include the generated files
#include "cart.h"
#include "wasm4_glue.h"
#endif

// ============================================================================
// Global Memory
// ============================================================================

#if WASM4_USE_WASM2C
// When using wasm2c, we need a shared memory buffer
uint8_t wasm4_memory_buffer[W4_MEMORY_SIZE];
W4Memory* w4_memory = nullptr;  // Will be set in init
#else
// When using demo cart, use static instance
static W4Memory w4_memory_instance;
W4Memory* w4_memory = &w4_memory_instance;
#endif

// ============================================================================
// Default WASM-4 Palette
// ============================================================================

// WASM-4 default palette (GB-like green tones)
// 0xe0f8cf - Light
// 0x86c06c - Medium light
// 0x306850 - Medium dark
// 0x071821 - Dark
static const uint32_t W4_DEFAULT_PALETTE[4] = {
    0xe0f8cf,
    0x86c06c,
    0x306850,
    0x071821
};

// ============================================================================
// Runtime Functions
// ============================================================================

// Track first frame to skip framebuffer clear (matches original WASM-4 behavior)
static bool w4_firstFrame = true;

// Tone channel state (defined early for use in w4_runtimeInit)
struct ToneChannel {
    uint32_t startFrame;
    uint32_t attackFrames;
    uint32_t decayFrames;
    uint32_t sustainFrames;
    uint32_t releaseFrames;
    uint16_t freq1;
    uint16_t freq2;
    uint8_t peakVolume;     // 0-100
    uint8_t sustainVolume;  // 0-100
    uint8_t mode;           // duty/noise mode
    bool active;
    uint16_t lastPeriod;    // for phase reset avoidance
};

static ToneChannel g_toneChannels[4] = {};
static uint32_t g_toneFrameCounter = 0;

void w4_runtimeInit(void) {
    // Reset first frame flag
    w4_firstFrame = true;

    // Reset tone channels (fixes sound issues after UF2 transfer or FC reset)
    memset(g_toneChannels, 0, sizeof(g_toneChannels));
    g_toneFrameCounter = 0;

    // Reset palette cache (fixes palette issues after UF2 transfer or FC reset)
    w4_resetPaletteCache();

#if WASM4_USE_WASM2C
    // Clear memory buffer
    memset(wasm4_memory_buffer, 0, sizeof(wasm4_memory_buffer));

    // Set w4_memory pointer BEFORE setting defaults
    w4_memory = (W4Memory*)wasm4_memory_buffer;

    // Set default palette BEFORE cart init (cart can override in _start)
    w4_memory->palette[0] = W4_DEFAULT_PALETTE[0];
    w4_memory->palette[1] = W4_DEFAULT_PALETTE[1];
    w4_memory->palette[2] = W4_DEFAULT_PALETTE[2];
    w4_memory->palette[3] = W4_DEFAULT_PALETTE[3];

    // Set default draw colors BEFORE cart init
    w4_memory->drawColors = 0x1203;

    // Mouse off-screen by default
    w4_memory->mouseX = 0x7fff;
    w4_memory->mouseY = 0x7fff;

    // Initialize wasm2c cart (may override palette/drawColors in _start)
    wasm4_cart_init();

    // Call start() during init so palette is set before first updatePalette()
    wasm4_cart_start();
#else
    // Clear all memory
    memset(&w4_memory_instance, 0, sizeof(W4Memory));

    // Set default palette
    w4_memory->palette[0] = W4_DEFAULT_PALETTE[0];
    w4_memory->palette[1] = W4_DEFAULT_PALETTE[1];
    w4_memory->palette[2] = W4_DEFAULT_PALETTE[2];
    w4_memory->palette[3] = W4_DEFAULT_PALETTE[3];

    // Set default draw colors
    w4_memory->drawColors = 0x1203;

    // Mouse off-screen by default
    w4_memory->mouseX = 0x7fff;
    w4_memory->mouseY = 0x7fff;
#endif
}

void w4_runtimeSetGamepad(int idx, uint8_t gamepad) {
    if (idx >= 0 && idx < 4) {
        w4_memory->gamepads[idx] = gamepad;
    }
}

void w4_runtimeUpdate(void) {
    // On first frame, skip clear to preserve any drawing done in start()
    // This matches original WASM-4 behavior where start() and update() run
    // on the same frame without clearing between them
    if (w4_firstFrame) {
        w4_firstFrame = false;
    } else if (!(w4_memory->systemFlags & W4_SYSTEM_PRESERVE_FRAMEBUFFER)) {
        w4_framebufferClear();
    }

#if WASM4_USE_WASM2C
    wasm4_cart_update();  // Call wasm2c cart's update() function
#else
    w4_update();  // Call demo cart's update() function
#endif
}

// ============================================================================
// Tone Implementation - NES APU via FC_COM_BUF
// ============================================================================

// NES CPU clock: 1.789773 MHz (NTSC)
#define NES_CPU_FREQ 1789773

// Convert MIDI note number to frequency in Hz
// Formula: f = 2^((note - 69 + bend/256) / 12) * 440
static float midiFreq(uint8_t note, uint8_t bend) {
    return powf(2.0f, ((float)note - 69.0f + (float)bend / 256.0f) / 12.0f) * 440.0f;
}

// Noise period table (NTSC)
static const uint16_t NOISE_PERIODS[16] = {
    4, 8, 16, 32, 64, 96, 128, 160,
    202, 254, 380, 508, 762, 1016, 2034, 4068
};

// Spinlock for thread-safe access to tone channels (Core0 <-> Core1)
static volatile bool g_toneLock = false;

static inline void tone_lock() {
    while (__atomic_test_and_set(&g_toneLock, __ATOMIC_ACQUIRE)) {
        // Spin
    }
}

static inline void tone_unlock() {
    __atomic_clear(&g_toneLock, __ATOMIC_RELEASE);
}

// Convert frequency to Pulse period (range: 8-2047)
static uint16_t freqToPulsePeriod(uint16_t freq) {
    if (freq == 0) return 0;
    uint32_t period = NES_CPU_FREQ / (16U * (uint32_t)freq) - 1;
    if (period < 8) period = 8;
    if (period > 2047) period = 2047;
    return (uint16_t)period;
}

// Convert frequency to Triangle period
static uint16_t freqToTrianglePeriod(uint16_t freq) {
    if (freq == 0) return 0;
    uint32_t period = NES_CPU_FREQ / (32U * (uint32_t)freq) - 1;
    if (period < 2) period = 2;
    if (period > 2047) period = 2047;
    return (uint16_t)period;
}

// Find nearest noise period index
static uint8_t freqToNoiseIndex(uint16_t freq) {
    if (freq == 0) return 15;
    uint32_t targetPeriod = NES_CPU_FREQ / freq;
    uint8_t best = 0;
    uint32_t bestDiff = 0xFFFFFFFF;
    for (int i = 0; i < 16; i++) {
        uint32_t diff = (targetPeriod > NOISE_PERIODS[i])
            ? (targetPeriod - NOISE_PERIODS[i])
            : (NOISE_PERIODS[i] - targetPeriod);
        if (diff < bestDiff) {
            bestDiff = diff;
            best = i;
        }
    }
    return best;
}

// Calculate ADSR envelope volume (returns 0-100)
static uint8_t calculateEnvelope(ToneChannel* ch, uint32_t elapsed) {
    uint32_t attackEnd = ch->attackFrames;
    uint32_t decayEnd = attackEnd + ch->decayFrames;
    uint32_t sustainEnd = decayEnd + ch->sustainFrames;
    uint32_t releaseEnd = sustainEnd + ch->releaseFrames;

    if (elapsed < attackEnd) {
        // Attack: 0 -> peak
        if (ch->attackFrames == 0) return ch->peakVolume;
        return (uint8_t)((elapsed * ch->peakVolume) / ch->attackFrames);
    } else if (elapsed < decayEnd) {
        // Decay: peak -> sustain
        if (ch->decayFrames == 0) return ch->sustainVolume;
        uint32_t decayElapsed = elapsed - attackEnd;
        int16_t diff = (int16_t)ch->peakVolume - (int16_t)ch->sustainVolume;
        return ch->peakVolume - (uint8_t)((decayElapsed * diff) / ch->decayFrames);
    } else if (elapsed < sustainEnd) {
        // Sustain: constant
        return ch->sustainVolume;
    } else if (elapsed < releaseEnd) {
        // Release: sustain -> 0
        if (ch->releaseFrames == 0) return 0;
        uint32_t releaseElapsed = elapsed - sustainEnd;
        return ch->sustainVolume - (uint8_t)((releaseElapsed * ch->sustainVolume) / ch->releaseFrames);
    }
    return 0;
}

// Calculate frequency with slide (linear interpolation)
static uint16_t calculateFrequency(ToneChannel* ch, uint32_t elapsed, uint32_t totalFrames) {
    if (ch->freq2 == 0 || totalFrames == 0) {
        return ch->freq1;
    }
    // Linear interpolation from freq1 to freq2 over total duration
    int32_t diff = (int32_t)ch->freq2 - (int32_t)ch->freq1;
    int32_t result = (int32_t)ch->freq1 + (diff * (int32_t)elapsed) / (int32_t)totalFrames;
    // Clamp to valid frequency range
    if (result < 0) result = 0;
    if (result > 65535) result = 65535;
    return (uint16_t)result;
}

// Send APU register commands for a channel
static void updateChannelRegisters(uint8_t channel, uint16_t freq, uint8_t volume, uint8_t mode) {
    // Scale volume from 0-100 to 0-15
    uint8_t vol4bit = (volume * 15) / 100;
    if (volume > 0 && vol4bit == 0) vol4bit = 1;

    // Apply 93.75% (15/16) volume limit to prevent clipping (Pulse and Noise only)
    if (channel == 0 || channel == 1 || channel == 3) {
        vol4bit = (vol4bit * 15) / 16;
        if (volume > 0 && vol4bit == 0) vol4bit = 1;  // Ensure minimum volume
    }

    uint16_t period;
    uint8_t regBase;

    switch (channel) {
        case 0:  // Pulse1
        case 1:  // Pulse2
            regBase = (channel == 0) ? 0x00 : 0x04;
            period = freqToPulsePeriod(freq);

            {
                // Duty cycle: mode 0=12.5%, 1=25%, 2=50%, 3=75%
                uint8_t duty = (mode & 0x03);
                // $4000/$4004: DDL-CVVVV (D=duty, L=1 halt, C=1 constant vol)
                uint8_t reg0 = (duty << 6) | 0x30 | vol4bit;
                sys.queueApuWrite(regBase + 0, reg0);

                // $4001/$4005: Sweep disabled
                sys.queueApuWrite(regBase + 1, 0x00);

                // $4002/$4006: period low
                sys.queueApuWrite(regBase + 2, period & 0xFF);

                // $4003/$4007: LLLLL-HHH (L=length, H=period high)
                // Only write if period changed significantly (avoid phase reset)
                ToneChannel* ch = &g_toneChannels[channel];
                uint16_t periodHigh = (period >> 8) & 0x07;
                if (ch->lastPeriod == 0 || ((ch->lastPeriod >> 8) & 0x07) != periodHigh) {
                    sys.queueApuWrite(regBase + 3, 0xF8 | periodHigh);
                }
                ch->lastPeriod = period;
            }
            break;

        case 2:  // Triangle
            period = freqToTrianglePeriod(freq);
            {
                // $4008: C-RRRRRRR (C=control, R=linear counter)
                // Volume controls on/off (triangle has no volume control)
                uint8_t reg8 = (volume > 0) ? 0xFF : 0x80;
                sys.queueApuWrite(0x08, reg8);

                // $400A: period low
                sys.queueApuWrite(0x0A, period & 0xFF);

                // $400B: LLLLL-HHH
                ToneChannel* ch = &g_toneChannels[channel];
                uint16_t periodHigh = (period >> 8) & 0x07;
                if (ch->lastPeriod == 0 || ((ch->lastPeriod >> 8) & 0x07) != periodHigh) {
                    sys.queueApuWrite(0x0B, 0xF8 | periodHigh);
                }
                ch->lastPeriod = period;
            }
            break;

        case 3:  // Noise
            {
                uint8_t noiseIdx = freqToNoiseIndex(freq);
                // $400C: --L-CVVVV
                uint8_t regC = 0x30 | vol4bit;
                sys.queueApuWrite(0x0C, regC);

                // $400E: M---PPPP (M=mode, P=period index)
                uint8_t modeFlag = (mode & 1) << 7;  // mode 1 = tonal noise
                sys.queueApuWrite(0x0E, modeFlag | noiseIdx);

                // $400F: LLLLL--- (length counter load)
                sys.queueApuWrite(0x0F, 0xF8);
            }
            break;
    }
}

// Stop a channel (set volume to 0)
static void stopChannel(uint8_t channel) {
    switch (channel) {
        case 0:
            sys.queueApuWrite(0x00, 0x30);  // Pulse1 vol=0
            break;
        case 1:
            sys.queueApuWrite(0x04, 0x30);  // Pulse2 vol=0
            break;
        case 2:
            sys.queueApuWrite(0x08, 0x80);  // Triangle off
            break;
        case 3:
            sys.queueApuWrite(0x0C, 0x30);  // Noise vol=0
            break;
    }
    g_toneChannels[channel].active = false;
    g_toneChannels[channel].lastPeriod = 0;
}

void w4_tone(uint32_t frequency, uint32_t duration,
             uint32_t volume, uint32_t flags) {
    // Parse parameters
    uint16_t freq1_raw = frequency & 0xFFFF;
    uint16_t freq2_raw = (frequency >> 16) & 0xFFFF;

    uint8_t sustain = duration & 0xFF;
    uint8_t release = (duration >> 8) & 0xFF;
    uint8_t decay   = (duration >> 16) & 0xFF;
    uint8_t attack  = (duration >> 24) & 0xFF;

    uint8_t sustainVol = volume & 0xFF;
    uint8_t peakVol    = (volume >> 8) & 0xFF;
    if (peakVol == 0) peakVol = 100;  // Default peak volume

    uint8_t channel = flags & 0x03;
    uint8_t mode    = (flags >> 2) & 0x03;
    // pan = (flags >> 4) & 0x03; // Not used (FC is mono)
    bool noteMode = (flags & 0x40) != 0;  // TONE_NOTE_MODE

    // Handle note mode: MIDI note numbers instead of Hz
    uint16_t freq1, freq2;
    if (noteMode) {
        // MIDI note mode: low byte = note (0-127), high byte = bend (0-255)
        freq1 = (uint16_t)midiFreq(freq1_raw & 0xFF, (freq1_raw >> 8) & 0xFF);
        freq2 = (freq2_raw == 0) ? 0 : (uint16_t)midiFreq(freq2_raw & 0xFF, (freq2_raw >> 8) & 0xFF);
    } else {
        freq1 = freq1_raw;
        freq2 = freq2_raw;
    }

    // Update channel state (thread-safe)
    tone_lock();
    ToneChannel* ch = &g_toneChannels[channel];
    ch->startFrame = g_toneFrameCounter;
    ch->attackFrames = attack;
    ch->decayFrames = decay;
    ch->sustainFrames = sustain;
    ch->releaseFrames = release;
    ch->freq1 = freq1;
    ch->freq2 = freq2;
    ch->peakVolume = peakVol;
    ch->sustainVolume = sustainVol;
    ch->mode = mode;
    ch->active = true;
    ch->lastPeriod = 0;  // Force initial period write
    tone_unlock();
}

void w4_toneUpdate(void) {
    tone_lock();
    g_toneFrameCounter++;

    for (int ch = 0; ch < 4; ch++) {
        ToneChannel* c = &g_toneChannels[ch];
        if (!c->active) continue;

        uint32_t elapsed = g_toneFrameCounter - c->startFrame;
        uint32_t totalFrames = c->attackFrames + c->decayFrames +
                               c->sustainFrames + c->releaseFrames;

        // Check if sound has finished
        if (elapsed >= totalFrames) {
            stopChannel(ch);
            continue;
        }

        // Calculate ADSR envelope volume
        uint8_t volume = calculateEnvelope(c, elapsed);

        // Calculate frequency (with slide if freq2 is set)
        uint16_t freq = calculateFrequency(c, elapsed, totalFrames);

        // Update APU registers
        updateChannelRegisters(ch, freq, volume, c->mode);
    }
    tone_unlock();
}

// ============================================================================
// Disk Storage (delegates to auto-save system)
// ============================================================================

uint32_t w4_diskr(void* dest, uint32_t size) {
    return w4_saveRead(dest, size);
}

uint32_t w4_diskw(const void* src, uint32_t size) {
    return w4_saveWrite(src, size);
}

void w4_trace(const char* str) {
    // Output to Serial for debugging
    #ifdef ARDUINO
    Serial.println(str);
    #endif
}
