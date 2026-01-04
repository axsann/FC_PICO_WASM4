//
// WASM-4: https://wasm4.org/docs
// Extended for FC PICO 3D Drawing
// Version: v2026.01.10
//

// ============================================================================
// Famicom Mode Configuration
// ============================================================================
// C runtime detects this function to enable Famicom mode (256x240)
export function getFamicomMode(): u32 {
    return 1;  // This game uses Famicom mode
}

// For compatibility
export const IS_FAMICOM_MODE: bool = true;

// Platform Constants (FC PICO mode)
export const SCREEN_WIDTH: u32 = 256;
export const SCREEN_HEIGHT: u32 = 240;
export const SCREEN_SIZE: u32 = 160;  // Keep for WASM-4 compatibility
export const FONT_SIZE: u32 = 8;

// ============================================================================
// Memory Addresses
// ============================================================================
export const PALETTE: usize = 0x04;
export const DRAW_COLORS: usize = 0x14;
export const GAMEPAD1: usize = 0x16;
export const GAMEPAD2: usize = 0x17;
export const GAMEPAD3: usize = 0x18;
export const GAMEPAD4: usize = 0x19;
export const MOUSE_X: usize = 0x1a;
export const MOUSE_Y: usize = 0x1c;
export const MOUSE_BUTTONS: usize = 0x1e;
export const SYSTEM_FLAGS: usize = 0x1f;
export const FC_PALETTE: usize = 0x20;      // FC direct palette (4 bytes)
export const FC_PALETTE_FLAG: usize = 0x24; // FC palette mode flag
export const FRAMEBUFFER: usize = 0xa0;

// ============================================================================
// FC (Famicom/NES) Palette Constants
// ============================================================================
// Naming format: FC_[HUE]_[BRIGHTNESS]
// Brightness levels: DARK ($0x), MEDIUM ($1x), LIGHT ($2x), PALE ($3x)

// Black and White
export const FC_BLACK: u8 = 0x0F;
export const FC_WHITE: u8 = 0x20;
export const FC_WHITE_PALE: u8 = 0x30;

// Grey
export const FC_GREY_DARK: u8 = 0x00;
export const FC_GREY_MEDIUM: u8 = 0x10;
export const FC_GREY_LIGHT: u8 = 0x2D;
export const FC_GREY_PALE: u8 = 0x3D;

// Azure (Dark Blue-Violet)
export const FC_AZURE_DARK: u8 = 0x01;
export const FC_AZURE_MEDIUM: u8 = 0x11;
export const FC_AZURE_LIGHT: u8 = 0x21;
export const FC_AZURE_PALE: u8 = 0x31;

// Blue
export const FC_BLUE_DARK: u8 = 0x02;
export const FC_BLUE_MEDIUM: u8 = 0x12;
export const FC_BLUE_LIGHT: u8 = 0x22;
export const FC_BLUE_PALE: u8 = 0x32;

// Violet
export const FC_VIOLET_DARK: u8 = 0x03;
export const FC_VIOLET_MEDIUM: u8 = 0x13;
export const FC_VIOLET_LIGHT: u8 = 0x23;
export const FC_VIOLET_PALE: u8 = 0x33;

// Magenta
export const FC_MAGENTA_DARK: u8 = 0x04;
export const FC_MAGENTA_MEDIUM: u8 = 0x14;
export const FC_MAGENTA_LIGHT: u8 = 0x24;
export const FC_MAGENTA_PALE: u8 = 0x34;

// Rose (Pink-Red)
export const FC_ROSE_DARK: u8 = 0x05;
export const FC_ROSE_MEDIUM: u8 = 0x15;
export const FC_ROSE_LIGHT: u8 = 0x25;
export const FC_ROSE_PALE: u8 = 0x35;

// Red
export const FC_RED_DARK: u8 = 0x06;
export const FC_RED_MEDIUM: u8 = 0x16;
export const FC_RED_LIGHT: u8 = 0x26;
export const FC_RED_PALE: u8 = 0x36;

// Orange
export const FC_ORANGE_DARK: u8 = 0x07;
export const FC_ORANGE_MEDIUM: u8 = 0x17;
export const FC_ORANGE_LIGHT: u8 = 0x27;
export const FC_ORANGE_PALE: u8 = 0x37;

