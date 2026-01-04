/*
    ap_wasm4.cpp - WASM-4 screen handler for FC PICO
*/

#include "ap_wasm4.h"
#include "wasm4_config.h"
#include "wasm4_env.h"
#include "wasm4_glue.h"
#include "wasm4_draw3d.h"
#include "wasm4_save.h"
#include "wasm4_nsf.h"
#include "rp_system.h"
#include "Canvas.h"

ap_wasm4 ap_g_wasm4;

// FC key constants (from rp_system.h)
#define KEY_A 0x80
#define KEY_B 0x40
#define KEY_SEL 0x20
#define KEY_RUN 0x10
#define KEY_UP 0x08
#define KEY_DOWN 0x04
#define KEY_LEFT 0x02
#define KEY_RIGHT 0x01

// FC palette RGB values (2C02 from NESdev Wiki)
// Format: 0xRRGGBB
static const uint32_t FC_PALETTE[64] = {
    // $0x row: Dark colors
    0x626262,
    0x001C95,
    0x1904AC,
    0x42009D,
    0x61006B,
    0x6E0025,
    0x650500,
    0x491E00, // 0x00-0x07
    0x223700,
    0x004900,
    0x004F00,
    0x004816,
    0x00355E,
    0x000000,
    0x000000,
    0x000000, // 0x08-0x0F
    // $1x row: Medium colors
    0xABABAB,
    0x0C4EDB,
    0x3D2EFF,
    0x7115F3,
    0x9B0BB9,
    0xB01262,
    0xA92704,
    0x894600, // 0x10-0x17
    0x576600,
    0x237F00,
    0x008900,
    0x008332,
    0x006D90,
    0x000000,
    0x000000,
    0x000000, // 0x18-0x1F
    // $2x row: Light colors
    0xFFFFFF,
    0x57A5FF,
    0x8287FF,
    0xB46DFF,
    0xDF60FF,
    0xF863C6,
    0xF8746D,
    0xDE9020, // 0x20-0x27
    0xB3AE00,
    0x81C800,
    0x56D522,
    0x3DD36F,
    0x3EC1C8,
    0x4E4E4E,
    0x000000,
    0x000000, // 0x28-0x2F
    // $3x row: Pale colors
    0xFFFFFF,
    0xBEE0FF,
    0xCDD4FF,
    0xE0CAFF,
    0xF1C4FF,
    0xFCC4EF,
    0xFDCACD,
    0xF5D4AF, // 0x30-0x37
    0xE6DF9C,
    0xD3E99A,
    0xC2EFA8,
    0xB7EFC4,
    0xB6EAE5,
    0xB8B8B8,
    0x000000,
    0x000000, // 0x38-0x3F
};

// Set to 1 to enable palette debug mode (shows FC palette colors)
#define PALETTE_DEBUG_MODE 0

// Debug: print palette info on first frame (reset in init)
static bool g_palette_debug_printed = false;

// Palette cache: only recalculate when WASM-4 palette changes
static uint32_t g_cached_w4_palette[4] = {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF};
static uint8_t g_cached_fc_palette[4] = {0x0F, 0x0F, 0x0F, 0x0F};

// FC direct palette cache (for tracking changes)
static uint8_t g_cached_fc_direct[4] = {0xFF, 0xFF, 0xFF, 0xFF};
static uint8_t g_cached_fc_flag = 0xFF;

// ============================================================================
// FC Palette Direct API Implementation
// ============================================================================

void w4_setPaletteFC(uint8_t fc0, uint8_t fc1, uint8_t fc2, uint8_t fc3)
{
    w4_memory->fcPalette[0] = fc0 & 0x3F;  // Mask to valid 6-bit range
    w4_memory->fcPalette[1] = fc1 & 0x3F;
    w4_memory->fcPalette[2] = fc2 & 0x3F;
    w4_memory->fcPalette[3] = fc3 & 0x3F;
    w4_memory->fcPaletteFlag = 1;  // Enable FC direct mode
}

void w4_setPaletteRGB(void)
{
    w4_memory->fcPaletteFlag = 0;  // Disable FC direct mode, use RGB
}

void w4_resetPaletteCache(void)
{
    // Reset all palette caches to force update on next frame
    for (int i = 0; i < 4; i++) {
        g_cached_w4_palette[i] = 0xFFFFFFFF;
        g_cached_fc_palette[i] = 0x0F;
        g_cached_fc_direct[i] = 0xFF;
    }
    g_cached_fc_flag = 0xFF;
    g_palette_debug_printed = false;
}

