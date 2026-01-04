// ============================================================================
// FC PICO WASM-4 Template (256x240) - C++ version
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

#include "wasm4.hpp"

// Required: Export getFamicomMode for FC PICO mode detection
extern "C" uint32_t getFamicomMode()
{
    return 1; // This game uses Famicom mode (256x240)
}

// Smiley face sprite (8x8, 1BPP)
static const uint8_t smiley[] = {
    0b11000011,
    0b10000001,
    0b00100100,
    0b00100100,
    0b00000000,
    0b00100100,
    0b10011001,
    0b11000011,
};

// Game state
static int32_t playerX = 124;
static int32_t playerY = 116;
static uint32_t frameCount = 0;
static uint8_t prevGamepad = 0;
static uint32_t playerColor = 4; // Current sprite color (2-4, skip 1=background)

extern "C" void start()
{
    // Set FC palette directly (recommended for accurate colors on Famicom)
    // Uses FC palette indices instead of RGB conversion
    setPaletteFC(
        FC_AZURE_DARK,  // Background (dark blue)
        FC_GREEN_LIGHT, // Color 1 (bright green)
        FC_WHITE,       // Color 2 (white)
        FC_RED_LIGHT    // Color 3 (bright red)
    );

    // Alternative: Use RGB palette (will be converted to nearest FC colors)
    // PALETTE[0] = 0x1a1a2e;  // Background
    // PALETTE[1] = 0x86c06c;  // Color 1
    // PALETTE[2] = 0xe0f8cf;  // Color 2
    // PALETTE[3] = 0xf8746d;  // Color 3
}

extern "C" void update()
{
    frameCount++;

    // --- INPUT ---
    uint8_t gamepad = *GAMEPAD1;
    uint8_t justPressed = gamepad & ~prevGamepad;

    if (gamepad & BUTTON_LEFT)
        playerX -= 2;
    if (gamepad & BUTTON_RIGHT)
        playerX += 2;
    if (gamepad & BUTTON_UP)
        playerY -= 2;
    if (gamepad & BUTTON_DOWN)
        playerY += 2;

    // Button 1 (A): Change color with sound
    if (justPressed & BUTTON_1)
    {
        playerColor = (playerColor % 3) + 2; // Cycle 2-4 (skip background)
        // Play a happy ascending tone
        tone(
            440 | (880 << 16), // freq1=440Hz -> freq2=880Hz
            5 | (10 << 8),     // sustain=5, release=10 frames
            80,                // volume
            TONE_PULSE1        // channel 0 (pulse)
        );
    }

    // Button 2 (B): Play a different sound
    if (justPressed & BUTTON_2)
    {
        // Play a lower descending tone
        tone(
            330 | (220 << 16), // freq1=330Hz -> freq2=220Hz
            8 | (8 << 8),      // sustain=8, release=8 frames
            70,                // volume
            TONE_TRIANGLE      // channel 2 (triangle)
        );
    }

    prevGamepad = gamepad;

    // Keep player in bounds (256x240)
    if (playerX < 0)
        playerX = 0;
    if (playerX > 248)
        playerX = 248;
    if (playerY < 0)
        playerY = 0;
    if (playerY > 232)
        playerY = 232;

    // --- DRAW ---

    // Clear background
    *DRAW_COLORS = 1;
    rect(0, 0, 256, 240);

    // Draw title
    *DRAW_COLORS = 4;
    text("FC PICO WASM-4", 64, 8);

    // Draw player sprite with current color
    *DRAW_COLORS = playerColor;
    blit(smiley, playerX, playerY, 8, 8, BLIT_1BPP);

    // Draw instructions
    *DRAW_COLORS = 3;
    text("Arrow keys: Move", 72, 200);
    text("A: Color  B: Sound", 64, 216);

    // --- 3D EXAMPLE (uncomment to enable) ---
    // draw3dSetPerspective(30.0f, 0.1f, 200.0f);
    // draw3dSetCamera(0, 10, -15, 0, 0, 0, 0, 1, 0);
    // draw3dCube(0, 0, 0, 0, frameCount, 0, 1.0f, 3);
    // flush3d();
}
