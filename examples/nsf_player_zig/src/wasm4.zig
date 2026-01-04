// WASM-4 API bindings for Zig
// Standard WASM-4 + FC PICO NSF extensions

// ============================================================================
// Memory Layout
// ============================================================================

pub const PALETTE: *[4]u32 = @ptrFromInt(0x04);
pub const DRAW_COLORS: *u16 = @ptrFromInt(0x14);
pub const GAMEPAD1: *const u8 = @ptrFromInt(0x16);
pub const GAMEPAD2: *const u8 = @ptrFromInt(0x17);
pub const GAMEPAD3: *const u8 = @ptrFromInt(0x18);
pub const GAMEPAD4: *const u8 = @ptrFromInt(0x19);
pub const MOUSE_X: *const i16 = @ptrFromInt(0x1a);
pub const MOUSE_Y: *const i16 = @ptrFromInt(0x1c);
pub const MOUSE_BUTTONS: *const u8 = @ptrFromInt(0x1e);
pub const SYSTEM_FLAGS: *u8 = @ptrFromInt(0x1f);
pub const NETPLAY: *const u8 = @ptrFromInt(0x20);
pub const FRAMEBUFFER: *[6400]u8 = @ptrFromInt(0xA0);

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

// ============================================================================
// Drawing API
// ============================================================================

pub extern fn blit(sprite: [*]const u8, x: i32, y: i32, width: u32, height: u32, flags: u32) void;
pub extern fn blitSub(sprite: [*]const u8, x: i32, y: i32, width: u32, height: u32, srcX: u32, srcY: u32, stride: u32, flags: u32) void;
pub extern fn line(x1: i32, y1: i32, x2: i32, y2: i32) void;
pub extern fn hline(x: i32, y: i32, len: u32) void;
pub extern fn vline(x: i32, y: i32, len: u32) void;
pub extern fn oval(x: i32, y: i32, width: u32, height: u32) void;
pub extern fn rect(x: i32, y: i32, width: u32, height: u32) void;
pub extern fn text(str: [*]const u8, x: i32, y: i32) void;

// ============================================================================
// Sound API (Standard WASM-4)
// ============================================================================

pub extern fn tone(frequency: u32, duration: u32, volume: u32, flags: u32) void;

// ============================================================================
// Storage API
// ============================================================================

pub extern fn diskr(dest: [*]u8, size: u32) u32;
pub extern fn diskw(src: [*]const u8, size: u32) u32;

// ============================================================================
// Debug API
// ============================================================================

pub extern fn trace(str: [*]const u8) void;

// ============================================================================
// NSF API (FC PICO Extension)
// ============================================================================

/// Load an NSF file from memory
/// Returns 1 on success, 0 on failure
pub extern fn nsfLoad(data: [*]const u8, size: u32) u32;

/// Start playing a track (0-based index)
pub extern fn nsfPlay(track: u32) void;

/// Stop playback
pub extern fn nsfStop() void;

/// Pause playback
pub extern fn nsfPause() void;

/// Resume playback
pub extern fn nsfResume() void;

/// Update NSF playback (call once per frame from game loop)
pub extern fn nsfUpdate() void;

/// Check if NSF is currently playing
/// Returns 1 if playing, 0 if stopped/paused
pub extern fn nsfIsPlaying() u32;

/// Get the number of tracks in the loaded NSF
pub extern fn nsfTrackCount() u32;

/// Get the current track number (0-based)
pub extern fn nsfCurrentTrack() u32;

/// Get APU register value (for visualizer)
/// reg: 0-23 corresponding to $4000-$4017
///   0-3:   Pulse 1 (Volume/Duty, Sweep, Period Lo, Period Hi)
///   4-7:   Pulse 2 (Volume/Duty, Sweep, Period Lo, Period Hi)
///   8-11:  Triangle (Linear Counter, unused, Period Lo, Period Hi)
///   12-15: Noise (Volume, unused, Mode/Period, Length)
pub extern fn nsfGetApuReg(reg: u32) u32;

// ============================================================================
// Helper Functions
// ============================================================================

pub fn setDrawColor(idx: u16) void {
    DRAW_COLORS.* = idx;
}

pub fn setFillColor(idx: u8) void {
    DRAW_COLORS.* = idx;
}