void ap_wasm4::init()
{
    Serial.println("ap_wasm4::init() called");

    m_frame_count = 0;
    g_palette_debug_printed = false; // Reset debug flag

    // Initialize mouse emulation state
    m_mouse_x = W4_LCD_WIDTH / 2; // Center of screen
    m_mouse_y = W4_LCD_HEIGHT / 2;
    m_mouse_mode = false;
    m_prev_fc_key = 0;

    // Initialize player 2 emulation state
    m_player2_mode = false;
    // Reset palette cache
    for (int i = 0; i < 4; i++)
    {
        g_cached_w4_palette[i] = 0xFFFFFFFF;
    }

#if PALETTE_DEBUG_MODE
    Serial.println("=== PALETTE DEBUG MODE ===");
    // Clear FC frame buffer
    uint8_t *fc_fb = c.bitmap();
    memset(fc_fb, 0, CANVAS_WIDTH * CANVAS_HEIGHT);

    sys.clearAtrData();
    sys.forceAtrUpdate();
    sys.startDataMode();
#else
    // Initialize NSF driver (must be before runtime init so cart can use it)
    w4_nsfInit();

    // Initialize WASM-4 runtime
    // This calls wasm4_cart_init() which calls _start() if available
    // _start() should set the palette (for Zig) or global scope runs (for AS)
    w4_runtimeInit();

    // Read palette set by _start() or global scope
    updatePalette();

    // Initialize save system (auto-save to LittleFS)
    w4_saveInit();

    // Clear FC frame buffer
    uint8_t *fc_fb = c.bitmap();
    memset(fc_fb, 0, CANVAS_WIDTH * CANVAS_HEIGHT);

    sys.clearAtrData();
    sys.forceAtrUpdate();

    // Start data mode - required for FC PICO display
    sys.startDataMode();

    // Draw border around WASM-4 screen area (only in standard mode)
    // Famicom mode uses full screen, no border needed
    if (!g_famicom_mode)
    {
        drawBorder();
    }
#endif
    Serial.println("ap_wasm4::init() complete");
}

