//
// WASM-4: https://wasm4.org/docs
// Extended for FC PICO (256x240 Famicom mode)
// Version: v2026.01.10
//

// ============================================================================
// Platform Constants (FC PICO mode)
// ============================================================================

pub const SCREEN_WIDTH: u32 = 256;
pub const SCREEN_HEIGHT: u32 = 240;
pub const CANVAS_SIZE: u32 = 160; // Keep for WASM-4 compatibility

// ============================================================================
// Memory Addresses
// ============================================================================

pub const PALETTE: *volatile [4]u32 = @ptrFromInt(0x04);
pub const DRAW_COLORS: *volatile u16 = @ptrFromInt(0x14);
pub const GAMEPAD1: *const volatile u8 = @ptrFromInt(0x16);
pub const GAMEPAD2: *const volatile u8 = @ptrFromInt(0x17);
pub const GAMEPAD3: *const volatile u8 = @ptrFromInt(0x18);
pub const GAMEPAD4: *const volatile u8 = @ptrFromInt(0x19);
pub const MOUSE_X: *const volatile i16 = @ptrFromInt(0x1a);
pub const MOUSE_Y: *const volatile i16 = @ptrFromInt(0x1c);
pub const MOUSE_BUTTONS: *const volatile u8 = @ptrFromInt(0x1e);
pub const SYSTEM_FLAGS: *volatile u8 = @ptrFromInt(0x1f);
pub const FRAMEBUFFER: *volatile [6400]u8 = @ptrFromInt(0xA0);

// ============================================================================
// Button Constants
// ============================================================================

pub const BUTTON_1: u8 = 1;
pub const BUTTON_2: u8 = 2;
pub const BUTTON_LEFT: u8 = 16;
pub const BUTTON_RIGHT: u8 = 32;
pub const BUTTON_UP: u8 = 64;
pub const BUTTON_DOWN: u8 = 128;

pub const MOUSE_LEFT: u8 = 1;
pub const MOUSE_RIGHT: u8 = 2;
pub const MOUSE_MIDDLE: u8 = 4;

pub const SYSTEM_PRESERVE_FRAMEBUFFER: u8 = 1;
pub const SYSTEM_HIDE_GAMEPAD_OVERLAY: u8 = 2;

// ============================================================================
// FC (Famicom/NES) Palette Constants
// ============================================================================
// Naming format: FC_[HUE]_[BRIGHTNESS]
// Brightness levels: DARK ($0x), MEDIUM ($1x), LIGHT ($2x), PALE ($3x)

// Black and White
pub const FC_BLACK: u8 = 0x0F;
pub const FC_WHITE: u8 = 0x20;
pub const FC_WHITE_PALE: u8 = 0x30;

// Grey
pub const FC_GREY_DARK: u8 = 0x00;
pub const FC_GREY_MEDIUM: u8 = 0x10;
pub const FC_GREY_LIGHT: u8 = 0x2D;
pub const FC_GREY_PALE: u8 = 0x3D;

// Azure (Dark Blue-Violet)
pub const FC_AZURE_DARK: u8 = 0x01;
pub const FC_AZURE_MEDIUM: u8 = 0x11;
pub const FC_AZURE_LIGHT: u8 = 0x21;
pub const FC_AZURE_PALE: u8 = 0x31;

// Blue
pub const FC_BLUE_DARK: u8 = 0x02;
pub const FC_BLUE_MEDIUM: u8 = 0x12;
pub const FC_BLUE_LIGHT: u8 = 0x22;
pub const FC_BLUE_PALE: u8 = 0x32;

// Violet
pub const FC_VIOLET_DARK: u8 = 0x03;
pub const FC_VIOLET_MEDIUM: u8 = 0x13;
pub const FC_VIOLET_LIGHT: u8 = 0x23;
pub const FC_VIOLET_PALE: u8 = 0x33;

// Magenta
pub const FC_MAGENTA_DARK: u8 = 0x04;
pub const FC_MAGENTA_MEDIUM: u8 = 0x14;
pub const FC_MAGENTA_LIGHT: u8 = 0x24;
pub const FC_MAGENTA_PALE: u8 = 0x34;

