// ============================================================================
// Cube Collect - FC PICO WASM-4 3D Tutorial Game (C++ version)
// ============================================================================
//
// A simple 3D game tutorial for FC PICO.
// Collect the orange cubes with your green player cube!
//
// Controls:
//   - Arrow keys: Move the player
//   - The player automatically rotates
//
// ============================================================================

#include "wasm4.hpp"

// ============================================================================
// Game Settings
// ============================================================================

constexpr float PLAYER_SPEED = 0.15f;
constexpr float WORLD_SIZE = 7.0f;
constexpr int NUM_ITEMS = 5;
constexpr float COLLECT_DISTANCE = 1.44f;  // Squared distance

// ============================================================================
// Color Palette (4 colors: index 0-3)
// ============================================================================

constexpr uint32_t COLOR_BACKGROUND = 0x1904AC;  // Deep purple-blue
constexpr uint32_t COLOR_GRID = 0x57A5FF;        // Bright blue
constexpr uint32_t COLOR_PLAYER = 0x56D522;      // Bright green
constexpr uint32_t COLOR_ITEM = 0xDE9020;        // Orange

// ============================================================================
// Game State
// ============================================================================

static float playerX = 0.0f;
static float playerZ = 0.0f;
static uint32_t playerAngle = 0;

static float itemX[NUM_ITEMS];
static float itemZ[NUM_ITEMS];
static bool itemActive[NUM_ITEMS];
static uint32_t itemAngle = 0;

static int32_t score = 0;
static uint32_t frameCount = 0;

// Simple random number generator (LCG)
static uint32_t randState = 12345;

// ============================================================================
// Utility Functions
// ============================================================================

static uint32_t randomNext() {
    randState = randState * 1103515245 + 12345;
    return (randState >> 16) & 0x7FFF;
}

static float randomFloat() {
    return static_cast<float>(randomNext()) / 32767.0f;
}

static void intToStr(int32_t value, char* buf) {
    char temp[16];
    int i = 0;
    bool negative = false;

    if (value < 0) {
        negative = true;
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
// Item Functions
// ============================================================================

static void respawnItem(int index) {
    itemX[index] = randomFloat() * 12.0f - 6.0f;
    itemZ[index] = randomFloat() * 12.0f - 6.0f;
    itemActive[index] = true;
}

static void initItems() {
    for (int i = 0; i < NUM_ITEMS; i++) {
        respawnItem(i);
    }
}

// ============================================================================
// Update Functions
// ============================================================================

static void updatePlayer() {
    uint8_t gamepad = *GAMEPAD1;

    if (gamepad & BUTTON_LEFT) {
        playerX += PLAYER_SPEED;
    }
    if (gamepad & BUTTON_RIGHT) {
        playerX -= PLAYER_SPEED;
    }
    if (gamepad & BUTTON_UP) {
        playerZ += PLAYER_SPEED;
    }
    if (gamepad & BUTTON_DOWN) {
        playerZ -= PLAYER_SPEED;
    }

    // Keep player within bounds
    if (playerX < -WORLD_SIZE) playerX = -WORLD_SIZE;
    if (playerX > WORLD_SIZE) playerX = WORLD_SIZE;
    if (playerZ < -WORLD_SIZE) playerZ = -WORLD_SIZE;
    if (playerZ > WORLD_SIZE) playerZ = WORLD_SIZE;

    // Rotate player
    playerAngle = (playerAngle + 2) % 256;
}

static void updateItems() {
    itemAngle = (itemAngle + 3) % 256;

    for (int i = 0; i < NUM_ITEMS; i++) {
        if (!itemActive[i]) continue;

        float dx = itemX[i] - playerX;
        float dz = itemZ[i] - playerZ;
        float distSquared = dx * dx + dz * dz;

        if (distSquared < COLLECT_DISTANCE) {
            itemActive[i] = false;
            score += 100;

            // Play collection sound
            tone(
                600 | (900 << 16),  // sweep 600Hz -> 900Hz
                10,                 // sustain 10 frames
                50,                 // volume 50
                TONE_PULSE1         // pulse1 channel
            );
        }
    }

    // Respawn inactive items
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

static void drawFloor() {
    for (int x = -8; x <= 8; x += 2) {
        for (int z = -8; z <= 8; z += 2) {
            draw3dPoint(static_cast<float>(x), 0.0f, static_cast<float>(z), 1);
        }
    }
}

static void drawPlayer() {
    draw3dCube(
        playerX, 0.6f, playerZ,
        0, playerAngle, 0,
        0.5f,
        2  // Color (green)
    );
}

static void drawItems() {
    for (int i = 0; i < NUM_ITEMS; i++) {
        if (!itemActive[i]) continue;

        float phase = static_cast<float>(frameCount + static_cast<uint32_t>(i) * 30) * 0.1f;
        float floatY = 0.8f + sinf_approx(phase) * 0.3f;

        draw3dCube(
            itemX[i], floatY, itemZ[i],
            itemAngle, itemAngle * 2, 0,
            0.4f,
            3  // Color (orange)
        );
    }
}

static void drawUI() {
    flush3d();

    *DRAW_COLORS = 4;  // Orange
    text("SCORE:", 8, 8);

    char scoreBuf[16];
    intToStr(score, scoreBuf);
    text(scoreBuf, 64, 8);

    *DRAW_COLORS = 3;  // Green
    text("COLLECT THE CUBES!", 8, 220);
}

// ============================================================================
// WASM-4 Entry Points
// ============================================================================

extern "C" {

uint32_t getFamicomMode() {
    return 1;
}

void start() {
    // Set color palette
    PALETTE[0] = COLOR_BACKGROUND;
    PALETTE[1] = COLOR_GRID;
    PALETTE[2] = COLOR_PLAYER;
    PALETTE[3] = COLOR_ITEM;

    // Setup 3D camera
    draw3dSetPerspective(30.0f, 0.1f, 200.0f);
    draw3dSetCamera(
        0.0f, 26.0f, -20.0f,
        0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f
    );
    draw3dSetLight(1.0f, 0.0f, 0.5f);

    // Initialize items
    initItems();
}

void update() {
    frameCount++;

    // Update
    updatePlayer();
    updateItems();

    // Clear screen
    *DRAW_COLORS = 1;
    rect(0, 0, 256, 240);

    // Draw 3D
    drawFloor();
    drawItems();
    drawPlayer();

    // Draw UI
    drawUI();
}

}  // extern "C"
