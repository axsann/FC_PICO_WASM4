//
// WASM-4: https://wasm4.org/docs
// Extended for FC PICO 3D Drawing (256x240 Famicom mode)
// C++ version
// Version: v2026.01.10
//

#pragma once

#include <stdint.h>

#define WASM_EXPORT(name) __attribute__((export_name(name)))
#define WASM_IMPORT(name) __attribute__((import_name(name)))

// Forward declarations for exported functions
extern "C" {
    WASM_EXPORT("start") void start();
    WASM_EXPORT("update") void update();
    WASM_EXPORT("getFamicomMode") uint32_t getFamicomMode();
}

// ============================================================================
// Platform Constants (FC PICO Mode: 256x240)
// ============================================================================

constexpr int SCREEN_SIZE = 256;
constexpr int SCREEN_WIDTH = 256;
constexpr int SCREEN_HEIGHT = 240;
constexpr int FONT_SIZE = 8;
constexpr int FRAMEBUFFER_SIZE = 15360;  // 256 * 240 / 4 (2bpp)

// ============================================================================
// Memory Addresses
// ============================================================================

inline uint32_t* const PALETTE = reinterpret_cast<uint32_t*>(0x04);
inline uint16_t* const DRAW_COLORS = reinterpret_cast<uint16_t*>(0x14);
inline const uint8_t* const GAMEPAD1 = reinterpret_cast<const uint8_t*>(0x16);
inline const uint8_t* const GAMEPAD2 = reinterpret_cast<const uint8_t*>(0x17);
inline const uint8_t* const GAMEPAD3 = reinterpret_cast<const uint8_t*>(0x18);
inline const uint8_t* const GAMEPAD4 = reinterpret_cast<const uint8_t*>(0x19);
inline const int16_t* const MOUSE_X = reinterpret_cast<const int16_t*>(0x1a);
inline const int16_t* const MOUSE_Y = reinterpret_cast<const int16_t*>(0x1c);
inline const uint8_t* const MOUSE_BUTTONS = reinterpret_cast<const uint8_t*>(0x1e);
inline uint8_t* const SYSTEM_FLAGS = reinterpret_cast<uint8_t*>(0x1f);
inline uint8_t* const FC_PALETTE_ADDR = reinterpret_cast<uint8_t*>(0x20);      // FC direct palette (4 bytes)
inline uint8_t* const FC_PALETTE_FLAG = reinterpret_cast<uint8_t*>(0x24);      // FC palette mode flag
inline uint8_t* const FRAMEBUFFER = reinterpret_cast<uint8_t*>(0xa0);

// ============================================================================
// FC (Famicom/NES) Palette Constants
// ============================================================================
// Naming format: FC_[HUE]_[BRIGHTNESS]
// Brightness levels: DARK ($0x), MEDIUM ($1x), LIGHT ($2x), PALE ($3x)

// Black and White
constexpr uint8_t FC_BLACK        = 0x0F;
constexpr uint8_t FC_WHITE        = 0x20;
constexpr uint8_t FC_WHITE_PALE   = 0x30;

// Grey
constexpr uint8_t FC_GREY_DARK    = 0x00;
constexpr uint8_t FC_GREY_MEDIUM  = 0x10;
constexpr uint8_t FC_GREY_LIGHT   = 0x2D;
constexpr uint8_t FC_GREY_PALE    = 0x3D;

// Azure (Dark Blue-Violet)
constexpr uint8_t FC_AZURE_DARK   = 0x01;
constexpr uint8_t FC_AZURE_MEDIUM = 0x11;
constexpr uint8_t FC_AZURE_LIGHT  = 0x21;
constexpr uint8_t FC_AZURE_PALE   = 0x31;

// Blue
constexpr uint8_t FC_BLUE_DARK    = 0x02;
constexpr uint8_t FC_BLUE_MEDIUM  = 0x12;
constexpr uint8_t FC_BLUE_LIGHT   = 0x22;
constexpr uint8_t FC_BLUE_PALE    = 0x32;

