// ============================================================================
// Cube Collect - FC PICO WASM-4 3D Tutorial Game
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

import * as w4 from "./wasm4";

// Re-export for FC PICO mode detection (required)
export { getFamicomMode } from "./wasm4";

// ============================================================================
// Game Settings - Adjust these to change game behavior!
// ============================================================================

const PLAYER_SPEED: f32 = 0.15;    // How fast the player moves
const WORLD_SIZE: f32 = 7.0;       // Play area boundary (-7 to +7)
const NUM_ITEMS: i32 = 5;          // Number of collectible cubes
const COLLECT_DISTANCE: f32 = 1.2; // How close to collect an item

// ============================================================================
// Color Palette (4 colors: index 0-3)
// ============================================================================
// FC PICO uses a 4-color palette. Colors are converted to FC's 64-color palette.
// Use bright colors because 3D shading makes surfaces darker!
// Note: 3D draw functions use color 0-3 (same as palette index)
//
// FC Palette reference (bright colors):
//   0x57A5FF (bright blue), 0xFFFFFF (white), 0x56D522 (bright green)
//   0xDE9020 (orange), 0xF8746D (pink), 0x3EC1C8 (cyan)

const COLOR_BACKGROUND: u32 = 0x1904AC;  // Deep purple-blue (FC $02)
const COLOR_GRID: u32       = 0x57A5FF;  // Bright blue (FC $21)
const COLOR_PLAYER: u32     = 0x56D522;  // Bright green (FC $2A)
const COLOR_ITEM: u32       = 0xDE9020;  // Orange (FC $27)

// ============================================================================
// Game State Variables
// ============================================================================

// Player state
let playerX: f32 = 0.0;       // Player X position (left/right)
let playerZ: f32 = 0.0;       // Player Z position (forward/back)
let playerAngle: u32 = 0;     // Player rotation (0-255 = 0-360 degrees)

// Item state (arrays for multiple items)
const itemX: StaticArray<f32> = new StaticArray<f32>(NUM_ITEMS);
const itemZ: StaticArray<f32> = new StaticArray<f32>(NUM_ITEMS);
const itemActive: StaticArray<bool> = new StaticArray<bool>(NUM_ITEMS);
let itemAngle: u32 = 0;       // Shared rotation for all items

// Game state
let score: i32 = 0;
let frameCount: u32 = 0;      // Counts frames (60 per second)

// ============================================================================
// Initialization Functions
// ============================================================================

// Place all items at random positions
function initItems(): void {
    for (let i: i32 = 0; i < NUM_ITEMS; i++) {
        respawnItem(i);
    }
}

// Place a single item at a random position
function respawnItem(index: i32): void {
    // Random position within play area (-6 to +6)
    itemX[index] = f32(Math.random() * 12.0 - 6.0);
    itemZ[index] = f32(Math.random() * 12.0 - 6.0);
    itemActive[index] = true;
}

// ============================================================================
// Update Functions (called every frame)
// ============================================================================

// Handle player input and movement
function updatePlayer(): void {
    // Read gamepad state
    const gamepad = load<u8>(w4.GAMEPAD1);

    // Move left/right (camera looks from behind, so X is flipped)
    if (gamepad & w4.BUTTON_LEFT) {
        playerX += PLAYER_SPEED;
    }
    if (gamepad & w4.BUTTON_RIGHT) {
        playerX -= PLAYER_SPEED;
    }

    // Move forward/back (up key = move away from camera)
    if (gamepad & w4.BUTTON_UP) {
        playerZ += PLAYER_SPEED;
    }
    if (gamepad & w4.BUTTON_DOWN) {
        playerZ -= PLAYER_SPEED;
    }

    // Keep player within world bounds
    if (playerX < -WORLD_SIZE) playerX = -WORLD_SIZE;
    if (playerX > WORLD_SIZE) playerX = WORLD_SIZE;
    if (playerZ < -WORLD_SIZE) playerZ = -WORLD_SIZE;
    if (playerZ > WORLD_SIZE) playerZ = WORLD_SIZE;

    // Rotate player (0-255 wraps around)
    playerAngle = (playerAngle + 2) % 256;
}

// Update items: check collection and respawn
function updateItems(): void {
    // Rotate all items
    itemAngle = (itemAngle + 3) % 256;

    // Check if player collected any items
    for (let i: i32 = 0; i < NUM_ITEMS; i++) {
        if (!itemActive[i]) continue;  // Skip inactive items

        // Calculate distance to player (squared, no sqrt needed)
        const dx = itemX[i] - playerX;
        const dz = itemZ[i] - playerZ;
        const distSquared = dx * dx + dz * dz;

        // Check if close enough to collect
        if (distSquared < COLLECT_DISTANCE) {
            itemActive[i] = false;  // Deactivate item
            score += 100;           // Add points

            // Play collection sound
            // tone(frequency, duration, volume, flags)
            // frequency: start | (end << 16) for sweep
            w4.tone(600 | (900 << 16), 10, 50, w4.TONE_PULSE1);
        }
    }

    // Respawn inactive items after a delay
    // (frameCount % 128 == 0) triggers every ~2 seconds at 60fps
    if (frameCount % 128 == 0) {
        for (let i: i32 = 0; i < NUM_ITEMS; i++) {
            if (!itemActive[i]) {
                respawnItem(i);
            }
        }
    }
}