void ap_wasm4::main()
{
#if PALETTE_DEBUG_MODE
    // Palette debug mode: Show 4 FC palette colors at a time, 2 seconds each
    // 64 colors total, shown in 16 groups of 4

    // 60fps * 2sec = 120 frames per group
    const int FRAMES_PER_GROUP = 120;
    int group = (m_frame_count / FRAMES_PER_GROUP) % 16;
    int base_color = group * 4;

    // Update palette for this group
    uint8_t pal_data[0x20];
    memset(pal_data, 0x0F, 0x20);
    for (int i = 0; i < 4; i++)
    {
        pal_data[i] = base_color + i;
    }
    sys.setPalData(pal_data);
    sys.forcePalUpdate();

    // Draw 4 color bars on screen
    uint8_t *fc_fb = c.bitmap();
    int bar_width = 40;
    int bar_height = 120;
    int start_x = (CANVAS_WIDTH - bar_width * 4) / 2;
    int start_y = (CANVAS_HEIGHT - bar_height) / 2;

    for (int y = 0; y < CANVAS_HEIGHT; y++)
    {
        for (int x = 0; x < CANVAS_WIDTH; x++)
        {
            if (y >= start_y && y < start_y + bar_height &&
                x >= start_x && x < start_x + bar_width * 4)
            {
                int bar = (x - start_x) / bar_width;
                fc_fb[y * CANVAS_WIDTH + x] = bar;
            }
            else
            {
                fc_fb[y * CANVAS_WIDTH + x] = 0; // Background = color 0
            }
        }
    }

    // Print info at group change
    if (m_frame_count % FRAMES_PER_GROUP == 0)
    {
        Serial.printf("\n=== Palette Group %d: FC colors %02X %02X %02X %02X ===\n",
                      group, base_color, base_color + 1, base_color + 2, base_color + 3);
    }

    m_frame_count++;
    return;
#endif

    uint8_t fc_key = sys.getKeyNew();

    // Detect combos BEFORE updateMouse() updates m_prev_fc_key
    // SELECT+A = mouse mode toggle (handled in updateMouse)
    // SELECT+B = player 2 toggle (handled here)
    bool select_a_combo = (fc_key & KEY_SEL) &&
                          (fc_key & KEY_A) && !(m_prev_fc_key & KEY_A);
    bool select_b_combo = (fc_key & KEY_SEL) &&
                          (fc_key & KEY_B) && !(m_prev_fc_key & KEY_B);

    // Handle player 2 toggle (SELECT+B)
    if (select_b_combo)
    {
        m_player2_mode = !m_player2_mode;
        Serial.println(m_player2_mode ? "Player 2 mode ON" : "Player 2 mode OFF");
    }

    // Update mouse emulation (SELECT+A toggles mouse mode, D-pad/A/B control mouse)
    updateMouse(fc_key);

    // Convert FC controller input to WASM-4 gamepad format
    // Combos consume the related buttons only on the frame they trigger
    uint8_t w4_pad = 0;
    if (m_mouse_mode)
    {
        // Mouse mode: D-pad and A/B control mouse cursor/clicks
        // START and SELECT are still passed to game
        if (fc_key & KEY_RUN)
            w4_pad |= W4_BUTTON_START;
        if ((fc_key & KEY_SEL) && !select_a_combo && !select_b_combo)
            w4_pad |= W4_BUTTON_SELECT;
    }
    else
    {
        // Normal mode: pass all buttons to gamepad
        // Consume buttons involved in combos that triggered this frame
        if ((fc_key & KEY_A) && !select_a_combo)
            w4_pad |= W4_BUTTON_1; // A -> Button 1 (X)
        if ((fc_key & KEY_B) && !select_b_combo)
            w4_pad |= W4_BUTTON_2; // B -> Button 2 (Z)
        if (fc_key & KEY_UP)
            w4_pad |= W4_BUTTON_UP;
        if (fc_key & KEY_DOWN)
            w4_pad |= W4_BUTTON_DOWN;
        if (fc_key & KEY_LEFT)
            w4_pad |= W4_BUTTON_LEFT;
        if (fc_key & KEY_RIGHT)
            w4_pad |= W4_BUTTON_RIGHT;
        if (fc_key & KEY_RUN)
            w4_pad |= W4_BUTTON_START;
        if ((fc_key & KEY_SEL) && !select_a_combo && !select_b_combo)
            w4_pad |= W4_BUTTON_SELECT;
    }

    // Set gamepad state based on player mode
    if (m_player2_mode)
    {
        // Player 2 mode: input goes to gamepad[1]
        w4_runtimeSetGamepad(0, 0);      // Clear player 1
        w4_runtimeSetGamepad(1, w4_pad); // Set player 2
    }
    else
    {
        // Normal mode: input goes to gamepad[0]
        w4_runtimeSetGamepad(0, w4_pad); // Set player 1
        w4_runtimeSetGamepad(1, 0);      // Clear player 2
    }

    // Reset 3D drawing state for this frame
    w4_draw3d_begin();

    // Run one frame of WASM-4 (calls start() on first frame, then update())
    // 3D draw calls during update() will immediately render to Canvas
    w4_runtimeUpdate();

    // Update audio envelope and send APU commands to FC
    w4_toneUpdate();

    // Update NSF playback (runs 6502 play routine)
    w4_nsfUpdate();

    // Update auto-save system (saves to Flash if dirty after delay)
    w4_saveUpdate();

    // Process Serial commands for save management
    w4_saveProcessSerial();

    // Update palette
    updatePalette();

    // Render WASM-4 frame to FC frame buffer
    if (w4_draw3d_was_used())
    {
        // 3D was used: merge mode - only copy non-background pixels
        // This allows 2D UI (text) drawn after 3D to overlay properly
        mergeToFC();
    }
    else
    {
        // No 3D: full copy
        renderToFC();
    }

    // Draw mouse cursor on top if mouse is being used
    if (m_mouse_mode)
    {
        drawMouseCursor();
    }

    m_frame_count++;
}

// Convert RGB to CIE LAB color space for perceptually uniform distance
// Reference: https://en.wikipedia.org/wiki/CIELAB_color_space
static void rgbToLab(uint32_t rgb, float *L, float *a, float *b)
{
    // RGB to linear RGB (gamma correction)
    float r = ((rgb >> 16) & 0xFF) / 255.0f;
    float g = ((rgb >> 8) & 0xFF) / 255.0f;
    float bl = (rgb & 0xFF) / 255.0f;

    // sRGB to linear
    r = (r > 0.04045f) ? powf((r + 0.055f) / 1.055f, 2.4f) : r / 12.92f;
    g = (g > 0.04045f) ? powf((g + 0.055f) / 1.055f, 2.4f) : g / 12.92f;
    bl = (bl > 0.04045f) ? powf((bl + 0.055f) / 1.055f, 2.4f) : bl / 12.92f;

    // Linear RGB to XYZ (D65 illuminant)
    float x = r * 0.4124564f + g * 0.3575761f + bl * 0.1804375f;
    float y = r * 0.2126729f + g * 0.7151522f + bl * 0.0721750f;
    float z = r * 0.0193339f + g * 0.1191920f + bl * 0.9503041f;

    // XYZ to LAB (D65 reference white)
    x /= 0.95047f;
    y /= 1.00000f;
    z /= 1.08883f;

    x = (x > 0.008856f) ? powf(x, 1.0f / 3.0f) : (7.787f * x) + 16.0f / 116.0f;
    y = (y > 0.008856f) ? powf(y, 1.0f / 3.0f) : (7.787f * y) + 16.0f / 116.0f;
    z = (z > 0.008856f) ? powf(z, 1.0f / 3.0f) : (7.787f * z) + 16.0f / 116.0f;

    *L = (116.0f * y) - 16.0f;
    *a = 500.0f * (x - y);
    *b = 200.0f * (y - z);
}