// Violet
constexpr uint8_t FC_VIOLET_DARK   = 0x03;
constexpr uint8_t FC_VIOLET_MEDIUM = 0x13;
constexpr uint8_t FC_VIOLET_LIGHT  = 0x23;
constexpr uint8_t FC_VIOLET_PALE   = 0x33;

// Magenta
constexpr uint8_t FC_MAGENTA_DARK   = 0x04;
constexpr uint8_t FC_MAGENTA_MEDIUM = 0x14;
constexpr uint8_t FC_MAGENTA_LIGHT  = 0x24;
constexpr uint8_t FC_MAGENTA_PALE   = 0x34;

// Rose (Pink-Red)
constexpr uint8_t FC_ROSE_DARK    = 0x05;
constexpr uint8_t FC_ROSE_MEDIUM  = 0x15;
constexpr uint8_t FC_ROSE_LIGHT   = 0x25;
constexpr uint8_t FC_ROSE_PALE    = 0x35;

// Red
constexpr uint8_t FC_RED_DARK     = 0x06;
constexpr uint8_t FC_RED_MEDIUM   = 0x16;
constexpr uint8_t FC_RED_LIGHT    = 0x26;
constexpr uint8_t FC_RED_PALE     = 0x36;

// Orange
constexpr uint8_t FC_ORANGE_DARK   = 0x07;
constexpr uint8_t FC_ORANGE_MEDIUM = 0x17;
constexpr uint8_t FC_ORANGE_LIGHT  = 0x27;
constexpr uint8_t FC_ORANGE_PALE   = 0x37;

// Tan (Yellow-Orange / Brown)
constexpr uint8_t FC_TAN_DARK     = 0x08;
constexpr uint8_t FC_TAN_MEDIUM   = 0x18;
constexpr uint8_t FC_TAN_LIGHT    = 0x28;
constexpr uint8_t FC_TAN_PALE     = 0x38;

// Olive (Yellow-Green)
constexpr uint8_t FC_OLIVE_DARK   = 0x09;
constexpr uint8_t FC_OLIVE_MEDIUM = 0x19;
constexpr uint8_t FC_OLIVE_LIGHT  = 0x29;
constexpr uint8_t FC_OLIVE_PALE   = 0x39;

// Green
constexpr uint8_t FC_GREEN_DARK   = 0x0A;
constexpr uint8_t FC_GREEN_MEDIUM = 0x1A;
constexpr uint8_t FC_GREEN_LIGHT  = 0x2A;
constexpr uint8_t FC_GREEN_PALE   = 0x3A;

// Teal (Cyan-Green)
constexpr uint8_t FC_TEAL_DARK    = 0x0B;
constexpr uint8_t FC_TEAL_MEDIUM  = 0x1B;
constexpr uint8_t FC_TEAL_LIGHT   = 0x2B;
constexpr uint8_t FC_TEAL_PALE    = 0x3B;

// Cyan
constexpr uint8_t FC_CYAN_DARK    = 0x0C;
constexpr uint8_t FC_CYAN_MEDIUM  = 0x1C;
constexpr uint8_t FC_CYAN_LIGHT   = 0x2C;
constexpr uint8_t FC_CYAN_PALE    = 0x3C;

// ============================================================================
// Button Constants
// ============================================================================

constexpr uint8_t BUTTON_1 = 1;
constexpr uint8_t BUTTON_2 = 2;
constexpr uint8_t BUTTON_LEFT = 16;
constexpr uint8_t BUTTON_RIGHT = 32;
constexpr uint8_t BUTTON_UP = 64;
constexpr uint8_t BUTTON_DOWN = 128;

constexpr uint8_t MOUSE_LEFT = 1;
constexpr uint8_t MOUSE_RIGHT = 2;
constexpr uint8_t MOUSE_MIDDLE = 4;

constexpr uint8_t SYSTEM_PRESERVE_FRAMEBUFFER = 1;
constexpr uint8_t SYSTEM_HIDE_GAMEPAD_OVERLAY = 2;