// Rose (Pink-Red)
pub const FC_ROSE_DARK: u8 = 0x05;
pub const FC_ROSE_MEDIUM: u8 = 0x15;
pub const FC_ROSE_LIGHT: u8 = 0x25;
pub const FC_ROSE_PALE: u8 = 0x35;

// Red
pub const FC_RED_DARK: u8 = 0x06;
pub const FC_RED_MEDIUM: u8 = 0x16;
pub const FC_RED_LIGHT: u8 = 0x26;
pub const FC_RED_PALE: u8 = 0x36;

// Orange
pub const FC_ORANGE_DARK: u8 = 0x07;
pub const FC_ORANGE_MEDIUM: u8 = 0x17;
pub const FC_ORANGE_LIGHT: u8 = 0x27;
pub const FC_ORANGE_PALE: u8 = 0x37;

// Tan (Yellow-Orange / Brown)
pub const FC_TAN_DARK: u8 = 0x08;
pub const FC_TAN_MEDIUM: u8 = 0x18;
pub const FC_TAN_LIGHT: u8 = 0x28;
pub const FC_TAN_PALE: u8 = 0x38;

// Olive (Yellow-Green)
pub const FC_OLIVE_DARK: u8 = 0x09;
pub const FC_OLIVE_MEDIUM: u8 = 0x19;
pub const FC_OLIVE_LIGHT: u8 = 0x29;
pub const FC_OLIVE_PALE: u8 = 0x39;

// Green
pub const FC_GREEN_DARK: u8 = 0x0A;
pub const FC_GREEN_MEDIUM: u8 = 0x1A;
pub const FC_GREEN_LIGHT: u8 = 0x2A;
pub const FC_GREEN_PALE: u8 = 0x3A;

// Teal (Cyan-Green)
pub const FC_TEAL_DARK: u8 = 0x0B;
pub const FC_TEAL_MEDIUM: u8 = 0x1B;
pub const FC_TEAL_LIGHT: u8 = 0x2B;
pub const FC_TEAL_PALE: u8 = 0x3B;

// Cyan
pub const FC_CYAN_DARK: u8 = 0x0C;
pub const FC_CYAN_MEDIUM: u8 = 0x1C;
pub const FC_CYAN_LIGHT: u8 = 0x2C;
pub const FC_CYAN_PALE: u8 = 0x3C;

// ============================================================================
// Drawing Functions
// ============================================================================

/// Copies pixels to the framebuffer.
pub extern fn blit(sprite: [*]const u8, x: i32, y: i32, width: i32, height: i32, flags: u32) void;

/// Copies a subregion within a larger sprite atlas to the framebuffer.
pub extern fn blitSub(sprite: [*]const u8, x: i32, y: i32, width: i32, height: i32, src_x: u32, src_y: u32, stride: i32, flags: u32) void;

pub const BLIT_1BPP: u32 = 0;
pub const BLIT_2BPP: u32 = 1;
pub const BLIT_FLIP_X: u32 = 2;
pub const BLIT_FLIP_Y: u32 = 4;
pub const BLIT_ROTATE: u32 = 8;

/// Draws a line between two points.
pub extern fn line(x1: i32, y1: i32, x2: i32, y2: i32) void;

/// Draws a horizontal line.
pub extern fn hline(x: i32, y: i32, len: u32) void;

/// Draws a vertical line.
pub extern fn vline(x: i32, y: i32, len: u32) void;

/// Draws an oval (or circle).
pub extern fn oval(x: i32, y: i32, width: i32, height: i32) void;

/// Draws a rectangle.
pub extern fn rect(x: i32, y: i32, width: u32, height: u32) void;

/// Draws text using the built-in system font.
pub extern fn text(str: [*]const u8, x: i32, y: i32) void;

// ============================================================================
// Sound Functions
// ============================================================================

/// Plays a sound tone.
pub extern fn tone(frequency: u32, duration: u32, volume: u32, flags: u32) void;

pub const TONE_PULSE1: u32 = 0;
pub const TONE_PULSE2: u32 = 1;
pub const TONE_TRIANGLE: u32 = 2;
pub const TONE_NOISE: u32 = 3;

pub const TONE_MODE1: u32 = 0; // 12.5%
pub const TONE_MODE2: u32 = 4; // 25%
pub const TONE_MODE3: u32 = 8; // 50%
pub const TONE_MODE4: u32 = 12; // 75%