// Tan (Yellow-Orange / Brown)
export const FC_TAN_DARK: u8 = 0x08;
export const FC_TAN_MEDIUM: u8 = 0x18;
export const FC_TAN_LIGHT: u8 = 0x28;
export const FC_TAN_PALE: u8 = 0x38;

// Olive (Yellow-Green)
export const FC_OLIVE_DARK: u8 = 0x09;
export const FC_OLIVE_MEDIUM: u8 = 0x19;
export const FC_OLIVE_LIGHT: u8 = 0x29;
export const FC_OLIVE_PALE: u8 = 0x39;

// Green
export const FC_GREEN_DARK: u8 = 0x0A;
export const FC_GREEN_MEDIUM: u8 = 0x1A;
export const FC_GREEN_LIGHT: u8 = 0x2A;
export const FC_GREEN_PALE: u8 = 0x3A;

// Teal (Cyan-Green)
export const FC_TEAL_DARK: u8 = 0x0B;
export const FC_TEAL_MEDIUM: u8 = 0x1B;
export const FC_TEAL_LIGHT: u8 = 0x2B;
export const FC_TEAL_PALE: u8 = 0x3B;

// Cyan
export const FC_CYAN_DARK: u8 = 0x0C;
export const FC_CYAN_MEDIUM: u8 = 0x1C;
export const FC_CYAN_LIGHT: u8 = 0x2C;
export const FC_CYAN_PALE: u8 = 0x3C;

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
// @ts-ignore: decorator
@external("env", "setPaletteFC")
export declare function setPaletteFC(fc0: u8, fc1: u8, fc2: u8, fc3: u8): void;

/**
 * Reset to standard RGB palette mode.
 * After calling this, use PALETTE memory to set colors.
 */
// @ts-ignore: decorator
@external("env", "setPaletteRGB")
export declare function setPaletteRGB(): void;

// ============================================================================
// Button Constants
// ============================================================================
export const BUTTON_1: u8 = 1;
export const BUTTON_2: u8 = 2;
export const BUTTON_LEFT: u8 = 16;
export const BUTTON_RIGHT: u8 = 32;
export const BUTTON_UP: u8 = 64;
export const BUTTON_DOWN: u8 = 128;

export const MOUSE_LEFT: u8 = 1;
export const MOUSE_RIGHT: u8 = 2;
export const MOUSE_MIDDLE: u8 = 4;

export const SYSTEM_PRESERVE_FRAMEBUFFER: u8 = 1;
export const SYSTEM_HIDE_GAMEPAD_OVERLAY: u8 = 2;

// ============================================================================
// DRAW_COLORS Helper Functions
// ============================================================================

/**
 * Set all 4 draw colors at once.
 * @param c1 Primary color (1-4, or 0 for transparent)
 * @param c2 Secondary color (stroke for shapes, sprite color 1)
 * @param c3 Sprite color 2
 * @param c4 Sprite color 3
 */
export function setColors(c1: u8, c2: u8 = 0, c3: u8 = 0, c4: u8 = 0): void {
    store<u16>(DRAW_COLORS, u16(c1) | (u16(c2) << 4) | (u16(c3) << 8) | (u16(c4) << 12));
}

/**
 * Set fill color only (no stroke).
 */
export function setFillColor(fill: u8): void {
    store<u16>(DRAW_COLORS, u16(fill));
}

/**
 * Set fill and stroke colors.
 */
export function setFillStroke(fill: u8, stroke: u8): void {
    store<u16>(DRAW_COLORS, u16(fill) | (u16(stroke) << 4));
}

// ============================================================================
// 2D Drawing Functions (WASM-4 Standard)
// ============================================================================

/** Copies pixels to the framebuffer. */
// @ts-ignore: decorator
@external("env", "blit")
export declare function blit(
    spritePtr: usize,
    x: i32,
    y: i32,
    width: u32,
    height: u32,
    flags: u32
): void;

