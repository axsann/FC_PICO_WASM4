// ============================================================================
// FC PICO WASM-4 Template (256x240)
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

import * as w4 from "./wasm4";

// Re-export for FC PICO mode detection (required)
export { getFamicomMode } from "./wasm4";

// ============================================================================
// Sprites
// ============================================================================

// Smiley face sprite (8x8, 1BPP)
const smiley = memory.data<u8>([
    0b11000011,
    0b10000001,
    0b00100100,
    0b00100100,
    0b00000000,
    0b00100100,
    0b10011001,
    0b11000011,
]);

// ============================================================================
// Game State
// ============================================================================

let playerX: i32 = 124;
let playerY: i32 = 116;
let frameCount: u32 = 0;
let prevGamepad: u8 = 0;
let playerColor: u8 = 4;  // Current sprite color (2-4, skip 1=background)

// ============================================================================
// WASM-4 Entry Points
// ============================================================================

// Called once at game start
export function start(): void {
    // Set FC palette directly (recommended for accurate colors on Famicom)
    // Uses FC palette indices instead of RGB conversion
    w4.setPaletteFC(
        w4.FC_AZURE_DARK,    // Background (dark blue)
        w4.FC_GREEN_LIGHT,   // Color 1 (bright green)
        w4.FC_WHITE,         // Color 2 (white)
        w4.FC_RED_LIGHT      // Color 3 (bright red)
    );

    // Alternative: Use RGB palette (will be converted to nearest FC colors)
    // store<u32>(w4.PALETTE, 0x1a1a2e, 0 * sizeof<u32>());  // Background
    // store<u32>(w4.PALETTE, 0x86c06c, 1 * sizeof<u32>());  // Color 1
    // store<u32>(w4.PALETTE, 0xe0f8cf, 2 * sizeof<u32>());  // Color 2
    // store<u32>(w4.PALETTE, 0xf8746d, 3 * sizeof<u32>());  // Color 3
}

// Called every frame (60 times per second)
export function update(): void {
    frameCount++;

    // --- INPUT ---
    const gamepad = load<u8>(w4.GAMEPAD1);
    const justPressed = gamepad & ~prevGamepad;

    if (gamepad & w4.BUTTON_LEFT)  playerX -= 2;
    if (gamepad & w4.BUTTON_RIGHT) playerX += 2;
    if (gamepad & w4.BUTTON_UP)    playerY -= 2;
    if (gamepad & w4.BUTTON_DOWN)  playerY += 2;

    // Button 1 (A): Change color with sound
    if (justPressed & w4.BUTTON_1) {
        playerColor = <u8>((playerColor % 3) + 2);  // Cycle 2-4 (skip background)
        // Play a happy ascending tone
        w4.tone(
            440 | (880 << 16),  // freq1=440Hz -> freq2=880Hz
            5 | (10 << 8),     // sustain=5, release=10 frames
            80,                 // volume
            0                   // channel 0 (pulse)
        );
    }

    // Button 2 (B): Play a different sound
    if (justPressed & w4.BUTTON_2) {
        // Play a lower descending tone
        w4.tone(
            330 | (220 << 16),  // freq1=330Hz -> freq2=220Hz
            8 | (8 << 8),      // sustain=8, release=8 frames
            70,                 // volume
            2                   // channel 2 (triangle)
        );
    }

    prevGamepad = gamepad;

    // Keep player in bounds
    if (playerX < 0) playerX = 0;
    if (playerX > 248) playerX = 248;
    if (playerY < 0) playerY = 0;
    if (playerY > 232) playerY = 232;

    // --- DRAW ---

    // Clear background
    w4.setFillColor(1);
    w4.rect(0, 0, 256, 240);

    // Draw title
    w4.setFillColor(4);
    w4.text("FC PICO WASM-4", 64, 8);

    // Draw player sprite with current color
    w4.setColors(playerColor, 0, 0, 0);
    w4.blit(smiley, playerX, playerY, 8, 8, w4.BLIT_1BPP);

    // Draw instructions
    w4.setFillColor(3);
    w4.text("Arrow keys: Move", 72, 200);
    w4.text("A: Color  B: Sound", 64, 216);

    // --- 3D EXAMPLE (uncomment to enable) ---
    // w4.draw3dSetPerspective(30.0, 0.1, 200.0);
    // w4.draw3dSetCamera(0, 10, -15, 0, 0, 0, 0, 1, 0);
    // w4.draw3dCube(0, 0, 0, 0, frameCount, 0, 1.0, 3);
    // w4.flush3d();
}