// ============================================================================
// FC Palette Functions
// ============================================================================

extern "C" {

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
void setPaletteRGB();

}  // extern "C"

// ============================================================================
// 2D Drawing Functions (WASM-4 Standard)
// ============================================================================

extern "C" {

/** Copies pixels to the framebuffer. */
WASM_IMPORT("blit")
void blit(const uint8_t* data, int32_t x, int32_t y, uint32_t width, uint32_t height, uint32_t flags);

/** Copies a subregion within a larger sprite atlas to the framebuffer. */
WASM_IMPORT("blitSub")
void blitSub(const uint8_t* data, int32_t x, int32_t y, uint32_t width, uint32_t height,
    uint32_t srcX, uint32_t srcY, uint32_t stride, uint32_t flags);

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
void text(const char* str, int32_t x, int32_t y);

}  // extern "C"

// Blit Flags
constexpr uint32_t BLIT_1BPP = 0;
constexpr uint32_t BLIT_2BPP = 1;
constexpr uint32_t BLIT_FLIP_X = 2;
constexpr uint32_t BLIT_FLIP_Y = 4;
constexpr uint32_t BLIT_ROTATE = 8;

// ============================================================================
// Sound Functions
// ============================================================================

extern "C" {

/** Plays a sound tone. */
WASM_IMPORT("tone")
void tone(uint32_t frequency, uint32_t duration, uint32_t volume, uint32_t flags);

}  // extern "C"

constexpr uint32_t TONE_PULSE1 = 0;
constexpr uint32_t TONE_PULSE2 = 1;
constexpr uint32_t TONE_TRIANGLE = 2;
constexpr uint32_t TONE_NOISE = 3;
constexpr uint32_t TONE_MODE1 = 0;
constexpr uint32_t TONE_MODE2 = 4;
constexpr uint32_t TONE_MODE3 = 8;
constexpr uint32_t TONE_MODE4 = 12;
constexpr uint32_t TONE_PAN_LEFT = 16;
constexpr uint32_t TONE_PAN_RIGHT = 32;

// ============================================================================
// Tone Helper Functions
// ============================================================================

/**
 * Build frequency parameter for tone().
 * @param freq1 Start frequency in Hz
 * @param freq2 End frequency in Hz (0 = no sweep)
 */
constexpr uint32_t toneFrequency(uint32_t freq1, uint32_t freq2) {
    return freq1 | (freq2 << 16);
}

/**
 * Build duration parameter for tone() using ADSR envelope.
 * All values are in frames (60 frames = 1 second).
 */
constexpr uint32_t toneDuration(uint32_t attack, uint32_t decay, uint32_t sustain, uint32_t release) {
    return (attack << 24) | (decay << 16) | sustain | (release << 8);
}

/**
 * Build volume parameter for tone().
 * @param volume Sustain volume (0-100)
 * @param peak Peak volume for attack (0-100, 0 = same as volume)
 */
constexpr uint32_t toneVolume(uint32_t volume, uint32_t peak = 0) {
    return volume | (peak << 8);
}

/**
 * Build flags parameter for tone().
 * @param channel Channel (TONE_PULSE1, TONE_PULSE2, TONE_TRIANGLE, TONE_NOISE)
 * @param mode Duty cycle mode (TONE_MODE1-4, for pulse channels)
 * @param pan Panning (TONE_PAN_LEFT, TONE_PAN_RIGHT, or 0 for center)
 */
constexpr uint32_t toneFlags(uint32_t channel, uint32_t mode = 0, uint32_t pan = 0) {
    return channel | mode | pan;
}

// ============================================================================
// Storage Functions
// ============================================================================

extern "C" {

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

}  // extern "C"

// ============================================================================
// 3D Drawing Functions (FC PICO Extended - ArduinoGL)
// ============================================================================

