// ============================================================================
// FC PICO WASM-4 Template (256x240) - Zig version
// ============================================================================
//
// Controls:
//   - Arrow keys: Move
//   - A key: Button 1 (FC A button)
//   - B key: Button 2 (FC B button)
//
// FC Palette:
//   Use setPaletteFC() with FC_* constants for exact Famicom colors.
//   Available hues: GREY, AZURE, BLUE, VIOLET, MAGENTA, ROSE, RED,
//                   ORANGE, TAN, OLIVE, GREEN, TEAL, CYAN
//   Brightness levels: _DARK, _MEDIUM, _LIGHT, _PALE
//   Special: FC_BLACK, FC_WHITE, FC_WHITE_PALE
//
// ============================================================================

const w4 = @import("wasm4.zig");

// ============================================================================
// FC PICO Mode Detection (required export)
// ============================================================================

export fn getFamicomMode() u32 {
    return 1; // This game uses Famicom mode (256x240)
}

// ============================================================================
// Sprites
// ============================================================================

// Smiley face sprite (8x8, 1BPP)
const smiley = [8]u8{
    0b11000011,
    0b10000001,
    0b00100100,
    0b00100100,
    0b00000000,
    0b00100100,
    0b10011001,
    0b11000011,
};

// ============================================================================
// Game State
// ============================================================================

var player_x: i32 = 124;
var player_y: i32 = 116;
var frame_count: u32 = 0;
var prev_gamepad: u8 = 0;
var player_color: u8 = 4; // Current sprite color (2-4, skip 1=background)

// ============================================================================
// WASM-4 Entry Points
// ============================================================================

// Called once at game start
export fn start() void {
    // Set FC palette directly (recommended for accurate colors on Famicom)
    // Uses FC palette indices instead of RGB conversion
    w4.setPaletteFC(
        w4.FC_AZURE_DARK, // Background (dark blue)
        w4.FC_GREEN_LIGHT, // Color 1 (bright green)
        w4.FC_WHITE, // Color 2 (white)
        w4.FC_RED_LIGHT, // Color 3 (bright red)
    );

    // Alternative: Use RGB palette (will be converted to nearest FC colors)
    // w4.PALETTE.* = .{
    //     0x1a1a2e, // Background
    //     0x86c06c, // Color 1
    //     0xe0f8cf, // Color 2
    //     0xf8746d, // Color 3
    // };
}

// Called every frame (60 times per second)
export fn update() void {
    frame_count += 1;

    // --- INPUT ---
    const gamepad = w4.GAMEPAD1.*;
    const just_pressed: u8 = gamepad & (gamepad ^ prev_gamepad);

    if (gamepad & w4.BUTTON_LEFT != 0) player_x -= 2;
    if (gamepad & w4.BUTTON_RIGHT != 0) player_x += 2;
    if (gamepad & w4.BUTTON_UP != 0) player_y -= 2;
    if (gamepad & w4.BUTTON_DOWN != 0) player_y += 2;

    // Button 1 (A): Change color with sound
    if (just_pressed & w4.BUTTON_1 != 0) {
        player_color = @as(u8, (player_color % 3) + 2); // Cycle 2-4 (skip background)
        // Play a happy ascending tone
        w4.tone(
            w4.toneFrequency(440, 880), // freq1=440Hz -> freq2=880Hz
            w4.toneDuration(0, 0, 5, 10), // sustain=5, release=10 frames
            w4.toneVolume(80, 0), // volume
            w4.toneFlags(w4.TONE_PULSE1, 0, 0), // channel
        );
    }

    // Button 2 (B): Play a different sound
    if (just_pressed & w4.BUTTON_2 != 0) {
        // Play a lower descending tone
        w4.tone(
            w4.toneFrequency(330, 220), // freq1=330Hz -> freq2=220Hz
            w4.toneDuration(0, 0, 8, 8), // sustain=8, release=8 frames
            w4.toneVolume(70, 0), // volume
            w4.toneFlags(w4.TONE_TRIANGLE, 0, 0), // channel
        );
    }

    prev_gamepad = gamepad;

    // Keep player in bounds
    if (player_x < 0) player_x = 0;
    if (player_x > 248) player_x = 248;
    if (player_y < 0) player_y = 0;
    if (player_y > 232) player_y = 232;

    // --- DRAW ---

    // Clear background
    w4.setFillColor(1);
    w4.rect(0, 0, 256, 240);

    // Draw title
    w4.setFillColor(4);
    w4.text("FC PICO WASM-4", 64, 8);

    // Draw player sprite with current color
    w4.setColors(player_color, 0, 0, 0);
    w4.blit(&smiley, player_x, player_y, 8, 8, w4.BLIT_1BPP);

    // Draw instructions
    w4.setFillColor(3);
    w4.text("Arrow keys: Move", 72, 200);
    w4.text("A: Color  B: Sound", 64, 216);

    // --- 3D EXAMPLE (uncomment to enable) ---
    // w4.draw3dSetPerspective(30.0, 0.1, 200.0);
    // w4.draw3dSetCamera(0, 10, -15, 0, 0, 0, 0, 1, 0);
    // w4.draw3dCube(0, 0, 0, 0, frame_count, 0, 1.0, 3);
    // w4.flush3d();
}
