// ============================================================================
// Snake Game for FC PICO (256x240 full screen) - Zig version
// ============================================================================

const std = @import("std");

const w4 = @import("wasm4.zig");
const snake_mod = @import("snake.zig");
const Point = snake_mod.Point;
const Snake = snake_mod.Snake;
const GRID_WIDTH = snake_mod.GRID_WIDTH;
const GRID_HEIGHT = snake_mod.GRID_HEIGHT;
const CELL_SIZE = snake_mod.CELL_SIZE;

// ============================================================================
// FC PICO Mode Detection (required export)
// ============================================================================

export fn getFamicomMode() u32 {
    return 1; // This game uses Famicom mode (256x240)
}

// ============================================================================
// Game State
// ============================================================================

var prng: std.Random.DefaultPrng = undefined;
var random: std.Random = undefined;

var snake: Snake = undefined;
var fruit: Point = .{ .x = 10, .y = 8 };
var frame_count: u32 = 0;
var prev_state: u8 = 0;

// ============================================================================
// 16x16 Apple Sprite (2BPP)
// Colors: 0=transparent, 1=red (fruit), 2=green (leaf), 3=stem (green)
// ============================================================================

const apple_sprite = [64]u8{
    0x00, 0xC0, 0x00, 0x00, // row 0:      |
    0x02, 0xF0, 0x00, 0x00, // row 1:     @||
    0x0A, 0xA8, 0x00, 0x00, // row 2:    @@@@@
    0x00, 0x55, 0x00, 0x00, // row 3:     ****
    0x01, 0x55, 0x50, 0x00, // row 4:    *******
    0x05, 0x55, 0x54, 0x00, // row 5:   *********
    0x05, 0x55, 0x54, 0x00, // row 6:   *********
    0x15, 0x55, 0x55, 0x00, // row 7:  ***********
    0x15, 0x55, 0x55, 0x00, // row 8:  ***********
    0x15, 0x55, 0x55, 0x00, // row 9:  ***********
    0x15, 0x55, 0x55, 0x00, // row 10: ***********
    0x05, 0x55, 0x54, 0x00, // row 11:  *********
    0x05, 0x55, 0x54, 0x00, // row 12:  *********
    0x01, 0x55, 0x50, 0x00, // row 13:   *******
    0x00, 0x55, 0x00, 0x00, // row 14:    ****
    0x00, 0x00, 0x00, 0x00, // row 15:
};

// ============================================================================
// Input Handling
// ============================================================================

fn input() void {
    const gamepad = w4.GAMEPAD1.*;
    const just_pressed: u8 = gamepad & (gamepad ^ prev_state);

    if (just_pressed & w4.BUTTON_UP != 0) snake.up();
    if (just_pressed & w4.BUTTON_DOWN != 0) snake.down();
    if (just_pressed & w4.BUTTON_LEFT != 0) snake.left();
    if (just_pressed & w4.BUTTON_RIGHT != 0) snake.right();

    prev_state = gamepad;
}

// ============================================================================
// Game Entry Points
// ============================================================================

export fn start() void {
    prng = std.Random.DefaultPrng.init(0);
    random = prng.random();

    snake.reset();

    // Set palette - Classic snake game style
    // 0: Background (black)
    // 1: Fruit (red)
    // 2: Snake body (green)
    // 3: Snake head (bright green)
    w4.PALETTE.* = .{
        0x000000, // Black - background
        0xB01262, // Red (FC $14) - fruit
        0x008900, // Green (FC $1A) - body
        0x56D522, // Bright green (FC $2A) - head/leaf
    };
}

export fn update() void {
    frame_count += 1;

    input();

    if (frame_count % 15 == 0) {
        snake.update();

        // Check death
        if (snake.isDead()) {
            // Death sound (low rumble with frequency sweep)
            w4.tone(
                w4.toneFrequency(200, 50), // sweep 200Hz -> 50Hz
                w4.toneDuration(0, 0, 30, 0), // sustain 30 frames
                w4.toneVolume(80, 0), // volume 80
                w4.toneFlags(w4.TONE_NOISE, 0, 0), // noise channel
            );
            snake.reset();
        }

        // Check fruit collision
        if (std.meta.eql(snake.body[0], fruit)) {
            // Eat sound (high chirp with upward sweep)
            w4.tone(
                w4.toneFrequency(800, 1200), // sweep 800Hz -> 1200Hz
                w4.toneDuration(0, 0, 8, 0), // sustain 8 frames
                w4.toneVolume(60, 0), // volume 60
                w4.toneFlags(w4.TONE_PULSE1, 0, 0), // pulse1 channel
            );
            snake.grow();
            fruit = Point{
                .x = random.intRangeLessThan(i32, 0, GRID_WIDTH),
                .y = random.intRangeLessThan(i32, 0, GRID_HEIGHT),
            };
        }
    }

    // Clear screen (fill=1 black)
    w4.setFillColor(1);
    w4.rect(0, 0, 256, 240);

    // Draw snake
    snake.draw();

    // Draw apple
    // Sprite colors: 0=transparent, 1=red, 2=leaf(green), 3=stem(green)
    w4.setColors(0, 2, 4, 4);
    w4.blit(
        &apple_sprite,
        fruit.x * CELL_SIZE,
        fruit.y * CELL_SIZE,
        16,
        16,
        w4.BLIT_2BPP,
    );
}