// Precomputed LAB values for FC palette (initialized on first use)
static float FC_PALETTE_LAB[64][3]; // [L, a, b] for each color
static bool g_lab_initialized = false;

static void initFcPaletteLab()
{
    if (g_lab_initialized)
        return;
    for (int i = 0; i < 64; i++)
    {
        rgbToLab(FC_PALETTE[i], &FC_PALETTE_LAB[i][0],
                 &FC_PALETTE_LAB[i][1], &FC_PALETTE_LAB[i][2]);
    }
    g_lab_initialized = true;
}

// Chroma penalty: penalize when saturated input maps to pale FC colors (Row 3)
// This prevents vivid pinks/oranges from becoming washed-out pastels
#define CHROMA_PENALTY_FACTOR 5.0f // Penalty multiplier for chroma mismatch (higher = preserve saturation more)

// Luminance weight: prioritize matching brightness over hue/chroma
#define LUMINANCE_WEIGHT 2.0f

// Hue penalty: penalize when hue angle differs significantly
#define HUE_PENALTY_FACTOR 5.0f

// Simple LAB color distance with Row 3 penalty (using precomputed LAB values)
static uint32_t colorDistanceToFcLab(float L, float a, float b, int fcIdx)
{
    float dL = L - FC_PALETTE_LAB[fcIdx][0];
    float da = a - FC_PALETTE_LAB[fcIdx][1];
    float db = b - FC_PALETTE_LAB[fcIdx][2];

    // Simple Delta E (CIE76) - just LAB Euclidean distance
    float dist = dL * dL + da * da + db * db;

    // Prefer Row 2 (0x20-0x2C) - the bright saturated colors
    // Penalize Row 0 and Row 1 (dark colors)
    if (fcIdx < 0x20)
    {
        dist += 500.0f;
    }
    // Small penalty for Row 3 (pale colors) - still acceptable but prefer Row 2
    if (fcIdx >= 0x30 && fcIdx <= 0x3C)
    {
        dist += 200.0f;
    }

    return (uint32_t)(dist * 100.0f);
}

// Check if FC palette index is valid (skip invalid blacks)
static bool isValidFcIndex(int idx)
{
    if ((idx & 0x0F) >= 0x0D && idx != 0x0F)
        return false;
    if (FC_PALETTE[idx] == 0x000000 && idx != 0x0F)
        return false;
    return true;
}

// Find top N best FC colors for a given LAB color (precomputed)
#define TOP_CANDIDATES 15
static void findTopCandidatesLab(float L, float a, float b, uint8_t *candidates, uint32_t *distances)
{
    // Initialize with worst values
    for (int i = 0; i < TOP_CANDIDATES; i++)
    {
        candidates[i] = 0x0F;
        distances[i] = 0xFFFFFFFF;
    }

    // Search all valid FC palette entries
    for (int fc = 0; fc < 64; fc++)
    {
        if (!isValidFcIndex(fc))
            continue;

        uint32_t dist = colorDistanceToFcLab(L, a, b, fc);

        // Insert into sorted list if better than worst candidate
        if (dist < distances[TOP_CANDIDATES - 1])
        {
            // Find insertion point
            int pos = TOP_CANDIDATES - 1;
            while (pos > 0 && dist < distances[pos - 1])
            {
                distances[pos] = distances[pos - 1];
                candidates[pos] = candidates[pos - 1];
                pos--;
            }
            distances[pos] = dist;
            candidates[pos] = fc;
        }
    }
}

// Calculate distance between two FC palette colors (for separation check)
static uint32_t fcColorDistance(uint8_t fc1, uint8_t fc2)
{
    float dL = FC_PALETTE_LAB[fc1][0] - FC_PALETTE_LAB[fc2][0];
    float da = FC_PALETTE_LAB[fc1][1] - FC_PALETTE_LAB[fc2][1];
    float db = FC_PALETTE_LAB[fc1][2] - FC_PALETTE_LAB[fc2][2];
    return (uint32_t)((dL * dL + da * da + db * db) * 100.0f);
}

// Minimum separation threshold between any two chosen colors
// If colors are too similar, add a penalty
#define MIN_SEPARATION_THRESHOLD 0 // Disabled - was causing bad mappings
#define SEPARATION_PENALTY 0       // Disabled

