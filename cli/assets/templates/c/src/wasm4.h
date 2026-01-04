//
// WASM-4: https://wasm4.org/docs
// Extended for FC PICO 3D Drawing (256x240 Famicom mode)
// Version: v2026.01.10
//

#pragma once

#include <stdint.h>

#define WASM_EXPORT(name) __attribute__((export_name(name)))
#define WASM_IMPORT(name) __attribute__((import_name(name)))

// Entry points (implement in main.c)
WASM_EXPORT("start") void start(void);
WASM_EXPORT("update") void update(void);
WASM_EXPORT("getFamicomMode") uint32_t getFamicomMode(void);

// ============================================================================
// Platform Constants (FC PICO Mode: 256x240)
// ============================================================================

#define SCREEN_SIZE 256
#define SCREEN_WIDTH 256
#define SCREEN_HEIGHT 240
#define FONT_SIZE 8
#define FRAMEBUFFER_SIZE 15360  // 256 * 240 / 4 (2bpp)

// ============================================================================
// Memory Addresses
// ============================================================================

#define PALETTE ((uint32_t*)0x04)
#define DRAW_COLORS ((uint16_t*)0x14)
#define GAMEPAD1 ((const uint8_t*)0x16)
#define GAMEPAD2 ((const uint8_t*)0x17)
#define GAMEPAD3 ((const uint8_t*)0x18)
#define GAMEPAD4 ((const uint8_t*)0x19)
#define MOUSE_X ((const int16_t*)0x1a)
#define MOUSE_Y ((const int16_t*)0x1c)
#define MOUSE_BUTTONS ((const uint8_t*)0x1e)
#define SYSTEM_FLAGS ((uint8_t*)0x1f)
#define FC_PALETTE_ADDR ((uint8_t*)0x20)      // FC direct palette (4 bytes)
#define FC_PALETTE_FLAG ((uint8_t*)0x24)      // FC palette mode flag
#define FRAMEBUFFER ((uint8_t*)0xa0)

// ============================================================================
// FC (Famicom/NES) Palette Constants
// ============================================================================
// Naming format: FC_[HUE]_[BRIGHTNESS]
// Brightness levels: DARK ($0x), MEDIUM ($1x), LIGHT ($2x), PALE ($3x)

// Black and White
#define FC_BLACK        0x0F
#define FC_WHITE        0x20
#define FC_WHITE_PALE   0x30

// Grey
#define FC_GREY_DARK    0x00
#define FC_GREY_MEDIUM  0x10
#define FC_GREY_LIGHT   0x2D
#define FC_GREY_PALE    0x3D

// Azure (Dark Blue-Violet)
#define FC_AZURE_DARK   0x01
#define FC_AZURE_MEDIUM 0x11
#define FC_AZURE_LIGHT  0x21
#define FC_AZURE_PALE   0x31

// Blue
#define FC_BLUE_DARK    0x02
#define FC_BLUE_MEDIUM  0x12
#define FC_BLUE_LIGHT   0x22
#define FC_BLUE_PALE    0x32

// Violet
#define FC_VIOLET_DARK   0x03
#define FC_VIOLET_MEDIUM 0x13
#define FC_VIOLET_LIGHT  0x23
#define FC_VIOLET_PALE   0x33

// Magenta
#define FC_MAGENTA_DARK   0x04
#define FC_MAGENTA_MEDIUM 0x14
#define FC_MAGENTA_LIGHT  0x24
#define FC_MAGENTA_PALE   0x34

// Rose (Pink-Red)
#define FC_ROSE_DARK    0x05
#define FC_ROSE_MEDIUM  0x15
#define FC_ROSE_LIGHT   0x25
#define FC_ROSE_PALE    0x35

// Red
#define FC_RED_DARK     0x06
#define FC_RED_MEDIUM   0x16
#define FC_RED_LIGHT    0x26
#define FC_RED_PALE     0x36

// Orange
#define FC_ORANGE_DARK   0x07
#define FC_ORANGE_MEDIUM 0x17
#define FC_ORANGE_LIGHT  0x27
#define FC_ORANGE_PALE   0x37

// Tan (Yellow-Orange / Brown)
#define FC_TAN_DARK     0x08
#define FC_TAN_MEDIUM   0x18
#define FC_TAN_LIGHT    0x28
#define FC_TAN_PALE     0x38

// Olive (Yellow-Green)
#define FC_OLIVE_DARK   0x09
#define FC_OLIVE_MEDIUM 0x19
#define FC_OLIVE_LIGHT  0x29
#define FC_OLIVE_PALE   0x39

// Green
#define FC_GREEN_DARK   0x0A
#define FC_GREEN_MEDIUM 0x1A
#define FC_GREEN_LIGHT  0x2A
#define FC_GREEN_PALE   0x3A