/** Copies a subregion within a larger sprite atlas to the framebuffer. */
// @ts-ignore: decorator
@external("env", "blitSub")
export declare function blitSub(
    spritePtr: usize,
    x: i32,
    y: i32,
    width: u32,
    height: u32,
    srcX: u32,
    srcY: u32,
    stride: i32,
    flags: u32
): void;

export const BLIT_1BPP: u32 = 0;
export const BLIT_2BPP: u32 = 1;
export const BLIT_FLIP_X: u32 = 2;
export const BLIT_FLIP_Y: u32 = 4;
export const BLIT_ROTATE: u32 = 8;

/** Draws a line between two points. */
// @ts-ignore: decorator
@external("env", "line")
export declare function line(x1: i32, y1: i32, x2: i32, y2: i32): void;

/** Draws a horizontal line. */
// @ts-ignore: decorator
@external("env", "hline")
export declare function hline(x: i32, y: i32, len: u32): void;

/** Draws a vertical line. */
// @ts-ignore: decorator
@external("env", "vline")
export declare function vline(x: i32, y: i32, len: u32): void;

/** Draws an oval (or circle). */
// @ts-ignore: decorator
@external("env", "oval")
export declare function oval(x: i32, y: i32, width: u32, height: u32): void;

/** Draws a rectangle. */
// @ts-ignore: decorator
@external("env", "rect")
export declare function rect(x: i32, y: i32, width: u32, height: u32): void;

/** Draws text using the built-in system font. */
export function text(str: string, x: i32, y: i32): void {
    const byteLength = load<u32>(changetype<usize>(str) - 4);
    textUtf16(str, byteLength, x, y);
}

// @ts-ignore: decorator
@external("env", "textUtf16")
declare function textUtf16(text: string, byteLength: u32, x: i32, y: i32): void;

// ============================================================================
// Sound Functions
// ============================================================================

/** Plays a sound tone. */
// @ts-ignore: decorator
@external("env", "tone")
export declare function tone(frequency: u32, duration: u32, volume: u32, flags: u32): void;

export const TONE_PULSE1: u32 = 0;
export const TONE_PULSE2: u32 = 1;
export const TONE_TRIANGLE: u32 = 2;
export const TONE_NOISE: u32 = 3;
export const TONE_MODE1: u32 = 0;
export const TONE_MODE2: u32 = 4;
export const TONE_MODE3: u32 = 8;
export const TONE_MODE4: u32 = 12;
export const TONE_PAN_LEFT: u32 = 16;
export const TONE_PAN_RIGHT: u32 = 32;

// ============================================================================
// Tone Helper Functions
// ============================================================================

/**
 * Build frequency parameter for tone().
 * @param freq1 Start frequency in Hz
 * @param freq2 End frequency in Hz (0 = no sweep)
 */
export function toneFrequency(freq1: u32, freq2: u32): u32 {
    return freq1 | (freq2 << 16);
}

/**
 * Build duration parameter for tone() using ADSR envelope.
 * All values are in frames (60 frames = 1 second).
 * @param attack Attack time
 * @param decay Decay time
 * @param sustain Sustain time
 * @param release Release time
 */
export function toneDuration(attack: u32, decay: u32, sustain: u32, release: u32): u32 {
    return (attack << 24) | (decay << 16) | sustain | (release << 8);
}

/**
 * Build volume parameter for tone().
 * @param volume Sustain volume (0-100)
 * @param peak Peak volume for attack (0-100, 0 = same as volume)
 */
export function toneVolume(volume: u32, peak: u32 = 0): u32 {
    return volume | (peak << 8);
}

/**
 * Build flags parameter for tone().
 * @param channel Channel (TONE_PULSE1, TONE_PULSE2, TONE_TRIANGLE, TONE_NOISE)
 * @param mode Duty cycle mode (TONE_MODE1-4, for pulse channels)
 * @param pan Panning (TONE_PAN_LEFT, TONE_PAN_RIGHT, or 0 for center)
 */
export function toneFlags(channel: u32, mode: u32 = 0, pan: u32 = 0): u32 {
    return channel | mode | pan;
}

// ============================================================================
// Storage Functions
// ============================================================================

/** Reads up to `size` bytes from persistent storage into the pointer `destPtr`. */
// @ts-ignore: decorator
@external("env", "diskr")
export declare function diskr(dest: usize, size: u32): u32;

