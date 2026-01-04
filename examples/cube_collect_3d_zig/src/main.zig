// ============================================================================
// Cube Collect - FC PICO WASM-4 3D Tutorial Game (Zig version)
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

const std = @import("std");
const w4 = @import("wasm4.zig");

// ============================================================================
// FC PICO Mode Detection (required export)
// ============================================================================

export fn getFamicomMode() u32 {
    return 1; // This game uses Famicom mode (256x240)
}

// ============================================================================
// Game Settings - Adjust these to change game behavior!
// ============================================================================

const PLAYER_SPEED: f32 = 0.15; // How fast the player moves
const WORLD_SIZE: f32 = 7.0; // Play area boundary (-7 to +7)
const NUM_ITEMS: usize = 5; // Number of collectible cubes
const COLLECT_DISTANCE: f32 = 1.44; // How close to collect an item (squared)

// ============================================================================
// Color Palette (4 colors: index 0-3)
// ============================================================================
// FC PICO uses a 4-color palette. Colors are converted to FC's 64-color palette.
//
// 3D color format: (shadeColor << 4) | brightColor
//   - Lower 4 bits: bright color (palette index 0-3)
//   - Upper 4 bits: shade color (palette index 0-3)
//   Example: 0x12 = bright is index 2, shade is index 1
//
// FC Palette reference:
//   0x57A5FF (bright blue), 0x56D522 (bright green), 0xDE9020 (orange)

const COLOR_BACKGROUND: u32 = 0x1904AC; // Deep purple-blue - index 0
const COLOR_GRID: u32 = 0x57A5FF; // Bright blue - index 1
const COLOR_PLAYER: u32 = 0x56D522; // Bright green - index 2
const COLOR_ITEM: u32 = 0xDE9020; // Orange - index 3

// ============================================================================
// Game State Variables
// ============================================================================

// Player state
var player_x: f32 = 0.0; // Player X position (left/right)
var player_z: f32 = 0.0; // Player Z position (forward/back)
var player_angle: u32 = 0; // Player rotation (0-255 = 0-360 degrees)

// Item state (arrays for multiple items)
var item_x: [NUM_ITEMS]f32 = undefined;
var item_z: [NUM_ITEMS]f32 = undefined;
var item_active: [NUM_ITEMS]bool = undefined;
var item_angle: u32 = 0; // Shared rotation for all items

// Game state
var score: i32 = 0;
var frame_count: u32 = 0; // Counts frames (60 per second)

// Random number generator
var prng: std.Random.DefaultPrng = undefined;
var random: std.Random = undefined;

// ============================================================================
// Initialization Functions
// ============================================================================

// Place all items at random positions
fn initItems() void {
    for (0..NUM_ITEMS) |i| {
        respawnItem(i);
    }
}

// Place a single item at a random position
fn respawnItem(index: usize) void {
    // Random position within play area (-6 to +6)
    item_x[index] = random.float(f32) * 12.0 - 6.0;
    item_z[index] = random.float(f32) * 12.0 - 6.0;
    item_active[index] = true;
}

// ============================================================================
// Update Functions (called every frame)
// ============================================================================

// Handle player input and movement
fn updatePlayer() void {
    // Read gamepad state
    const gamepad = w4.GAMEPAD1.*;

    // Move left/right (camera looks from behind, so X is flipped)
    if (gamepad & w4.BUTTON_LEFT != 0) {
        player_x += PLAYER_SPEED;
    }
    if (gamepad & w4.BUTTON_RIGHT != 0) {
        player_x -= PLAYER_SPEED;
    }

    // Move forward/back (up key = move away from camera)
    if (gamepad & w4.BUTTON_UP != 0) {
        player_z += PLAYER_SPEED;
    }
    if (gamepad & w4.BUTTON_DOWN != 0) {
        player_z -= PLAYER_SPEED;
    }

    // Keep player within world bounds
    if (player_x < -WORLD_SIZE) player_x = -WORLD_SIZE;
    if (player_x > WORLD_SIZE) player_x = WORLD_SIZE;
    if (player_z < -WORLD_SIZE) player_z = -WORLD_SIZE;
    if (player_z > WORLD_SIZE) player_z = WORLD_SIZE;

    // Rotate player (0-255 wraps around)
    player_angle = (player_angle + 2) % 256;
}

// Update items: check collection and respawn
fn updateItems() void {
    // Rotate all items
    item_angle = (item_angle + 3) % 256;

    // Check if player collected any items
    for (0..NUM_ITEMS) |i| {
        if (!item_active[i]) continue; // Skip inactive items

        // Calculate distance to player (squared, no sqrt needed)
        const dx = item_x[i] - player_x;
        const dz = item_z[i] - player_z;
        const dist_squared = dx * dx + dz * dz;

        // Check if close enough to collect
        if (dist_squared < COLLECT_DISTANCE) {
            item_active[i] = false; // Deactivate item
            score += 100; // Add points

            // Play collection sound
            // tone(frequency, duration, volume, flags)
            // frequency: start | (end << 16) for sweep
            w4.tone(
                w4.toneFrequency(600, 900), // sweep 600Hz -> 900Hz
                w4.toneDuration(0, 0, 10, 0), // sustain 10 frames
                w4.toneVolume(50, 0), // volume 50
                w4.toneFlags(w4.TONE_PULSE1, 0, 0), // pulse1 channel
            );
        }
    }

    // Respawn inactive items after a delay
    // (frame_count % 128 == 0) triggers every ~2 seconds at 60fps
    if (frame_count % 128 == 0) {
        for (0..NUM_ITEMS) |i| {
            if (!item_active[i]) {
                respawnItem(i);
            }
        }
    }
}