extern "C" {

/**
 * Draw a 3D model from vertex data.
 * @param modelData - Pointer to float array (9 floats per triangle)
 * @param polygonCount - Number of triangles
 * @param colorData - Pointer to color data (1 byte per triangle), or nullptr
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
void flush3d();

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
void nsfStop();

/** Pause playback. */
WASM_IMPORT("nsfPause")
void nsfPause();

/** Resume playback. */
WASM_IMPORT("nsfResume")
void nsfResume();

/** Update NSF playback (call once per frame). */
WASM_IMPORT("nsfUpdate")
void nsfUpdate();

/** Check if NSF is currently playing. Returns 1 if playing. */
WASM_IMPORT("nsfIsPlaying")
uint32_t nsfIsPlaying();

/** Get the number of tracks in the loaded NSF. */
WASM_IMPORT("nsfTrackCount")
uint32_t nsfTrackCount();

/** Get the current track number (0-based). */
WASM_IMPORT("nsfCurrentTrack")
uint32_t nsfCurrentTrack();

/** Get APU register value (for visualizer). reg: 0-23 corresponding to $4000-$4017. */
WASM_IMPORT("nsfGetApuReg")
uint32_t nsfGetApuReg(uint32_t reg);

}  // extern "C"

// ============================================================================
// Coordinate Conversion Helpers
// ============================================================================

constexpr float gameToWorldX(int gameX) {
    return 0.08f * (128 - gameX);
}

constexpr float gameToWorldZ(int gameY) {
    return 0.1f * (128 - gameY);
}

// ============================================================================
// w4 Namespace (for consistency with Zig/Go style)
// ============================================================================
// Usage: w4::rect(0, 0, 256, 240) instead of rect(0, 0, 256, 240)