/** Writes up to `size` bytes from the pointer `srcPtr` into persistent storage. */
// @ts-ignore: decorator
@external("env", "diskw")
export declare function diskw(src: usize, size: u32): u32;

// ============================================================================
// Debug Functions
// ============================================================================

/** Prints a message to the debug console. */
export function trace(str: string): void {
    const ptr = changetype<usize>(str);
    const byteLength = load<u32>(ptr - 4);
    traceUtf16(ptr, byteLength);
}

// @ts-ignore: decorator
@external("env", "traceUtf16")
declare function traceUtf16(str: usize, byteLength: u32): void;

// Pass abort messages to trace()
export function abortHandler(
    message: string | null,
    fileName: string | null,
    lineNumber: u32,
    columnNumber: u32
): void {
    const ptr = changetype<usize>(message);
    if (ptr != 0) {
        const byteLength = load<u32>(ptr - 4);
        traceUtf16(ptr, byteLength);
    }
}

// Avoid requiring an external seed
export function seedHandler(): f64 {
    return 0;
}

// ============================================================================
// 3D Drawing Functions (FC PICO Extended - ArduinoGL)
// ============================================================================

/** Initialize 3D rendering for this frame. */
// @ts-ignore: decorator
@external("env", "draw3dBegin")
export declare function draw3dBegin(): void;

/**
 * Draw a 3D model.
 * @param modelPtr - Pointer to float array (9 floats per triangle)
 * @param polygonCount - Number of triangles
 * @param colorPtr - Pointer to color data (1 byte per triangle), or 0 for default
 * @param x, y, z - World position
 * @param angleX, angleY, angleZ - Rotation (0-255 = 0-360 degrees)
 * @param scale - Scale factor
 * @param color - Default color (1-4)
 */
// @ts-ignore: decorator
@external("env", "draw3d")
export declare function draw3d(
    modelPtr: usize,
    polygonCount: u32,
    colorPtr: usize,
    x: f32, y: f32, z: f32,
    angleX: u32, angleY: u32, angleZ: u32,
    scale: f32,
    color: u32
): void;

/**
 * Draw a 3D cube.
 * @param x, y, z - World position
 * @param angleX, angleY, angleZ - Rotation (0-255 = 0-360 degrees)
 * @param scale - Scale factor
 * @param color - Color (1-4)
 */
// @ts-ignore: decorator
@external("env", "draw3dCube")
export declare function draw3dCube(
    x: f32, y: f32, z: f32,
    angleX: u32, angleY: u32, angleZ: u32,
    scale: f32,
    color: u32
): void;

/**
 * Draw a 3D point (useful for stars, particles).
 * @param x, y, z - World position
 * @param color - Color (1-4)
 */
// @ts-ignore: decorator
@external("env", "draw3dPoint")
export declare function draw3dPoint(
    x: f32, y: f32, z: f32,
    color: u32
): void;

/**
 * Set 3D perspective projection.
 * @param fov - Field of view in degrees
 * @param nearPlane - Near clipping plane
 * @param farPlane - Far clipping plane
 */
// @ts-ignore: decorator
@external("env", "draw3dSetPerspective")
export declare function draw3dSetPerspective(
    fov: f32, nearPlane: f32, farPlane: f32
): void;

/**
 * Set 3D light direction.
 * @param x, y, z - Light direction vector
 */
// @ts-ignore: decorator
@external("env", "draw3dSetLight")
export declare function draw3dSetLight(
    x: f32, y: f32, z: f32
): void;

/**
 * Set 3D camera position and orientation.
 * @param eyeX, eyeY, eyeZ - Camera position
 * @param centerX, centerY, centerZ - Look-at target
 * @param upX, upY, upZ - Up vector
 */
// @ts-ignore: decorator
@external("env", "draw3dSetCamera")
export declare function draw3dSetCamera(
    eyeX: f32, eyeY: f32, eyeZ: f32,
    centerX: f32, centerY: f32, centerZ: f32,
    upX: f32, upY: f32, upZ: f32
): void;

/**
 * Flush 3D rendering to framebuffer.
 * Call this after 3D drawing to allow 2D drawing on top.
 */
