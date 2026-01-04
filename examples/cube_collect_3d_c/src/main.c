// ============================================================================
// Cube Collect - FC PICO WASM-4 3D Tutorial Game (C version)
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

#include "wasm4.h"

// ============================================================================
// FC PICO Mode Detection (required export)
// ============================================================================

uint32_t getFamicomMode(void)
{
    return 1; // This game uses Famicom mode (256x240)
}

// ============================================================================
// Game Settings - Adjust these to change game behavior!
// ============================================================================

#define PLAYER_SPEED 0.15f      // How fast the player moves
#define WORLD_SIZE 7.0f         // Play area boundary (-7 to +7)
#define NUM_ITEMS 5             // Number of collectible cubes
#define COLLECT_DISTANCE 1.44f  // How close to collect an item (squared)

// ============================================================================
// Color Palette (4 colors: index 0-3)
// ============================================================================

#define COLOR_BACKGROUND 0x1904AC  // Deep purple-blue - index 0
#define COLOR_GRID       0x57A5FF  // Bright blue - index 1
#define COLOR_PLAYER     0x56D522  // Bright green - index 2
#define COLOR_ITEM       0xDE9020  // Orange - index 3

// ============================================================================
// Game State Variables
// ============================================================================

// Player state
static float playerX = 0.0f;      // Player X position (left/right)
static float playerZ = 0.0f;      // Player Z position (forward/back)
static uint32_t playerAngle = 0;  // Player rotation (0-255 = 0-360 degrees)

// Item state (arrays for multiple items)
static float itemX[NUM_ITEMS];
static float itemZ[NUM_ITEMS];
static int itemActive[NUM_ITEMS];
static uint32_t itemAngle = 0;    // Shared rotation for all items

// Game state
static int32_t score = 0;
static uint32_t frameCount = 0;   // Counts frames (60 per second)

// Simple random number generator (LCG)
static uint32_t randState = 12345;

// ============================================================================
// Utility Functions
// ============================================================================

// Simple pseudo-random number generator
static uint32_t randomNext(void)
{
    randState = randState * 1103515245 + 12345;
    return (randState >> 16) & 0x7FFF;
}

// Random float between 0.0 and 1.0
static float randomFloat(void)
{
    return (float)randomNext() / 32767.0f;
}

// Sine function using Taylor series (accurate for any input)
static float sinf_approx(float x)
{
    // Normalize to [-PI, PI]
    const float PI = 3.14159265f;
    const float TWO_PI = 6.28318530f;

    // Reduce to [-PI, PI] range
    while (x > PI) x -= TWO_PI;
    while (x < -PI) x += TWO_PI;

    // Taylor series: sin(x) = x - x^3/6 + x^5/120 - x^7/5040
    float x2 = x * x;
    float x3 = x2 * x;
    float x5 = x3 * x2;
    float x7 = x5 * x2;

    return x - x3 / 6.0f + x5 / 120.0f - x7 / 5040.0f;
}

// Integer to string conversion
static void intToStr(int32_t value, char* buf)
{
    char temp[16];
    int i = 0;
    int negative = 0;

    if (value < 0) {
        negative = 1;
        value = -value;
    }

    if (value == 0) {
        temp[i++] = '0';
    } else {
        while (value > 0) {
            temp[i++] = '0' + (value % 10);
            value /= 10;
        }
    }

    int j = 0;
    if (negative) {
        buf[j++] = '-';
    }

    while (i > 0) {
        buf[j++] = temp[--i];
    }
    buf[j] = '\0';
}

// ============================================================================
// Initialization Functions
// ============================================================================

// Place a single item at a random position
static void respawnItem(int index)
{
    // Random position within play area (-6 to +6)
    itemX[index] = randomFloat() * 12.0f - 6.0f;
    itemZ[index] = randomFloat() * 12.0f - 6.0f;
    itemActive[index] = 1;
}

// Place all items at random positions
static void initItems(void)
{
    for (int i = 0; i < NUM_ITEMS; i++) {
        respawnItem(i);
    }
}

// ============================================================================
// Update Functions (called every frame)
// ============================================================================

