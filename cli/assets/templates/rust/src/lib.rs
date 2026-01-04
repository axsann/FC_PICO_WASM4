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
//   Use set_palette_fc() with FC_* constants for exact Famicom colors.
//   Available hues: GREY, AZURE, BLUE, VIOLET, MAGENTA, ROSE, RED,
//                   ORANGE, TAN, OLIVE, GREEN, TEAL, CYAN
//   Brightness levels: _DARK, _MEDIUM, _LIGHT, _PALE
//   Special: FC_BLACK, FC_WHITE, FC_WHITE_PALE
//
// ============================================================================

#![no_std]

mod wasm4;
use wasm4::*;

// ============================================================================
// Panic Handler (required for no_std)
// ============================================================================

#[panic_handler]
fn panic(_info: &core::panic::PanicInfo) -> ! {
    loop {}
}

// ============================================================================
// Game State
// ============================================================================

static mut PLAYER_X: i32 = 124;
static mut PLAYER_Y: i32 = 116;
static mut FRAME_COUNT: u32 = 0;
static mut PREV_GAMEPAD: u8 = 0;
static mut PLAYER_COLOR: u16 = 4; // Current sprite color (2-4, skip 1=background)

// Smiley face sprite (8x8, 1BPP)
const SMILEY: [u8; 8] = [
    0b11000011,
    0b10000001,
    0b00100100,
    0b00100100,
    0b00000000,
    0b00100100,
    0b10011001,
    0b11000011,
];

// ============================================================================
// FC PICO Mode Detection (required export)
// ============================================================================

#[no_mangle]
#[allow(non_snake_case)]
fn getFamicomMode() -> u32 {
    1 // This game uses Famicom mode (256x240)
}

// ============================================================================
// Game Entry Points
// ============================================================================

#[no_mangle]
fn start() {
    // Set FC palette directly (recommended for accurate colors on Famicom)
    // Uses FC palette indices instead of RGB conversion
    set_palette_fc(
        FC_AZURE_DARK,  // Background (dark blue)
        FC_GREEN_LIGHT, // Color 1 (bright green)
        FC_WHITE,       // Color 2 (white)
        FC_RED_LIGHT,   // Color 3 (bright red)
    );

    // Alternative: Use RGB palette (will be converted to nearest FC colors)
    // set_palette([
    //     0x1a1a2e, // Background
    //     0x86c06c, // Color 1
    //     0xe0f8cf, // Color 2
    //     0xf8746d, // Color 3
    // ]);
}

#[no_mangle]
fn update() {
    unsafe {
        FRAME_COUNT += 1;

        // --- INPUT ---
        let gamepad = *GAMEPAD1;
        let just_pressed = gamepad & !PREV_GAMEPAD;

        if gamepad & BUTTON_LEFT != 0 {
            PLAYER_X -= 2;
        }
        if gamepad & BUTTON_RIGHT != 0 {
            PLAYER_X += 2;
        }
        if gamepad & BUTTON_UP != 0 {
            PLAYER_Y -= 2;
        }
        if gamepad & BUTTON_DOWN != 0 {
            PLAYER_Y += 2;
        }

        // Button 1 (A): Change color with sound
        if just_pressed & BUTTON_1 != 0 {
            PLAYER_COLOR = (PLAYER_COLOR % 3) + 2; // Cycle 2-4 (skip background)
            // Play a happy ascending tone
            tone(
                440 | (880 << 16),   // freq1=440Hz -> freq2=880Hz
                5 | (10 << 8),       // sustain=5, release=10 frames
                80,                  // volume
                TONE_PULSE1,         // channel 0 (pulse)
            );
        }

        // Button 2 (B): Play a different sound
        if just_pressed & BUTTON_2 != 0 {
            // Play a lower descending tone
            tone(
                330 | (220 << 16),   // freq1=330Hz -> freq2=220Hz
                8 | (8 << 8),        // sustain=8, release=8 frames
                70,                  // volume
                TONE_TRIANGLE,       // channel 2 (triangle)
            );
        }

        PREV_GAMEPAD = gamepad;

        // Keep player in bounds (256x240)
        if PLAYER_X < 0 {
            PLAYER_X = 0;
        }
        if PLAYER_X > 248 {
            PLAYER_X = 248;
        }
        if PLAYER_Y < 0 {
            PLAYER_Y = 0;
        }
        if PLAYER_Y > 232 {
            PLAYER_Y = 232;
        }

        // --- DRAW ---

        // Clear background
        set_draw_color(1);
        rect(0, 0, 256, 240);

        // Draw title
        set_draw_color(4);
        text("FC PICO WASM-4", 64, 8);

        // Draw player sprite with current color
        set_draw_color(PLAYER_COLOR);
        blit(&SMILEY, PLAYER_X, PLAYER_Y, 8, 8, BLIT_1BPP);

        // Draw instructions
        set_draw_color(3);
        text("Arrow keys: Move", 72, 200);
        text("A: Color  B: Sound", 64, 216);

        // --- 3D EXAMPLE (uncomment to enable) ---
        // draw3d_set_perspective(30.0, 0.1, 200.0);
        // draw3d_set_camera(0.0, 10.0, -15.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0);
        // draw3d_cube(0.0, 0.0, 0.0, 0, FRAME_COUNT, 0, 1.0, 3);
        // flush3d();
    }
}