// Teal (Cyan-Green)
#define FC_TEAL_DARK    0x0B
#define FC_TEAL_MEDIUM  0x1B
#define FC_TEAL_LIGHT   0x2B
#define FC_TEAL_PALE    0x3B

// Cyan
#define FC_CYAN_DARK    0x0C
#define FC_CYAN_MEDIUM  0x1C
#define FC_CYAN_LIGHT   0x2C
#define FC_CYAN_PALE    0x3C

// ============================================================================
// FC Palette Functions
// ============================================================================

/**
 * Set palette using FC palette indices directly.
 * Bypasses RGB->FC conversion for exact color matching.
 * @param fc0 FC palette index for color 0 (0x00-0x3F)
 * @param fc1 FC palette index for color 1
 * @param fc2 FC palette index for color 2
 * @param fc3 FC palette index for color 3
 */
WASM_IMPORT("setPaletteFC")
void setPaletteFC(uint8_t fc0, uint8_t fc1, uint8_t fc2, uint8_t fc3);

/** Reset to standard RGB palette mode. */
WASM_IMPORT("setPaletteRGB")
void setPaletteRGB(void);

// Button constants
#define BUTTON_1 1
#define BUTTON_2 2
#define BUTTON_LEFT 16
#define BUTTON_RIGHT 32
#define BUTTON_UP 64
#define BUTTON_DOWN 128

#define MOUSE_LEFT 1
#define MOUSE_RIGHT 2
#define MOUSE_MIDDLE 4

#define SYSTEM_PRESERVE_FRAMEBUFFER 1
#define SYSTEM_HIDE_GAMEPAD_OVERLAY 2

// ============================================================================
// 2D Drawing Functions (WASM-4 Standard)
// ============================================================================

/** Copies pixels to the framebuffer. */
WASM_IMPORT("blit")
void blit(const uint8_t* data, int32_t x, int32_t y, uint32_t width, uint32_t height, uint32_t flags);

/** Copies a subregion within a larger sprite atlas to the framebuffer. */
WASM_IMPORT("blitSub")
void blitSub(const uint8_t* data, int32_t x, int32_t y, uint32_t width, uint32_t height,
    uint32_t srcX, uint32_t srcY, uint32_t stride, uint32_t flags);

#define BLIT_1BPP 0
#define BLIT_2BPP 1
#define BLIT_FLIP_X 2
#define BLIT_FLIP_Y 4
#define BLIT_ROTATE 8

/** Draws a line between two points. */
WASM_IMPORT("line")
void line(int32_t x1, int32_t y1, int32_t x2, int32_t y2);

/** Draws a horizontal line. */
WASM_IMPORT("hline")
void hline(int32_t x, int32_t y, uint32_t len);

/** Draws a vertical line. */
WASM_IMPORT("vline")
void vline(int32_t x, int32_t y, uint32_t len);

/** Draws an oval (or circle). */
WASM_IMPORT("oval")
void oval(int32_t x, int32_t y, uint32_t width, uint32_t height);

/** Draws a rectangle. */
WASM_IMPORT("rect")
void rect(int32_t x, int32_t y, uint32_t width, uint32_t height);

/** Draws text using the built-in system font. */
WASM_IMPORT("text")
void text(const char* text, int32_t x, int32_t y);

// ============================================================================
// Sound Functions
// ============================================================================

/** Plays a sound tone. */
WASM_IMPORT("tone")
void tone(uint32_t frequency, uint32_t duration, uint32_t volume, uint32_t flags);

#define TONE_PULSE1 0
#define TONE_PULSE2 1
#define TONE_TRIANGLE 2
#define TONE_NOISE 3
#define TONE_MODE1 0
#define TONE_MODE2 4
#define TONE_MODE3 8
#define TONE_MODE4 12
#define TONE_PAN_LEFT 16
#define TONE_PAN_RIGHT 32

// ============================================================================
// Tone Helper Functions
// ============================================================================

/**
 * Build frequency parameter for tone().
 * @param freq1 Start frequency in Hz
 * @param freq2 End frequency in Hz (0 = no sweep)
 */
static inline uint32_t toneFrequency(uint32_t freq1, uint32_t freq2) {
    return freq1 | (freq2 << 16);
}

/**
 * Build duration parameter for tone() using ADSR envelope.
 * All values are in frames (60 frames = 1 second).
 */
static inline uint32_t toneDuration(uint32_t attack, uint32_t decay, uint32_t sustain, uint32_t release) {
    return (attack << 24) | (decay << 16) | sustain | (release << 8);
}

/**
 * Build volume parameter for tone().
 * @param volume Sustain volume (0-100)
 * @param peak Peak volume for attack (0-100, 0 = same as volume)
 */