// Luminance separation: penalize when two colors have similar brightness
// This prevents two FC colors from being too close in lightness
#define MIN_LUMINANCE_DIFF 15.0f // Minimum L* difference required
#define LUMINANCE_PENALTY 50000  // Penalty for similar brightness

// Optimal palette mapping using brute-force search over top candidates
static void findOptimalMapping(uint32_t colors[4], uint8_t result[4])
{
    // Ensure LAB values are initialized
    initFcPaletteLab();

    // Precompute LAB values for all 4 input colors (optimization: 4 calls instead of 256)
    float w4_lab[4][3];
    for (int i = 0; i < 4; i++)
    {
        rgbToLab(colors[i], &w4_lab[i][0], &w4_lab[i][1], &w4_lab[i][2]);
    }

    // Find top candidates for each WASM-4 color using precomputed LAB
    uint8_t candidates[4][TOP_CANDIDATES];
    uint32_t distances[4][TOP_CANDIDATES];

    for (int i = 0; i < 4; i++)
    {
        findTopCandidatesLab(w4_lab[i][0], w4_lab[i][1], w4_lab[i][2],
                             candidates[i], distances[i]);
    }

    // Try all combinations of candidates (avoiding duplicates)
    uint32_t best_total_dist = 0xFFFFFFFF;
    uint8_t best_assignment[4] = {0x0F, 0x0F, 0x0F, 0x0F};

    for (int c0 = 0; c0 < TOP_CANDIDATES; c0++)
    {
        uint8_t fc0 = candidates[0][c0];
        uint32_t d0 = distances[0][c0];

        for (int c1 = 0; c1 < TOP_CANDIDATES; c1++)
        {
            uint8_t fc1 = candidates[1][c1];
            if (fc1 == fc0)
                continue; // No duplicates
            uint32_t d1 = distances[1][c1];

            for (int c2 = 0; c2 < TOP_CANDIDATES; c2++)
            {
                uint8_t fc2 = candidates[2][c2];
                if (fc2 == fc0 || fc2 == fc1)
                    continue;
                uint32_t d2 = distances[2][c2];

                for (int c3 = 0; c3 < TOP_CANDIDATES; c3++)
                {
                    uint8_t fc3 = candidates[3][c3];
                    if (fc3 == fc0 || fc3 == fc1 || fc3 == fc2)
                        continue;
                    uint32_t d3 = distances[3][c3];

                    uint32_t total = d0 + d1 + d2 + d3;

                    // Add penalty for colors that are too similar to each other
                    uint8_t fcs[4] = {fc0, fc1, fc2, fc3};
                    for (int i = 0; i < 4; i++)
                    {
                        for (int j = i + 1; j < 4; j++)
                        {
                            uint32_t sep = fcColorDistance(fcs[i], fcs[j]);
                            if (sep < MIN_SEPARATION_THRESHOLD)
                            {
                                total += SEPARATION_PENALTY;
                            }
                            // Also check luminance separation
                            float L_i = FC_PALETTE_LAB[fcs[i]][0];
                            float L_j = FC_PALETTE_LAB[fcs[j]][0];
                            float L_diff = (L_i > L_j) ? (L_i - L_j) : (L_j - L_i);
                            if (L_diff < MIN_LUMINANCE_DIFF)
                            {
                                total += LUMINANCE_PENALTY;
                            }
                        }
                    }

                    if (total < best_total_dist)
                    {
                        best_total_dist = total;
                        best_assignment[0] = fc0;
                        best_assignment[1] = fc1;
                        best_assignment[2] = fc2;
                        best_assignment[3] = fc3;
                    }
                }
            }
        }
    }

    // Copy result
    for (int i = 0; i < 4; i++)
    {
        result[i] = best_assignment[i];
    }
}

// Set to 1 to use simple fixed palette (for debugging)
#define USE_SIMPLE_PALETTE 0