// Handle player input and movement
static void updatePlayer(void)
{
    // Read gamepad state
    uint8_t gamepad = *GAMEPAD1;

    // Move left/right (camera looks from behind, so X is flipped)
    if (gamepad & BUTTON_LEFT) {
        playerX += PLAYER_SPEED;
    }
    if (gamepad & BUTTON_RIGHT) {
        playerX -= PLAYER_SPEED;
    }

    // Move forward/back (up key = move away from camera)
    if (gamepad & BUTTON_UP) {
        playerZ += PLAYER_SPEED;
    }
    if (gamepad & BUTTON_DOWN) {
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
static void updateItems(void)
{
    // Rotate all items
    itemAngle = (itemAngle + 3) % 256;

    // Check if player collected any items
    for (int i = 0; i < NUM_ITEMS; i++) {
        if (!itemActive[i]) continue;  // Skip inactive items

        // Calculate distance to player (squared, no sqrt needed)
        float dx = itemX[i] - playerX;
        float dz = itemZ[i] - playerZ;
        float distSquared = dx * dx + dz * dz;

        // Check if close enough to collect
        if (distSquared < COLLECT_DISTANCE) {
            itemActive[i] = 0;  // Deactivate item
            score += 100;       // Add points

            // Play collection sound
            tone(
                600 | (900 << 16),  // sweep 600Hz -> 900Hz
                10,                 // sustain 10 frames
                50,                 // volume 50
                TONE_PULSE1         // pulse1 channel
            );
        }
    }

    // Respawn inactive items after a delay
    if (frameCount % 128 == 0) {
        for (int i = 0; i < NUM_ITEMS; i++) {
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
static void drawFloor(void)
{
    // Draw dots at regular intervals to show the floor
    for (int x = -8; x <= 8; x += 2) {
        for (int z = -8; z <= 8; z += 2) {
            draw3dPoint((float)x, 0.0f, (float)z, 1);
        }
    }
}

// Draw the player cube
static void drawPlayer(void)
{
    draw3dCube(
        playerX, 0.6f, playerZ,  // Position (slightly above floor)
        0, playerAngle, 0,        // Rotation (only Y-axis)
        0.5f,                     // Scale
        2                         // Color (green)
    );
}

// Draw all collectible items
static void drawItems(void)
{
    for (int i = 0; i < NUM_ITEMS; i++) {
        if (!itemActive[i]) continue;  // Skip inactive items

        // Floating animation using sine wave
        float phase = (float)(frameCount + (uint32_t)i * 30) * 0.1f;
        float floatY = 0.8f + sinf_approx(phase) * 0.3f;

        // Draw cube with tumbling rotation
        draw3dCube(
            itemX[i], floatY, itemZ[i],
            itemAngle, itemAngle * 2, 0,
            0.4f,
            3  // Color (orange)
        );
    }
}

// Draw 2D UI elements on top of 3D scene
static void drawUI(void)
{
    // IMPORTANT: Call flush3d() before 2D drawing!
    flush3d();

    // Draw score label (top-left)
    *DRAW_COLORS = 4;  // Orange
    text("SCORE:", 8, 8);

    // Draw score value
    char scoreBuf[16];
    intToStr(score, scoreBuf);
    text(scoreBuf, 64, 8);

    // Draw instructions (bottom)
    *DRAW_COLORS = 3;  // Green
    text("COLLECT THE CUBES!", 8, 220);
}

// ============================================================================
// WASM-4 Entry Points
// ============================================================================

// Called once at game start
void start(void)
{
    // Set color palette
    PALETTE[0] = COLOR_BACKGROUND;
    PALETTE[1] = COLOR_GRID;
    PALETTE[2] = COLOR_PLAYER;
    PALETTE[3] = COLOR_ITEM;

    // Setup 3D camera
    draw3dSetPerspective(30.0f, 0.1f, 200.0f);
    draw3dSetCamera(
        0.0f, 26.0f, -20.0f,  // Eye position (above and behind)
        0.0f, 0.0f, 0.0f,     // Look at point (origin)
        0.0f, 1.0f, 0.0f      // Up vector
    );
    draw3dSetLight(1.0f, 0.0f, 0.5f);

    // Initialize items
    initItems();
}

// Called every frame (60 times per second)
void update(void)
{
    frameCount++;

    // --- UPDATE PHASE ---
    updatePlayer();
    updateItems();

    // --- DRAW PHASE ---

    // Clear screen with background color
    *DRAW_COLORS = 1;
    rect(0, 0, 256, 240);

    // Draw 3D objects (order matters for depth!)
    drawFloor();
    drawItems();
    drawPlayer();

    // Draw 2D UI on top of everything
    drawUI();
}