namespace w4 {

// Memory Pointers
inline uint32_t* const PALETTE = ::PALETTE;
inline uint16_t* const DRAW_COLORS = ::DRAW_COLORS;
inline const uint8_t* const GAMEPAD1 = ::GAMEPAD1;
inline const uint8_t* const GAMEPAD2 = ::GAMEPAD2;
inline const uint8_t* const GAMEPAD3 = ::GAMEPAD3;
inline const uint8_t* const GAMEPAD4 = ::GAMEPAD4;
inline const int16_t* const MOUSE_X = ::MOUSE_X;
inline const int16_t* const MOUSE_Y = ::MOUSE_Y;
inline const uint8_t* const MOUSE_BUTTONS = ::MOUSE_BUTTONS;
inline uint8_t* const SYSTEM_FLAGS = ::SYSTEM_FLAGS;
inline uint8_t* const FRAMEBUFFER = ::FRAMEBUFFER;

// 2D Drawing
inline void blit(const uint8_t* data, int32_t x, int32_t y, uint32_t width, uint32_t height, uint32_t flags) {
    ::blit(data, x, y, width, height, flags);
}
inline void blitSub(const uint8_t* data, int32_t x, int32_t y, uint32_t width, uint32_t height,
    uint32_t srcX, uint32_t srcY, uint32_t stride, uint32_t flags) {
    ::blitSub(data, x, y, width, height, srcX, srcY, stride, flags);
}
inline void line(int32_t x1, int32_t y1, int32_t x2, int32_t y2) { ::line(x1, y1, x2, y2); }
inline void hline(int32_t x, int32_t y, uint32_t len) { ::hline(x, y, len); }
inline void vline(int32_t x, int32_t y, uint32_t len) { ::vline(x, y, len); }
inline void oval(int32_t x, int32_t y, uint32_t width, uint32_t height) { ::oval(x, y, width, height); }
inline void rect(int32_t x, int32_t y, uint32_t width, uint32_t height) { ::rect(x, y, width, height); }
inline void text(const char* str, int32_t x, int32_t y) { ::text(str, x, y); }

// Sound
inline void tone(uint32_t frequency, uint32_t duration, uint32_t volume, uint32_t flags) {
    ::tone(frequency, duration, volume, flags);
}

// Storage
inline uint32_t diskr(void* dest, uint32_t size) { return ::diskr(dest, size); }
inline uint32_t diskw(const void* src, uint32_t size) { return ::diskw(src, size); }

// Debug
inline void trace(const char* str) { ::trace(str); }
template<typename... Args>
inline void tracef(const char* fmt, Args... args) { ::tracef(fmt, args...); }

// FC Palette
inline void setPaletteFC(uint8_t fc0, uint8_t fc1, uint8_t fc2, uint8_t fc3) {
    ::setPaletteFC(fc0, fc1, fc2, fc3);
}
inline void setPaletteRGB() { ::setPaletteRGB(); }

// 3D Drawing
inline void draw3d(const float* modelData, uint32_t polygonCount, const uint8_t* colorData,
    float x, float y, float z, uint32_t angleX, uint32_t angleY, uint32_t angleZ,
    float scale, uint32_t color) {
    ::draw3d(modelData, polygonCount, colorData, x, y, z, angleX, angleY, angleZ, scale, color);
}
inline void draw3dCube(float x, float y, float z, uint32_t angleX, uint32_t angleY, uint32_t angleZ,
    float scale, uint32_t color) {
    ::draw3dCube(x, y, z, angleX, angleY, angleZ, scale, color);
}
inline void draw3dPoint(float x, float y, float z, uint32_t color) { ::draw3dPoint(x, y, z, color); }
inline void flush3d() { ::flush3d(); }
inline void draw3dSetPerspective(float fov, float nearPlane, float farPlane) {
    ::draw3dSetPerspective(fov, nearPlane, farPlane);
}
inline void draw3dSetCamera(float eyeX, float eyeY, float eyeZ,
    float centerX, float centerY, float centerZ, float upX, float upY, float upZ) {
    ::draw3dSetCamera(eyeX, eyeY, eyeZ, centerX, centerY, centerZ, upX, upY, upZ);
}
inline void draw3dSetLight(float x, float y, float z) { ::draw3dSetLight(x, y, z); }
inline void draw3dSprite16(uint32_t chrNo, const uint8_t* sprData, float x, float y, float z, uint32_t color) {
    ::draw3dSprite16(chrNo, sprData, x, y, z, color);
}
inline void draw3dSprite8(uint32_t chrNo, const uint8_t* sprData, float x, float y, float z, uint32_t color) {
    ::draw3dSprite8(chrNo, sprData, x, y, z, color);
}
inline void draw3dSetDither(int32_t ditherAdd) { ::draw3dSetDither(ditherAdd); }

// Coordinate Helpers
constexpr float gameToWorldX(int gameX) { return ::gameToWorldX(gameX); }
constexpr float gameToWorldZ(int gameY) { return ::gameToWorldZ(gameY); }

// Tone Helpers
constexpr uint32_t toneFrequency(uint32_t freq1, uint32_t freq2) { return ::toneFrequency(freq1, freq2); }
constexpr uint32_t toneDuration(uint32_t attack, uint32_t decay, uint32_t sustain, uint32_t release) {
    return ::toneDuration(attack, decay, sustain, release);
}
constexpr uint32_t toneVolume(uint32_t volume, uint32_t peak = 0) { return ::toneVolume(volume, peak); }
constexpr uint32_t toneFlags(uint32_t channel, uint32_t mode = 0, uint32_t pan = 0) {
    return ::toneFlags(channel, mode, pan);
}

// NSF API
inline uint32_t nsfLoad(const uint8_t* data, uint32_t size) { return ::nsfLoad(data, size); }
inline void nsfPlay(uint32_t track) { ::nsfPlay(track); }
inline void nsfStop() { ::nsfStop(); }
inline void nsfPause() { ::nsfPause(); }
inline void nsfResume() { ::nsfResume(); }
inline void nsfUpdate() { ::nsfUpdate(); }
inline uint32_t nsfIsPlaying() { return ::nsfIsPlaying(); }
inline uint32_t nsfTrackCount() { return ::nsfTrackCount(); }
inline uint32_t nsfCurrentTrack() { return ::nsfCurrentTrack(); }
inline uint32_t nsfGetApuReg(uint32_t reg) { return ::nsfGetApuReg(reg); }

}  // namespace w4