void ap_wasm4::updatePalette()
{
    uint8_t pal_data[0x20];
    memset(pal_data, 0x0F, 0x20);

#if USE_SIMPLE_PALETTE
    // Simple fixed palette for debugging (skip heavy LAB calculations)
    // GB-style grayscale: white, light gray, dark gray, black
    pal_data[0] = 0x30; // White
    pal_data[1] = 0x10; // Light gray
    pal_data[2] = 0x00; // Dark gray
    pal_data[3] = 0x0F; // Black

    sys.setPalData(pal_data);
    sys.forcePalUpdate();
    return;
#endif

    // Check if FC direct palette mode is enabled
    if (w4_memory->fcPaletteFlag)
    {
        // FC Direct Mode: use fcPalette indices directly (no RGB conversion)
        bool fc_changed = (g_cached_fc_flag != w4_memory->fcPaletteFlag);
        for (int i = 0; i < 4; i++)
        {
            if (g_cached_fc_direct[i] != w4_memory->fcPalette[i])
            {
                fc_changed = true;
            }
        }

        if (!fc_changed)
        {
            return; // No change, skip update
        }

        // Update cache
        g_cached_fc_flag = w4_memory->fcPaletteFlag;
        for (int i = 0; i < 4; i++)
        {
            g_cached_fc_direct[i] = w4_memory->fcPalette[i];
        }

        // Debug output
        Serial.println("=== FC Direct Palette ===");
        for (int i = 0; i < 4; i++)
        {
            uint8_t fc_idx = w4_memory->fcPalette[i] & 0x3F;
            Serial.printf("FC[%d]: 0x%02X (#%06X)\n", i, fc_idx, FC_PALETTE[fc_idx]);
            pal_data[i] = fc_idx;
        }

        // Set background color mirrors
        pal_data[0x04] = pal_data[0];
        pal_data[0x08] = pal_data[0];
        pal_data[0x0C] = pal_data[0];
        pal_data[0x10] = pal_data[0];
        pal_data[0x14] = pal_data[0];
        pal_data[0x18] = pal_data[0];
        pal_data[0x1C] = pal_data[0];

        sys.setPalData(pal_data);
        sys.forcePalUpdate();
        return;
    }

    // RGB Mode: convert WASM-4 RGB palette to FC palette indices
    // Reset FC direct cache flag when switching back to RGB mode
    if (g_cached_fc_flag != 0)
    {
        g_cached_fc_flag = 0;
    }

    // Get WASM-4 palette colors
    uint32_t colors[4];
    bool palette_changed = false;
    for (int i = 0; i < 4; i++)
    {
        colors[i] = w4_memory->palette[i];
        if (colors[i] != g_cached_w4_palette[i])
        {
            palette_changed = true;
        }
    }

    // Use cached result if palette hasn't changed
    uint8_t fc_idx[4];
    if (!palette_changed)
    {
        for (int i = 0; i < 4; i++)
        {
            fc_idx[i] = g_cached_fc_palette[i];
        }
    }
    else
    {
        // Find optimal mapping using brute-force over top candidates
        findOptimalMapping(colors, fc_idx);
        // Update cache
        for (int i = 0; i < 4; i++)
        {
            g_cached_w4_palette[i] = colors[i];
            g_cached_fc_palette[i] = fc_idx[i];
        }
    }

    // Only send palette to FC when it has changed
    if (!palette_changed)
    {
        return;
    }

    // Debug output when palette changes
    if (!g_palette_debug_printed || palette_changed)
    {
        g_palette_debug_printed = true;
        Serial.println("=== Palette Mapping (RGB Mode) ===");
        for (int i = 0; i < 4; i++)
        {
            float inL, inA, inB;
            rgbToLab(colors[i], &inL, &inA, &inB);
            float inC = sqrtf(inA * inA + inB * inB);
            float fcL = FC_PALETTE_LAB[fc_idx[i]][0];
            float fcA = FC_PALETTE_LAB[fc_idx[i]][1];
            float fcB = FC_PALETTE_LAB[fc_idx[i]][2];
            float fcC = sqrtf(fcA * fcA + fcB * fcB);
            Serial.printf("W4[%d]: #%06X (L=%.0f,C=%.0f) -> FC[0x%02X] (#%06X) L=%.0f,C=%.0f\n",
                          i, colors[i], inL, inC, fc_idx[i], FC_PALETTE[fc_idx[i]], fcL, fcC);
        }
        // Print separation distances and luminance diff
        Serial.println("Separation (dist, L-diff):");
        for (int i = 0; i < 4; i++)
        {
            for (int j = i + 1; j < 4; j++)
            {
                uint32_t sep = fcColorDistance(fc_idx[i], fc_idx[j]);
                float L_diff = FC_PALETTE_LAB[fc_idx[i]][0] - FC_PALETTE_LAB[fc_idx[j]][0];
                if (L_diff < 0)
                    L_diff = -L_diff;
                Serial.printf("  FC[%d]-FC[%d]: %u, dL=%.1f\n", i, j, sep, L_diff);
            }
        }
    }

    // Set the palette (first 4 colors)
    for (int i = 0; i < 4; i++)
    {
        pal_data[i] = fc_idx[i];
    }

    // Set background color mirrors (FC palette mirrors at every 4th address)
    // This ensures background/transparent color is consistent across all palettes
    pal_data[0x04] = fc_idx[0];
    pal_data[0x08] = fc_idx[0];
    pal_data[0x0C] = fc_idx[0];
    pal_data[0x10] = fc_idx[0];
    pal_data[0x14] = fc_idx[0];
    pal_data[0x18] = fc_idx[0];
    pal_data[0x1C] = fc_idx[0];

    sys.setPalData(pal_data);
    sys.forcePalUpdate();
}

