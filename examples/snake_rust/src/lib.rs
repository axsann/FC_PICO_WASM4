#![no_std]

mod game;
mod palette;
mod snake;
mod wasm4;

use game::Game;

// ============================================================================
// Panic Handler (required for no_std)
// ============================================================================

#[panic_handler]
fn panic(_info: &core::panic::PanicInfo) -> ! {
    loop {}
}

// ============================================================================
// Global Game State (WASM is single-threaded, so static mut is safe)
// ============================================================================

static mut GAME: Game = Game::new();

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
    // Set palette - Classic snake game style
    palette::set_palette([
        0x000000, // Black - background
        0xB01262, // Red (FC $14) - fruit
        0x008900, // Green (FC $1A) - body
        0x56D522, // Bright green (FC $2A) - head/leaf
    ]);
}

#[no_mangle]
fn update() {
    unsafe {
        GAME.update();
    }
}
