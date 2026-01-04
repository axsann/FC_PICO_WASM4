// ============================================================================
// Cube Collect - FC PICO WASM-4 3D Tutorial Game (Rust version)
// ============================================================================
//
// A simple 3D game tutorial for FC PICO.
// Collect the orange cubes with your green player cube!
//
// Controls:
//   - Arrow keys: Move the player
//   - The player automatically rotates
//
// 3D Coordinate System:
//   - X axis: Left (-) / Right (+)
//   - Y axis: Down (-) / Up (+)
//   - Z axis: Toward camera (-) / Away from camera (+)
//
// The camera is positioned above and behind the play area,
// looking down at the origin (0, 0, 0).
//
// ============================================================================

#![no_std]

mod wasm4;
use wasm4::*;

use libm::sinf;

// ============================================================================
// FC PICO Mode Detection (required export)
// ============================================================================

#[no_mangle]
pub extern "C" fn getFamicomMode() -> u32 {
    1 // This game uses Famicom mode (256x240)
}

// ============================================================================
// Game Settings - Adjust these to change game behavior!
// ============================================================================

const PLAYER_SPEED: f32 = 0.15;     // How fast the player moves
const WORLD_SIZE: f32 = 7.0;        // Play area boundary (-7 to +7)
const NUM_ITEMS: usize = 5;         // Number of collectible cubes
const COLLECT_DISTANCE: f32 = 1.44; // How close to collect an item (squared)

// ============================================================================
// Color Palette (4 colors: index 0-3)
// ============================================================================

const COLOR_BACKGROUND: u32 = 0x1904AC; // Deep purple-blue - index 0
const COLOR_GRID: u32 = 0x57A5FF;       // Bright blue - index 1
const COLOR_PLAYER: u32 = 0x56D522;     // Bright green - index 2
const COLOR_ITEM: u32 = 0xDE9020;       // Orange - index 3

// ============================================================================
// Game State Variables
// ============================================================================

static mut PLAYER_X: f32 = 0.0;
static mut PLAYER_Z: f32 = 0.0;
static mut PLAYER_ANGLE: u32 = 0;

static mut ITEM_X: [f32; NUM_ITEMS] = [0.0; NUM_ITEMS];
static mut ITEM_Z: [f32; NUM_ITEMS] = [0.0; NUM_ITEMS];
static mut ITEM_ACTIVE: [bool; NUM_ITEMS] = [false; NUM_ITEMS];
static mut ITEM_ANGLE: u32 = 0;

static mut SCORE: i32 = 0;
static mut FRAME_COUNT: u32 = 0;

// Simple random number generator (LCG)
static mut RAND_STATE: u32 = 12345;

// ============================================================================
// Utility Functions
// ============================================================================

fn random_next() -> u32 {
    unsafe {
        RAND_STATE = RAND_STATE.wrapping_mul(1103515245).wrapping_add(12345);
        (RAND_STATE >> 16) & 0x7FFF
    }
}

fn random_float() -> f32 {
    (random_next() as f32) / 32767.0
}

// ============================================================================
// Initialization Functions
// ============================================================================

fn respawn_item(index: usize) {
    unsafe {
        ITEM_X[index] = random_float() * 12.0 - 6.0;
        ITEM_Z[index] = random_float() * 12.0 - 6.0;
        ITEM_ACTIVE[index] = true;
    }
}

fn init_items() {
    for i in 0..NUM_ITEMS {
        respawn_item(i);
    }
}

// ============================================================================
// Update Functions (called every frame)
// ============================================================================

fn update_player() {
    unsafe {
        let gamepad = *GAMEPAD1;

        // Move left/right (camera looks from behind, so X is flipped)
        if gamepad & BUTTON_LEFT != 0 {
            PLAYER_X += PLAYER_SPEED;
        }
        if gamepad & BUTTON_RIGHT != 0 {
            PLAYER_X -= PLAYER_SPEED;
        }

        // Move forward/back (up key = move away from camera)
        if gamepad & BUTTON_UP != 0 {
            PLAYER_Z += PLAYER_SPEED;
        }
        if gamepad & BUTTON_DOWN != 0 {
            PLAYER_Z -= PLAYER_SPEED;
        }

        // Keep player within world bounds
        if PLAYER_X < -WORLD_SIZE {
            PLAYER_X = -WORLD_SIZE;
        }
        if PLAYER_X > WORLD_SIZE {
            PLAYER_X = WORLD_SIZE;
        }
        if PLAYER_Z < -WORLD_SIZE {
            PLAYER_Z = -WORLD_SIZE;
        }
        if PLAYER_Z > WORLD_SIZE {
            PLAYER_Z = WORLD_SIZE;
        }

        // Rotate player (0-255 wraps around)
        PLAYER_ANGLE = (PLAYER_ANGLE + 2) % 256;
    }
}

