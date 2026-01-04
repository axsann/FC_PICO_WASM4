/*
    wasm4_env.h - WASM-4 environment for FC PICO

    WASM-4 compatible API implementation for native execution on RP2040.
    Based on WASM-4 specification: https://wasm4.org/docs

    Supports two modes:
    - Standard WASM-4 Mode: 160x160 (default)
    - Famicom Mode: 256x240 (full FC resolution)
*/

#ifndef wasm4_env_h
#define wasm4_env_h

#include <stdint.h>
#include <stdbool.h>
#include "wasm4_config.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Platform Constants
// ============================================================================

// Standard WASM-4 dimensions (fixed, for W4Memory structure)
#define W4_STANDARD_WIDTH  160
#define W4_STANDARD_HEIGHT 160

// Famicom Mode dimensions
#define W4_FAMICOM_WIDTH   256
#define W4_FAMICOM_HEIGHT  240

// Runtime screen dimensions (from wasm4_config.h)
// Used by drawing functions for clipping
#define W4_WIDTH  W4_LCD_WIDTH
#define W4_HEIGHT W4_LCD_HEIGHT

#define W4_FONT_SIZE 8

// ============================================================================
// Memory Layout (64KB total)
// ============================================================================

#define W4_ADDR_PALETTE       0x04
#define W4_ADDR_DRAW_COLORS   0x14
#define W4_ADDR_GAMEPAD1      0x16
#define W4_ADDR_GAMEPAD2      0x17
#define W4_ADDR_GAMEPAD3      0x18
#define W4_ADDR_GAMEPAD4      0x19
#define W4_ADDR_MOUSE_X       0x1A
#define W4_ADDR_MOUSE_Y       0x1C
#define W4_ADDR_MOUSE_BTNS    0x1E
#define W4_ADDR_SYSTEM_FLAGS  0x1F
#define W4_ADDR_FC_PALETTE    0x20  // FC direct palette (4 bytes)
#define W4_ADDR_FC_PAL_FLAG   0x24  // FC palette mode flag (1 byte)
#define W4_ADDR_FRAMEBUFFER   0xA0

// Framebuffer sizes (2bpp packed)
#define W4_FRAMEBUFFER_SIZE         (W4_STANDARD_WIDTH * W4_STANDARD_HEIGHT / 4)  // 6400 bytes
#define W4_FAMICOM_FRAMEBUFFER_SIZE (W4_FAMICOM_WIDTH * W4_FAMICOM_HEIGHT / 4)    // 15360 bytes

// ============================================================================
// Button Constants
// ============================================================================

#define W4_BUTTON_1      1
#define W4_BUTTON_2      2
#define W4_BUTTON_START  4   // FC PICO Extension
#define W4_BUTTON_SELECT 8   // FC PICO Extension
#define W4_BUTTON_LEFT   16
#define W4_BUTTON_RIGHT  32
#define W4_BUTTON_UP     64
#define W4_BUTTON_DOWN   128

// ============================================================================
// Blit Flags
// ============================================================================

#define W4_BLIT_1BPP    0
#define W4_BLIT_2BPP    1
#define W4_BLIT_FLIP_X  2
#define W4_BLIT_FLIP_Y  4
#define W4_BLIT_ROTATE  8

// ============================================================================
// System Flags
// ============================================================================

#define W4_SYSTEM_PRESERVE_FRAMEBUFFER 1
#define W4_SYSTEM_HIDE_GAMEPAD_OVERLAY 2

// ============================================================================
// Tone Flags
// ============================================================================

#define W4_TONE_PULSE1   0
#define W4_TONE_PULSE2   1
#define W4_TONE_TRIANGLE 2
#define W4_TONE_NOISE    3
#define W4_TONE_MODE1    0
#define W4_TONE_MODE2    4
#define W4_TONE_MODE3    8
#define W4_TONE_MODE4    12
#define W4_TONE_PAN_LEFT  16
#define W4_TONE_PAN_RIGHT 32

// ============================================================================
// Memory Structure
// ============================================================================