// ============================================================================
// Draw Functions
// ============================================================================

// Draw floor grid using 3D points
fn drawFloor() void {
    // Draw dots at regular intervals to show the floor
    var x: i32 = -8;
    while (x <= 8) : (x += 2) {
        var z: i32 = -8;
        while (z <= 8) : (z += 2) {
            // draw3dPoint(x, y, z, color)
            // y=0 means on the floor
            // Points don't use dithering, so just use palette index directly
            w4.draw3dPoint(@floatFromInt(x), 0.0, @floatFromInt(z), 1); // shade color
        }
    }
}

// Draw the player cube
fn drawPlayer() void {
    // draw3dCube(x, y, z, angleX, angleY, angleZ, scale, color)
    // - Position: (player_x, 0.6, player_z) - slightly above floor
    // - Rotation: only Y-axis rotation (spinning)
    // - Scale: 0.5 (half size)
    // - Color format: (shadeColor << 4) | brightColor
    w4.draw3dCube(
        player_x,
        0.6,
        player_z,
        0,
        player_angle,
        0,
        0.5,
        2, // Same as AS version (test)
    );
}

// Draw all collectible items
fn drawItems() void {
    for (0..NUM_ITEMS) |i| {
        if (!item_active[i]) continue; // Skip inactive items

        // Floating animation using sine wave
        // sin() returns -1 to 1, so float_y goes from 0.5 to 1.1
        const phase: f32 = @as(f32, @floatFromInt(frame_count + @as(u32, @intCast(i)) * 30)) * 0.1;
        const float_y: f32 = 0.8 + @sin(phase) * 0.3;

        // Draw cube with tumbling rotation
        // Color format: (shadeColor << 4) | brightColor
        w4.draw3dCube(
            item_x[i],
            float_y,
            item_z[i],
            item_angle,
            item_angle * 2,
            0,
            0.4,
            3, // Same as AS version (test)
        );
    }
}

// Draw 2D UI elements on top of 3D scene
fn drawUI() void {
    // IMPORTANT: Call flush3d() before 2D drawing!
    // This commits 3D rendering and allows 2D to draw on top.
    w4.flush3d();

    // Draw score (top-left)
    // DRAW_COLORS uses palette indices (1-4, where 0 = transparent)
    w4.setFillColor(4); // Color 4 = orange
    w4.text("SCORE:", 8, 8);

    // Draw score value
    var buf: [16]u8 = undefined;
    const score_str = formatInt(&buf, score);
    w4.text(score_str.ptr, 64, 8);

    // Draw instructions (bottom)
    w4.setFillColor(3); // Color 3 = green
    w4.text("COLLECT THE CUBES!", 8, 220);
}

// Simple integer to string conversion
fn formatInt(buf: []u8, value: i32) []const u8 {
    var v: u32 = if (value < 0) @intCast(-value) else @intCast(value);
    var i: usize = buf.len;

    if (v == 0) {
        i -= 1;
        buf[i] = '0';
    } else {
        while (v > 0) {
            i -= 1;
            buf[i] = @intCast('0' + (v % 10));
            v /= 10;
        }
    }

    if (value < 0) {
        i -= 1;
        buf[i] = '-';
    }

    // Null terminate for C string
    buf[buf.len - 1] = 0;
    return buf[i..];
}

// ============================================================================
// WASM-4 Entry Points
// ============================================================================

// Called once at game start
export fn start() void {
    w4.PALETTE.* = .{
        COLOR_BACKGROUND,
        COLOR_GRID,
        COLOR_PLAYER,
        COLOR_ITEM,
    };
    // Initialize random number generator
    prng = std.Random.DefaultPrng.init(12345);
    random = prng.random();

    // Setup 3D camera
    // Perspective: field of view, near plane, far plane
    w4.draw3dSetPerspective(30.0, 0.1, 200.0);

    // Camera position and orientation
    // Eye: where the camera is (above and behind the play area)
    // Center: what the camera looks at (origin)
    // Up: which direction is "up" (Y axis)
    w4.draw3dSetCamera(
        0.0,
        26.0,
        -20.0, // Eye position
        0.0,
        0.0,
        0.0, // Look at point
        0.0,
        1.0,
        0.0, // Up vector
    );

    // Set light direction (for shading)
    w4.draw3dSetLight(1.0, 0.0, 0.5);

    // Initialize items
    initItems();
}

// Called every frame (60 times per second)
export fn update() void {
    frame_count += 1;

    // --- UPDATE PHASE ---
    updatePlayer();
    updateItems();

    // --- DRAW PHASE ---

    // Clear screen with background color
    w4.setFillColor(1); // Color 1 = background
    w4.rect(0, 0, 256, 240);

    // Draw 3D objects (order matters for depth!)
    drawFloor(); // Draw floor first (behind everything)
    drawItems(); // Draw items
    drawPlayer(); // Draw player last (on top if same depth)

    // Draw 2D UI on top of everything
    drawUI();
}