fn update_items() {
    unsafe {
        // Rotate all items
        ITEM_ANGLE = (ITEM_ANGLE + 3) % 256;

        // Check if player collected any items
        for i in 0..NUM_ITEMS {
            if !ITEM_ACTIVE[i] {
                continue;
            }

            // Calculate distance to player (squared, no sqrt needed)
            let dx = ITEM_X[i] - PLAYER_X;
            let dz = ITEM_Z[i] - PLAYER_Z;
            let dist_squared = dx * dx + dz * dz;

            // Check if close enough to collect
            if dist_squared < COLLECT_DISTANCE {
                ITEM_ACTIVE[i] = false;
                SCORE += 100;

                // Play collection sound
                tone(
                    tone_frequency(600, 900),
                    tone_duration(0, 0, 10, 0),
                    tone_volume(50, 0),
                    tone_flags(TONE_PULSE1, 0, 0),
                );
            }
        }

        // Respawn inactive items after a delay
        if FRAME_COUNT % 128 == 0 {
            for i in 0..NUM_ITEMS {
                if !ITEM_ACTIVE[i] {
                    respawn_item(i);
                }
            }
        }
    }
}

// ============================================================================
// Draw Functions
// ============================================================================

fn draw_floor() {
    let mut x: i32 = -8;
    while x <= 8 {
        let mut z: i32 = -8;
        while z <= 8 {
            draw3d_point(x as f32, 0.0, z as f32, 1);
            z += 2;
        }
        x += 2;
    }
}

fn draw_player() {
    unsafe {
        draw3d_cube(
            PLAYER_X, 0.6, PLAYER_Z,
            0, PLAYER_ANGLE, 0,
            0.5,
            2, // Color (green)
        );
    }
}

fn draw_items() {
    unsafe {
        for i in 0..NUM_ITEMS {
            if !ITEM_ACTIVE[i] {
                continue;
            }

            // Floating animation using sine wave
            let phase = (FRAME_COUNT + (i as u32) * 30) as f32 * 0.1;
            let float_y = 0.8 + sinf(phase) * 0.3;

            // Draw cube with tumbling rotation
            draw3d_cube(
                ITEM_X[i], float_y, ITEM_Z[i],
                ITEM_ANGLE, ITEM_ANGLE * 2, 0,
                0.4,
                3, // Color (orange)
            );
        }
    }
}

fn draw_ui() {
    flush3d();

    // Draw score label and value
    set_draw_color(4);
    text("SCORE:", 8, 8);
    unsafe { text_i32(SCORE, 64, 8); }

    // Draw instructions
    set_draw_color(3);
    text("COLLECT THE CUBES!", 8, 220);
}

// ============================================================================
// WASM-4 Entry Points
// ============================================================================

#[no_mangle]
pub extern "C" fn start() {
    unsafe {
        (*PALETTE)[0] = COLOR_BACKGROUND;
        (*PALETTE)[1] = COLOR_GRID;
        (*PALETTE)[2] = COLOR_PLAYER;
        (*PALETTE)[3] = COLOR_ITEM;
    }

    // Setup 3D camera
    draw3d_set_perspective(30.0, 0.1, 200.0);
    draw3d_set_camera(
        0.0, 26.0, -20.0, // Eye position
        0.0, 0.0, 0.0,    // Look at point
        0.0, 1.0, 0.0,    // Up vector
    );
    draw3d_set_light(1.0, 0.0, 0.5);

    // Initialize items
    init_items();
}

#[no_mangle]
pub extern "C" fn update() {
    unsafe {
        FRAME_COUNT += 1;
    }

    // --- UPDATE PHASE ---
    update_player();
    update_items();

    // --- DRAW PHASE ---

    // Clear screen with background color
    set_draw_color(1);
    rect(0, 0, 256, 240);

    // Draw 3D objects (order matters for depth!)
    draw_floor();
    draw_items();
    draw_player();

    // Draw 2D UI on top of everything
    draw_ui();
}

// Required for no_std
#[panic_handler]
fn panic(_info: &core::panic::PanicInfo) -> ! {
    loop {}
}