void ap_wasm4::renderToFC()
{
    uint8_t *w4_fb = w4_getFramebuffer();
    uint8_t *fc_fb = c.bitmap();

    // Get current mode dimensions
    const int width = W4_LCD_WIDTH;
    const int height = W4_LCD_HEIGHT;
    const int offsetX = W4_OFFSET_X;
    const int offsetY = W4_OFFSET_Y;

    // Optimized: process 4 pixels at a time (1 byte = 4 pixels in 2bpp)
    for (int y = 0; y < height; y++)
    {
        int fc_y = y + offsetY;
        uint8_t *dst = &fc_fb[fc_y * CANVAS_WIDTH + offsetX];
        int srcIdx = (y * width) >> 2;

        for (int x = 0; x < width; x += 4)
        {
            uint8_t packed = w4_fb[srcIdx++];
            // Unpack 4 pixels from 1 byte (LSB-first)
            dst[x + 0] = (packed >> 0) & 0x03;
            dst[x + 1] = (packed >> 2) & 0x03;
            dst[x + 2] = (packed >> 4) & 0x03;
            dst[x + 3] = (packed >> 6) & 0x03;
        }
    }
}

void ap_wasm4::mergeToFC()
{
    uint8_t *w4_fb = w4_getFramebuffer();
    uint8_t *fc_fb = c.bitmap();

    // Get current mode dimensions
    const int width = W4_LCD_WIDTH;
    const int height = W4_LCD_HEIGHT;
    const int offsetX = W4_OFFSET_X;
    const int offsetY = W4_OFFSET_Y;

    // Merge mode: only copy non-background (non-zero) pixels
    // This allows 2D content (text) to overlay 3D rendered content
    for (int y = 0; y < height; y++)
    {
        int fc_y = y + offsetY;
        uint8_t *dst = &fc_fb[fc_y * CANVAS_WIDTH + offsetX];
        int srcIdx = (y * width) >> 2;

        for (int x = 0; x < width; x += 4)
        {
            uint8_t packed = w4_fb[srcIdx++];
            // Unpack and merge each pixel (only copy if non-zero)
            uint8_t p0 = (packed >> 0) & 0x03;
            uint8_t p1 = (packed >> 2) & 0x03;
            uint8_t p2 = (packed >> 4) & 0x03;
            uint8_t p3 = (packed >> 6) & 0x03;

            if (p0)
                dst[x + 0] = p0;
            if (p1)
                dst[x + 1] = p1;
            if (p2)
                dst[x + 2] = p2;
            if (p3)
                dst[x + 3] = p3;
        }
    }
}

void ap_wasm4::drawBorder()
{
    uint8_t *fc_fb = c.bitmap();

    // Top border
    for (int y = 0; y < W4_OFFSET_Y; y++)
    {
        memset(&fc_fb[y * CANVAS_WIDTH], 0, CANVAS_WIDTH);
    }

    // Bottom border
    for (int y = W4_OFFSET_Y + W4_LCD_HEIGHT; y < CANVAS_HEIGHT; y++)
    {
        memset(&fc_fb[y * CANVAS_WIDTH], 0, CANVAS_WIDTH);
    }

    // Left and right borders
    for (int y = W4_OFFSET_Y; y < W4_OFFSET_Y + W4_LCD_HEIGHT; y++)
    {
        memset(&fc_fb[y * CANVAS_WIDTH], 0, W4_OFFSET_X);
        memset(&fc_fb[y * CANVAS_WIDTH + W4_OFFSET_X + W4_LCD_WIDTH], 0,
               CANVAS_WIDTH - W4_OFFSET_X - W4_LCD_WIDTH);
    }

    // Frame around WASM-4 screen (1 pixel border)
    // Use color 2 (light gray) for the frame
    for (int x = W4_OFFSET_X - 1; x <= W4_OFFSET_X + W4_LCD_WIDTH; x++)
    {
        if (x >= 0 && x < CANVAS_WIDTH)
        {
            if (W4_OFFSET_Y - 1 >= 0)
            {
                fc_fb[(W4_OFFSET_Y - 1) * CANVAS_WIDTH + x] = 2;
            }
            if (W4_OFFSET_Y + W4_LCD_HEIGHT < CANVAS_HEIGHT)
            {
                fc_fb[(W4_OFFSET_Y + W4_LCD_HEIGHT) * CANVAS_WIDTH + x] = 2;
            }
        }
    }
    for (int y = W4_OFFSET_Y - 1; y <= W4_OFFSET_Y + W4_LCD_HEIGHT; y++)
    {
        if (y >= 0 && y < CANVAS_HEIGHT)
        {
            if (W4_OFFSET_X - 1 >= 0)
            {
                fc_fb[y * CANVAS_WIDTH + W4_OFFSET_X - 1] = 2;
            }
            if (W4_OFFSET_X + W4_LCD_WIDTH < CANVAS_WIDTH)
            {
                fc_fb[y * CANVAS_WIDTH + W4_OFFSET_X + W4_LCD_WIDTH] = 2;
            }
        }
    }
}