// @ts-ignore: decorator
@external("env", "flush3d")
export declare function flush3d(): void;

/**
 * Convert game coordinates to 3D world coordinates.
 */
export function gameToWorld(gameX: i32, gameY: i32): StaticArray<f32> {
    const result = new StaticArray<f32>(2);
    result[0] = f32(0.08) * f32(128 - gameX);
    result[1] = f32(0.1) * f32(128 - gameY);
    return result;
}

/**
 * Draw a 16x16 sprite in 3D space.
 * The sprite is composed of 4 CHR tiles (2x2 grid):
 *   +-----+-----+
 *   | n   | n+1 |
 *   +-----+-----+
 *   |n+16 |n+17 |
 *   +-----+-----+
 * @param chrNo - CHR number for top-left tile
 * @param sprDataPtr - Pointer to CHR data (4096 bytes = 256 CHRs, 16 bytes each)
 * @param x, y, z - World position
 * @param color - Color (1-4)
 */
// @ts-ignore: decorator
@external("env", "draw3dSprite16")
export declare function draw3dSprite16(
    chrNo: u32,
    sprDataPtr: usize,
    x: f32, y: f32, z: f32,
    color: u32
): void;

/**
 * Draw an 8x8 sprite in 3D space.
 * @param chrNo - CHR number
 * @param sprDataPtr - Pointer to CHR data
 * @param x, y, z - World position
 * @param color - Color (1-4)
 */
// @ts-ignore: decorator
@external("env", "draw3dSprite8")
export declare function draw3dSprite8(
    chrNo: u32,
    sprDataPtr: usize,
    x: f32, y: f32, z: f32,
    color: u32
): void;

/**
 * Set dithering offset for 3D shading control.
 * Affects the brightness of subsequent 3D drawings.
 * @param ditherAdd - Offset value (-15 to +15, negative=brighter, positive=darker)
 */
// @ts-ignore: decorator
@external("env", "draw3dSetDither")
export declare function draw3dSetDither(ditherAdd: i32): void;

// ============================================================================
// NSF API (FC PICO Extension)
// ============================================================================

/** Load an NSF file from memory. Returns 1 on success, 0 on failure. */
// @ts-ignore: decorator
@external("env", "nsfLoad")
export declare function nsfLoad(data: usize, size: u32): u32;

/** Start playing a track (0-based index). */
// @ts-ignore: decorator
@external("env", "nsfPlay")
export declare function nsfPlay(track: u32): void;

/** Stop playback. */
// @ts-ignore: decorator
@external("env", "nsfStop")
export declare function nsfStop(): void;

/** Pause playback. */
// @ts-ignore: decorator
@external("env", "nsfPause")
export declare function nsfPause(): void;

/** Resume playback. */
// @ts-ignore: decorator
@external("env", "nsfResume")
export declare function nsfResume(): void;

/** Update NSF playback (call once per frame). */
// @ts-ignore: decorator
@external("env", "nsfUpdate")
export declare function nsfUpdate(): void;

/** Check if NSF is currently playing. Returns 1 if playing. */
// @ts-ignore: decorator
@external("env", "nsfIsPlaying")
export declare function nsfIsPlaying(): u32;

/** Get the number of tracks in the loaded NSF. */
// @ts-ignore: decorator
@external("env", "nsfTrackCount")
export declare function nsfTrackCount(): u32;

/** Get the current track number (0-based). */
// @ts-ignore: decorator
@external("env", "nsfCurrentTrack")
export declare function nsfCurrentTrack(): u32;

/**
 * Get APU register value (for visualizer).
 * reg: 0-23 corresponding to $4000-$4017
 *   0-3:   Pulse 1 (Volume/Duty, Sweep, Period Lo, Period Hi)
 *   4-7:   Pulse 2 (Volume/Duty, Sweep, Period Lo, Period Hi)
 *   8-11:  Triangle (Linear Counter, unused, Period Lo, Period Hi)
 *   12-15: Noise (Volume, unused, Mode/Period, Length)
 */
// @ts-ignore: decorator
@external("env", "nsfGetApuReg")
export declare function nsfGetApuReg(reg: u32): u32;