// ============================================================================
// Draw Functions
// ============================================================================

// Draw floor grid using 3D points
function drawFloor(): void {
    // Draw dots at regular intervals to show the floor
    for (let x: i32 = -8; x <= 8; x += 2) {
        for (let z: i32 = -8; z <= 8; z += 2) {
            // draw3dPoint(x, y, z, color)
            // y=0 means on the floor
            // color 2 = palette index 1 (gray-purple)
            w4.draw3dPoint(f32(x), 0.0, f32(z), 2);
        }
    }
}

// Draw the player cube
function drawPlayer(): void {
    // draw3dCube(x, y, z, angleX, angleY, angleZ, scale, color)
    // - Position: (playerX, 0.6, playerZ) - slightly above floor
    // - Rotation: only Y-axis rotation (spinning)
    // - Scale: 0.5 (half size)
    // - Color: 0-3 maps to palette index 0-3
    w4.draw3dCube(
        playerX, 0.6, playerZ,
        0, playerAngle, 0,
        0.5,
        2  // Palette index 2 (cyan)
    );
}

// Draw all collectible items
function drawItems(): void {
    for (let i: i32 = 0; i < NUM_ITEMS; i++) {
        if (!itemActive[i]) continue;  // Skip inactive items

        // Floating animation using sine wave
        // sin() returns -1 to 1, so floatY goes from 0.5 to 1.1
        const floatY: f32 = 0.8 + f32(Math.sin(f64(frameCount + i * 30) * 0.1)) * 0.3;

        // Draw cube with tumbling rotation
        // Color: 0-3 maps to palette index 0-3
        w4.draw3dCube(
            itemX[i], floatY, itemZ[i],
            itemAngle, itemAngle * 2, 0,
            0.4,
            3  // Palette index 3 (white)
        );
    }
}

// Draw 2D UI elements on top of 3D scene
function drawUI(): void {
    // IMPORTANT: Call flush3d() before 2D drawing!
    // This commits 3D rendering and allows 2D to draw on top.
    w4.flush3d();

    // Draw score (top-left)
    // DRAW_COLORS uses palette indices (1-4, where 0 = transparent)
    store<u16>(w4.DRAW_COLORS, 0x04);  // Color 4 = yellow
    w4.text("SCORE: " + score.toString(), 8, 8);

    // Draw instructions (bottom)
    store<u16>(w4.DRAW_COLORS, 0x03);  // Color 3 = green
    w4.text("COLLECT THE CUBES!", 8, 220);
}

// ============================================================================
// WASM-4 Entry Points
// ============================================================================

// Called once at game start
export function start(): void {
    // Set palette
    store<u32>(w4.PALETTE, COLOR_BACKGROUND, 0 * sizeof<u32>());
    store<u32>(w4.PALETTE, COLOR_GRID,       1 * sizeof<u32>());
    store<u32>(w4.PALETTE, COLOR_PLAYER,     2 * sizeof<u32>());
    store<u32>(w4.PALETTE, COLOR_ITEM,       3 * sizeof<u32>());
    // Setup 3D camera
    // Perspective: field of view, near plane, far plane
    w4.draw3dSetPerspective(30.0, 0.1, 200.0);

    // Camera position and orientation
    // Eye: where the camera is (above and behind the play area)
    // Center: what the camera looks at (origin)
    // Up: which direction is "up" (Y axis)
    w4.draw3dSetCamera(
        0.0, 26.0, -20.0,   // Eye position
        0.0, 0.0, 0.0,      // Look at point
        0.0, 1.0, 0.0       // Up vector
    );

    // Set light direction (for shading)
    w4.draw3dSetLight(1.0, 0.0, 0.5);

    // Initialize items
    initItems();
}

// Called every frame (60 times per second)
export function update(): void {
    frameCount++;

    // --- UPDATE PHASE ---
    updatePlayer();
    updateItems();

    // --- DRAW PHASE ---

    // Clear screen with background color
    store<u16>(w4.DRAW_COLORS, 0x01);  // Color 1 = background
    w4.rect(0, 0, 256, 240);

    // Draw 3D objects (order matters for depth!)
    drawFloor();   // Draw floor first (behind everything)
    drawItems();   // Draw items
    drawPlayer();  // Draw player last (on top if same depth)

    // Draw 2D UI on top of everything
    drawUI();
}