static inline uint32_t toneVolume(uint32_t volume, uint32_t peak) {
    return volume | (peak << 8);
}

/**
 * Build flags parameter for tone().
 * @param channel Channel (TONE_PULSE1, TONE_PULSE2, TONE_TRIANGLE, TONE_NOISE)
 * @param mode Duty cycle mode (TONE_MODE1-4, for pulse channels)
 * @param pan Panning (TONE_PAN_LEFT, TONE_PAN_RIGHT, or 0 for center)
 */
static inline uint32_t toneFlags(uint32_t channel, uint32_t mode, uint32_t pan) {
    return channel | mode | pan;
}

// ============================================================================
// Storage Functions
// ============================================================================

/** Reads up to `size` bytes from persistent storage into the pointer `dest`. */
WASM_IMPORT("diskr")
uint32_t diskr(void* dest, uint32_t size);

/** Writes up to `size` bytes from the pointer `src` into persistent storage. */
WASM_IMPORT("diskw")
uint32_t diskw(const void* src, uint32_t size);

/** Prints a message to the debug console. */
WASM_IMPORT("trace")
void trace(const char* str);

/** Prints a formatted message to the debug console. */
__attribute__((__format__(__printf__, 1, 2)))
WASM_IMPORT("tracef")
void tracef(const char* fmt, ...);

// ============================================================================
// 3D Drawing Functions (FC PICO Extended - ArduinoGL)
// ============================================================================

/**
 * Draw a 3D model from vertex data.
 * @param modelData - Pointer to float array (9 floats per triangle)
 * @param polygonCount - Number of triangles
 * @param colorData - Pointer to color data (1 byte per triangle), or NULL
 * @param x, y, z - World position
 * @param angleX, angleY, angleZ - Rotation (0-255 = 0-360 degrees)
 * @param scale - Scale factor
 * @param color - Default color (1-4)
 */
WASM_IMPORT("draw3d")
void draw3d(const float* modelData, uint32_t polygonCount, const uint8_t* colorData,
    float x, float y, float z,
    uint32_t angleX, uint32_t angleY, uint32_t angleZ,
    float scale, uint32_t color);

/**
 * Draw a 3D cube.
 * @param x, y, z - World position
 * @param angleX, angleY, angleZ - Rotation (0-255 = 0-360 degrees)
 * @param scale - Scale factor
 * @param color - Color (1-4)
 */
WASM_IMPORT("draw3dCube")
void draw3dCube(float x, float y, float z,
    uint32_t angleX, uint32_t angleY, uint32_t angleZ,
    float scale, uint32_t color);

/**
 * Draw a 3D point (for stars, particles).
 * @param x, y, z - World position
 * @param color - Color (1-4)
 */
WASM_IMPORT("draw3dPoint")
void draw3dPoint(float x, float y, float z, uint32_t color);

/**
 * Flush 3D rendering to framebuffer.
 * Call this after 3D drawing to allow 2D drawing on top.
 */
WASM_IMPORT("flush3d")
void flush3d(void);

/**
 * Set perspective projection.
 * @param fov - Field of view in degrees
 * @param nearPlane - Near clipping plane
 * @param farPlane - Far clipping plane
 */
WASM_IMPORT("draw3dSetPerspective")
void draw3dSetPerspective(float fov, float nearPlane, float farPlane);

/**
 * Set camera position and orientation.
 * @param eyeX, eyeY, eyeZ - Camera position
 * @param centerX, centerY, centerZ - Look-at target
 * @param upX, upY, upZ - Up vector
 */
WASM_IMPORT("draw3dSetCamera")
void draw3dSetCamera(float eyeX, float eyeY, float eyeZ,
    float centerX, float centerY, float centerZ,
    float upX, float upY, float upZ);

/**
 * Set light direction.
 * @param x, y, z - Light direction vector
 */
WASM_IMPORT("draw3dSetLight")
void draw3dSetLight(float x, float y, float z);

/**
 * Draw a 16x16 sprite in 3D space.
 * The sprite is composed of 4 CHR tiles (2x2 grid).
 * @param chrNo - CHR number for top-left tile
 * @param sprData - Pointer to CHR data (4096 bytes = 256 CHRs, 16 bytes each)
 * @param x, y, z - World position
 * @param color - Color (1-4)
 */
WASM_IMPORT("draw3dSprite16")
void draw3dSprite16(uint32_t chrNo, const uint8_t* sprData,
    float x, float y, float z, uint32_t color);

/**
 * Draw an 8x8 sprite in 3D space.
 * @param chrNo - CHR number
 * @param sprData - Pointer to CHR data
 * @param x, y, z - World position
 * @param color - Color (1-4)
 */
WASM_IMPORT("draw3dSprite8")
void draw3dSprite8(uint32_t chrNo, const uint8_t* sprData,
    float x, float y, float z, uint32_t color);