pub const TONE_PAN_LEFT: u32 = 16;
pub const TONE_PAN_RIGHT: u32 = 32;

// ============================================================================
// Tone Helper Functions
// ============================================================================

/// Build frequency parameter for tone().
/// freq1: Start frequency in Hz
/// freq2: End frequency in Hz (0 = no sweep)
pub fn toneFrequency(freq1: u32, freq2: u32) u32 {
    return freq1 | (freq2 << 16);
}

/// Build duration parameter for tone() using ADSR envelope.
/// All values are in frames (60 frames = 1 second).
pub fn toneDuration(attack: u32, decay: u32, sustain: u32, release: u32) u32 {
    return (attack << 24) | (decay << 16) | sustain | (release << 8);
}

/// Build volume parameter for tone().
/// volume: Sustain volume (0-100)
/// peak: Peak volume for attack (0-100, 0 = same as volume)
pub fn toneVolume(volume: u32, peak: u32) u32 {
    return volume | (peak << 8);
}

/// Build flags parameter for tone().
pub fn toneFlags(channel: u32, mode: u32, pan: u32) u32 {
    return channel | mode | pan;
}

// ============================================================================
// Storage Functions
// ============================================================================

/// Reads up to `size` bytes from persistent storage into the pointer `dest`.
pub extern fn diskr(dest: [*]u8, size: u32) u32;

/// Writes up to `size` bytes from the pointer `src` into persistent storage.
pub extern fn diskw(src: [*]const u8, size: u32) u32;

// ============================================================================
// Debug Functions
// ============================================================================

/// Prints a message to the debug console.
pub extern fn trace(str: [*]const u8) void;

// ============================================================================
// FC Palette Functions
// ============================================================================

/// Set palette using FC palette indices directly.
/// Bypasses RGB->FC conversion for exact color matching.
pub extern fn setPaletteFC(fc0: u8, fc1: u8, fc2: u8, fc3: u8) void;

/// Reset to standard RGB palette mode.
/// After calling this, use PALETTE memory to set colors.
pub extern fn setPaletteRGB() void;

// ============================================================================
// DRAW_COLORS Helper Functions
// ============================================================================

/// Set all 4 draw colors at once.
/// For rect/oval/line: c1 = fill, c2 = stroke
/// For blit (2BPP): maps sprite colors 0-3 to palette colors
pub fn setColors(c1: u8, c2: u8, c3: u8, c4: u8) void {
    DRAW_COLORS.* = @as(u16, c1) | (@as(u16, c2) << 4) | (@as(u16, c3) << 8) | (@as(u16, c4) << 12);
}

/// Set fill color only (no stroke).
pub fn setFillColor(fill: u8) void {
    DRAW_COLORS.* = @as(u16, fill);
}

/// Set fill and stroke colors.
pub fn setFillStroke(fill: u8, stroke: u8) void {
    DRAW_COLORS.* = @as(u16, fill) | (@as(u16, stroke) << 4);
}

// ============================================================================
// 3D Drawing Functions (FC PICO Extended - ArduinoGL)
// ============================================================================

/// Initialize 3D rendering for this frame.
pub extern fn draw3dBegin() void;

/// Draw a 3D model.
/// modelPtr: Pointer to float array (9 floats per triangle)
/// polygonCount: Number of triangles
/// colorPtr: Pointer to color data (1 byte per triangle), or null for default
/// x, y, z: World position
/// angleX, angleY, angleZ: Rotation (0-255 = 0-360 degrees)
/// scale: Scale factor
/// color: Default color (1-4)
pub extern fn draw3d(
    modelPtr: [*]const f32,
    polygonCount: u32,
    colorPtr: ?[*]const u8,
    x: f32,
    y: f32,
    z: f32,
    angleX: u32,
    angleY: u32,
    angleZ: u32,
    scale: f32,
    color: u32,
) void;

/// Draw a 3D cube.
/// x, y, z: World position
/// angleX, angleY, angleZ: Rotation (0-255 = 0-360 degrees)
/// scale: Scale factor
/// color: Color (1-4)
pub extern fn draw3dCube(
    x: f32,
    y: f32,
    z: f32,
    angleX: u32,
    angleY: u32,
    angleZ: u32,
    scale: f32,
    color: u32,
) void;