#pragma pack(push, 1)
typedef struct {
    uint8_t  _padding[4];              // 0x00-0x03
    uint32_t palette[4];               // 0x04-0x13 (4 colors, RGBA format)
    uint16_t drawColors;               // 0x14-0x15
    uint8_t  gamepads[4];              // 0x16-0x19
    int16_t  mouseX;                   // 0x1A-0x1B
    int16_t  mouseY;                   // 0x1C-0x1D
    uint8_t  mouseButtons;             // 0x1E
    uint8_t  systemFlags;              // 0x1F
    uint8_t  fcPalette[4];             // 0x20-0x23: FC direct palette indices
    uint8_t  fcPaletteFlag;            // 0x24: FC palette mode (1=FC direct, 0=RGB)
    uint8_t  _reserved[123];           // 0x25-0x9F
    uint8_t  framebuffer[W4_FRAMEBUFFER_SIZE]; // 0xA0-0x19FF
    uint8_t  userMemory[58976];        // 0x1A00-0xFFFF
} W4Memory;
#pragma pack(pop)

// ============================================================================
// Global Memory Access
// ============================================================================

extern W4Memory* w4_memory;

// Convenience macros for cart code
#define PALETTE      (w4_memory->palette)
#define DRAW_COLORS  (&w4_memory->drawColors)
#define GAMEPAD1     (&w4_memory->gamepads[0])
#define GAMEPAD2     (&w4_memory->gamepads[1])
#define GAMEPAD3     (&w4_memory->gamepads[2])
#define GAMEPAD4     (&w4_memory->gamepads[3])
#define MOUSE_X      (&w4_memory->mouseX)
#define MOUSE_Y      (&w4_memory->mouseY)
#define MOUSE_BUTTONS (&w4_memory->mouseButtons)
#define SYSTEM_FLAGS (&w4_memory->systemFlags)
#define FRAMEBUFFER  (w4_memory->framebuffer)

// ============================================================================
// Runtime Functions
// ============================================================================

// Initialize WASM-4 runtime
void w4_runtimeInit(void);

// Set gamepad state (called each frame with FC controller input)
void w4_runtimeSetGamepad(int idx, uint8_t gamepad);

// Update frame (calls start() on first frame, then update())
void w4_runtimeUpdate(void);

// Clear framebuffer
void w4_framebufferClear(void);

// Get framebuffer pointer (2bpp packed)
uint8_t* w4_getFramebuffer(void);

// Initialize framebuffer mode (call after g_famicom_mode is set)
void w4_initFramebufferMode(void);

// ============================================================================
// Drawing API (env imports)
// ============================================================================

void w4_blit(const uint8_t* sprite, int32_t x, int32_t y,
             uint32_t width, uint32_t height, uint32_t flags);

void w4_blitSub(const uint8_t* sprite, int32_t x, int32_t y,
                uint32_t width, uint32_t height,
                uint32_t srcX, uint32_t srcY, uint32_t stride, uint32_t flags);

void w4_line(int32_t x1, int32_t y1, int32_t x2, int32_t y2);

void w4_hline(int32_t x, int32_t y, uint32_t len);

void w4_vline(int32_t x, int32_t y, uint32_t len);

void w4_oval(int32_t x, int32_t y, uint32_t width, uint32_t height);

void w4_rect(int32_t x, int32_t y, uint32_t width, uint32_t height);

void w4_text(const char* text, int32_t x, int32_t y);

// ============================================================================
// Sound API
// ============================================================================

void w4_tone(uint32_t frequency, uint32_t duration,
             uint32_t volume, uint32_t flags);

// Called every frame to update tone envelopes and frequency slides
void w4_toneUpdate(void);

// ============================================================================
// Storage API
// ============================================================================

uint32_t w4_diskr(void* dest, uint32_t size);

uint32_t w4_diskw(const void* src, uint32_t size);

// ============================================================================
// FC Palette API
// ============================================================================

// Set palette using FC palette indices directly (bypasses RGB->FC conversion)
void w4_setPaletteFC(uint8_t fc0, uint8_t fc1, uint8_t fc2, uint8_t fc3);

// Reset to standard RGB palette mode
void w4_setPaletteRGB(void);

// ============================================================================
// Debug API
// ============================================================================

void w4_trace(const char* str);

// ============================================================================
// Cart Callbacks (implemented by the game)
// ============================================================================

// Called once on startup
void w4_start(void);

// Called every frame (60fps)
void w4_update(void);

#ifdef __cplusplus
}
#endif

#endif // wasm4_env_h