/**
 * Set dithering offset for 3D shading control.
 * @param ditherAdd - Offset value (-15 to +15, negative=brighter, positive=darker)
 */
WASM_IMPORT("draw3dSetDither")
void draw3dSetDither(int32_t ditherAdd);

// ============================================================================
// Coordinate Conversion Helpers
// ============================================================================

static inline float gameToWorldX(int gameX) {
    return 0.08f * (128 - gameX);
}

static inline float gameToWorldZ(int gameY) {
    return 0.1f * (128 - gameY);
}

// ============================================================================
// w4_ Namespace Aliases (for consistency with Zig/Go style)
// ============================================================================
// Usage: w4_rect(0, 0, 256, 240) instead of rect(0, 0, 256, 240)

// 2D Drawing
#define w4_blit blit
#define w4_blitSub blitSub
#define w4_line line
#define w4_hline hline
#define w4_vline vline
#define w4_oval oval
#define w4_rect rect
#define w4_text text

// Sound
#define w4_tone tone

// Storage
#define w4_diskr diskr
#define w4_diskw diskw

// Debug
#define w4_trace trace
#define w4_tracef tracef

// FC Palette
#define w4_setPaletteFC setPaletteFC
#define w4_setPaletteRGB setPaletteRGB

// 3D Drawing (FC PICO Extended)
#define w4_draw3d draw3d
#define w4_draw3dCube draw3dCube
#define w4_draw3dPoint draw3dPoint
#define w4_flush3d flush3d
#define w4_draw3dSetPerspective draw3dSetPerspective
#define w4_draw3dSetCamera draw3dSetCamera
#define w4_draw3dSetLight draw3dSetLight
#define w4_draw3dSprite16 draw3dSprite16
#define w4_draw3dSprite8 draw3dSprite8
#define w4_draw3dSetDither draw3dSetDither

// Coordinate Helpers
#define w4_gameToWorldX gameToWorldX
#define w4_gameToWorldZ gameToWorldZ

// Memory Pointers (uppercase for consistency with WASM-4 convention)
#define W4_PALETTE PALETTE
#define W4_DRAW_COLORS DRAW_COLORS
#define W4_GAMEPAD1 GAMEPAD1
#define W4_GAMEPAD2 GAMEPAD2
#define W4_GAMEPAD3 GAMEPAD3
#define W4_GAMEPAD4 GAMEPAD4
#define W4_MOUSE_X MOUSE_X
#define W4_MOUSE_Y MOUSE_Y
#define W4_MOUSE_BUTTONS MOUSE_BUTTONS
#define W4_SYSTEM_FLAGS SYSTEM_FLAGS
#define W4_FRAMEBUFFER FRAMEBUFFER

// ============================================================================
// NSF API (FC PICO Extension)
// ============================================================================

/** Load an NSF file from memory. Returns 1 on success, 0 on failure. */
WASM_IMPORT("nsfLoad")
uint32_t nsfLoad(const uint8_t* data, uint32_t size);

/** Start playing a track (0-based index). */
WASM_IMPORT("nsfPlay")
void nsfPlay(uint32_t track);

/** Stop playback. */
WASM_IMPORT("nsfStop")
void nsfStop(void);

/** Pause playback. */
WASM_IMPORT("nsfPause")
void nsfPause(void);

/** Resume playback. */
WASM_IMPORT("nsfResume")
void nsfResume(void);

/** Update NSF playback (call once per frame). */
WASM_IMPORT("nsfUpdate")
void nsfUpdate(void);

/** Check if NSF is currently playing. Returns 1 if playing. */
WASM_IMPORT("nsfIsPlaying")
uint32_t nsfIsPlaying(void);

/** Get the number of tracks in the loaded NSF. */
WASM_IMPORT("nsfTrackCount")
uint32_t nsfTrackCount(void);

/** Get the current track number (0-based). */
WASM_IMPORT("nsfCurrentTrack")
uint32_t nsfCurrentTrack(void);

/** Get APU register value (for visualizer). reg: 0-23 corresponding to $4000-$4017. */
WASM_IMPORT("nsfGetApuReg")
uint32_t nsfGetApuReg(uint32_t reg);

// NSF w4_ namespace aliases
#define w4_nsfLoad nsfLoad
#define w4_nsfPlay nsfPlay
#define w4_nsfStop nsfStop
#define w4_nsfPause nsfPause
#define w4_nsfResume nsfResume
#define w4_nsfUpdate nsfUpdate
#define w4_nsfIsPlaying nsfIsPlaying
#define w4_nsfTrackCount nsfTrackCount
#define w4_nsfCurrentTrack nsfCurrentTrack
#define w4_nsfGetApuReg nsfGetApuReg