/// Draw a 3D point (useful for stars, particles).
/// x, y, z: World position
/// color: Color (1-4)
pub extern fn draw3dPoint(x: f32, y: f32, z: f32, color: u32) void;

/// Set 3D perspective projection.
/// fov: Field of view in degrees
/// nearPlane: Near clipping plane
/// farPlane: Far clipping plane
pub extern fn draw3dSetPerspective(fov: f32, nearPlane: f32, farPlane: f32) void;

/// Set 3D light direction.
/// x, y, z: Light direction vector
pub extern fn draw3dSetLight(x: f32, y: f32, z: f32) void;

/// Set 3D camera position and orientation.
/// eyeX, eyeY, eyeZ: Camera position
/// centerX, centerY, centerZ: Look-at target
/// upX, upY, upZ: Up vector
pub extern fn draw3dSetCamera(
    eyeX: f32,
    eyeY: f32,
    eyeZ: f32,
    centerX: f32,
    centerY: f32,
    centerZ: f32,
    upX: f32,
    upY: f32,
    upZ: f32,
) void;

/// Flush 3D rendering to framebuffer.
/// Call this after 3D drawing to allow 2D drawing on top.
pub extern fn flush3d() void;

/// Convert game coordinates to 3D world coordinates.
pub fn gameToWorld(gameX: i32, gameY: i32) struct { x: f32, z: f32 } {
    return .{
        .x = 0.08 * @as(f32, @floatFromInt(128 - gameX)),
        .z = 0.1 * @as(f32, @floatFromInt(128 - gameY)),
    };
}

/// Draw a 16x16 sprite in 3D space.
/// The sprite is composed of 4 CHR tiles (2x2 grid).
/// chrNo: CHR number for top-left tile
/// sprDataPtr: Pointer to CHR data (4096 bytes = 256 CHRs, 16 bytes each)
/// x, y, z: World position
/// color: Color (1-4)
pub extern fn draw3dSprite16(
    chrNo: u32,
    sprDataPtr: [*]const u8,
    x: f32,
    y: f32,
    z: f32,
    color: u32,
) void;

/// Draw an 8x8 sprite in 3D space.
/// chrNo: CHR number
/// sprDataPtr: Pointer to CHR data
/// x, y, z: World position
/// color: Color (1-4)
pub extern fn draw3dSprite8(
    chrNo: u32,
    sprDataPtr: [*]const u8,
    x: f32,
    y: f32,
    z: f32,
    color: u32,
) void;

/// Set dithering offset for 3D shading control.
/// Affects the brightness of subsequent 3D drawings.
/// ditherAdd: Offset value (-15 to +15, negative=brighter, positive=darker)
pub extern fn draw3dSetDither(ditherAdd: i32) void;

// ============================================================================
// NSF API (FC PICO Extension)
// ============================================================================

/// Load an NSF file from memory.
/// Returns 1 on success, 0 on failure.
pub extern fn nsfLoad(data: [*]const u8, size: u32) u32;

/// Start playing a track (0-based index).
pub extern fn nsfPlay(track: u32) void;

/// Stop playback.
pub extern fn nsfStop() void;

/// Pause playback.
pub extern fn nsfPause() void;

/// Resume playback.
pub extern fn nsfResume() void;

/// Update NSF playback (call once per frame from game loop).
pub extern fn nsfUpdate() void;

/// Check if NSF is currently playing.
/// Returns 1 if playing, 0 if stopped/paused.
pub extern fn nsfIsPlaying() u32;

/// Get the number of tracks in the loaded NSF.
pub extern fn nsfTrackCount() u32;

/// Get the current track number (0-based).
pub extern fn nsfCurrentTrack() u32;

/// Get APU register value (for visualizer)
/// reg: 0-23 corresponding to $4000-$4017
///   0-3:   Pulse 1 (Volume/Duty, Sweep, Period Lo, Period Hi)
///   4-7:   Pulse 2 (Volume/Duty, Sweep, Period Lo, Period Hi)
///   8-11:  Triangle (Linear Counter, unused, Period Lo, Period Hi)
///   12-15: Noise (Volume, unused, Mode/Period, Length)
pub extern fn nsfGetApuReg(reg: u32) u32;