// Mouse cursor speed (pixels per frame)
#define MOUSE_SPEED 2

// WASM-4 mouse button constants
#define W4_MOUSE_LEFT 1
#define W4_MOUSE_RIGHT 2
#define W4_MOUSE_MIDDLE 4

void ap_wasm4::updateMouse(uint8_t fc_key)
{
    // Detect SELECT+A combo (A rising edge while SELECT held) to toggle mouse mode
    bool select_a_combo = (fc_key & KEY_SEL) &&
                          (fc_key & KEY_A) && !(m_prev_fc_key & KEY_A);
    if (select_a_combo)
    {
        m_mouse_mode = !m_mouse_mode;
        if (m_mouse_mode)
        {
            Serial.println("Mouse mode ON");
        }
        else
        {
            Serial.println("Mouse mode OFF");
        }
    }

    // Save key state for next frame's edge detection
    m_prev_fc_key = fc_key;

    if (!m_mouse_mode)
    {
        // Not in mouse mode - clear mouse state
        w4_memory->mouseButtons = 0;
        return;
    }

    // Get screen dimensions
    int width = W4_LCD_WIDTH;
    int height = W4_LCD_HEIGHT;

    // Move mouse cursor with D-pad
    if (fc_key & KEY_UP)
        m_mouse_y -= MOUSE_SPEED;
    if (fc_key & KEY_DOWN)
        m_mouse_y += MOUSE_SPEED;
    if (fc_key & KEY_LEFT)
        m_mouse_x -= MOUSE_SPEED;
    if (fc_key & KEY_RIGHT)
        m_mouse_x += MOUSE_SPEED;

    // Clamp to screen bounds
    if (m_mouse_x < 0)
        m_mouse_x = 0;
    if (m_mouse_y < 0)
        m_mouse_y = 0;
    if (m_mouse_x >= width)
        m_mouse_x = width - 1;
    if (m_mouse_y >= height)
        m_mouse_y = height - 1;

    // Update WASM-4 mouse coordinates
    w4_memory->mouseX = m_mouse_x;
    w4_memory->mouseY = m_mouse_y;

    // Update mouse buttons (A = left click, B = right click)
    uint8_t buttons = 0;
    if (fc_key & KEY_A)
        buttons |= W4_MOUSE_LEFT;
    if (fc_key & KEY_B)
        buttons |= W4_MOUSE_RIGHT;
    w4_memory->mouseButtons = buttons;
}

// Mouse cursor bitmap (8x8, arrow pointer)
// 1 = outline (color 0 = dark), 2 = fill (color 3 = light)
static const uint8_t MOUSE_CURSOR[8][8] = {
    {2, 0, 0, 0, 0, 0, 0, 0},
    {2, 2, 0, 0, 0, 0, 0, 0},
    {2, 3, 2, 0, 0, 0, 0, 0},
    {2, 3, 3, 2, 0, 0, 0, 0},
    {2, 3, 3, 3, 2, 0, 0, 0},
    {2, 3, 3, 3, 3, 2, 0, 0},
    {2, 3, 3, 2, 2, 0, 0, 0},
    {2, 2, 0, 2, 2, 0, 0, 0},
};

void ap_wasm4::drawMouseCursor()
{
    uint8_t *fc_fb = c.bitmap();

    int offsetX = W4_OFFSET_X;
    int offsetY = W4_OFFSET_Y;

    // Draw cursor at mouse position
    for (int cy = 0; cy < 8; cy++)
    {
        int screen_y = m_mouse_y + cy + offsetY;
        if (screen_y < 0 || screen_y >= CANVAS_HEIGHT)
            continue;

        for (int cx = 0; cx < 8; cx++)
        {
            int screen_x = m_mouse_x + cx + offsetX;
            if (screen_x < 0 || screen_x >= CANVAS_WIDTH)
                continue;

            uint8_t pixel = MOUSE_CURSOR[cy][cx];
            if (pixel != 0)
            {
                fc_fb[screen_y * CANVAS_WIDTH + screen_x] = pixel;
            }
        }
    }
}
