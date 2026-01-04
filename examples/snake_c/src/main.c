// ============================================================================
// Snake Game for FC PICO (256x240 full screen) - C version
// Based on WASM-4 tutorial snake-c
// ============================================================================

#include "wasm4.h"
#include "snake.h"

// ============================================================================
// FC PICO Mode Detection (required export)
// ============================================================================

uint32_t getFamicomMode(void)
{
    return 1;  // This game uses Famicom mode (256x240)
}

// ============================================================================
// Game State
// ============================================================================

static struct snake snake;
static struct point fruit;
static uint32_t frame_count = 0;
static uint8_t prev_state = 0;
static uint32_t rng_state = 12345;

// ============================================================================
// 16x16 Apple Sprite (2BPP)
// Colors: 0=transparent, 1=red (fruit), 2=green (leaf), 3=stem (green)
// ============================================================================

static const uint8_t apple_sprite[] = {
    0x00, 0xC0, 0x00, 0x00,  // row 0:      |
    0x02, 0xF0, 0x00, 0x00,  // row 1:     @||
    0x0A, 0xA8, 0x00, 0x00,  // row 2:    @@@@@
    0x00, 0x55, 0x00, 0x00,  // row 3:     ****
    0x01, 0x55, 0x50, 0x00,  // row 4:    *******
    0x05, 0x55, 0x54, 0x00,  // row 5:   *********
    0x05, 0x55, 0x54, 0x00,  // row 6:   *********
    0x15, 0x55, 0x55, 0x00,  // row 7:  ***********
    0x15, 0x55, 0x55, 0x00,  // row 8:  ***********
    0x15, 0x55, 0x55, 0x00,  // row 9:  ***********
    0x15, 0x55, 0x55, 0x00,  // row 10: ***********
    0x05, 0x55, 0x54, 0x00,  // row 11:  *********
    0x05, 0x55, 0x54, 0x00,  // row 12:  *********
    0x01, 0x55, 0x50, 0x00,  // row 13:   *******
    0x00, 0x55, 0x00, 0x00,  // row 14:    ****
    0x00, 0x00, 0x00, 0x00,  // row 15:
};

// ============================================================================
// Simple PRNG (xorshift)
// ============================================================================

static uint32_t random_next(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void spawn_fruit(void)
{
    fruit.x = random_next() % GRID_WIDTH;
    fruit.y = random_next() % GRID_HEIGHT;
}

// ============================================================================
// Input Handling
// ============================================================================

static void input(void)
{
    // Seed RNG with frame count for variety
    rng_state ^= frame_count;

    const uint8_t gamepad = *GAMEPAD1;
    const uint8_t just_pressed = gamepad & (gamepad ^ prev_state);

    if (just_pressed & BUTTON_UP)    snake_up(&snake);
    if (just_pressed & BUTTON_DOWN)  snake_down(&snake);
    if (just_pressed & BUTTON_LEFT)  snake_left(&snake);
    if (just_pressed & BUTTON_RIGHT) snake_right(&snake);

    prev_state = gamepad;
}

// ============================================================================
// Game Entry Points
// ============================================================================

void start(void)
{
    // Set palette - Classic snake game style
    // 0: Background (black)
    // 1: Fruit (red)
    // 2: Snake body (green)
    // 3: Snake head (bright green)
    PALETTE[0] = 0x000000;  // Black - background
    PALETTE[1] = 0xB01262;  // Red (FC $14) - fruit
    PALETTE[2] = 0x008900;  // Green (FC $1A) - body
    PALETTE[3] = 0x56D522;  // Bright green (FC $2A) - head/leaf

    snake_reset(&snake);
    spawn_fruit();
}

void update(void)
{
    frame_count++;

    input();

    if (frame_count % 15 == 0)
    {
        snake_update(&snake);

        // Check death
        if (snake_isdead(&snake))
        {
            // Death sound (low rumble with frequency sweep)
            tone(
                200 | (50 << 16),       // freq: 200Hz -> 50Hz
                30,                      // sustain: 30 frames
                80,                      // volume: 80
                TONE_NOISE               // noise channel
            );
            snake_reset(&snake);
        }

        // Check fruit collision
        if (snake.body[0].x == fruit.x && snake.body[0].y == fruit.y)
        {
            // Eat sound (high chirp with upward sweep)
            tone(
                800 | (1200 << 16),      // freq: 800Hz -> 1200Hz
                8,                        // sustain: 8 frames
                60,                       // volume: 60
                TONE_PULSE1               // pulse1 channel
            );
            snake_grow(&snake);
            spawn_fruit();
        }
    }

    // Clear screen (fill=1 black)
    *DRAW_COLORS = 0x0001;
    rect(0, 0, 256, 240);

    // Draw snake
    snake_draw(&snake);

    // Draw apple
    // Sprite colors: 0=transparent, 1=red, 2=leaf(green), 3=stem(green)
    *DRAW_COLORS = 0x4420;
    blit(apple_sprite,
         fruit.x * CELL_SIZE,
         fruit.y * CELL_SIZE,
         16, 16,
         BLIT_2BPP);
}
