/*
    wasm4_draw3d.cpp - 3D Drawing API for WASM-4 using ArduinoGL

    Integrates ArduinoGL with WASM-4 runtime for 3D rendering.

    Immediate rendering mode: 3D objects are drawn immediately when
    draw3d/draw3dCube functions are called, allowing flexible draw order
    (e.g., 2D background -> 3D objects -> 2D UI text).
*/

#include "wasm4_draw3d.h"
#include "wasm4_config.h"

#if WASM4_USE_WASM2C

#include "Arduino.h"
#include "ArduinoGL.h"
#include "Canvas.h"
#include "Obj3d.h"
#include "wasm4_glue.h"
#include "wasm4_env.h"

// Global canvas from Canvas.cpp
extern Canvas c;

// Local Obj3d instance for rendering
static Obj3d g_obj3d;
static bool g_draw3d_initialized = false;

// Frame sync tracking
static bool g_frame_synced = false;  // Has WASM-4 FB been synced to Canvas this frame?
static bool g_draw3d_used = false;   // Was any 3D drawing done this frame?

// Custom camera state
static bool g_custom_camera = false;
static float g_cam_eyeX, g_cam_eyeY, g_cam_eyeZ;
static float g_cam_centerX, g_cam_centerY, g_cam_centerZ;
static float g_cam_upX, g_cam_upY, g_cam_upZ;

// ============================================================================
// Internal: Sync WASM-4 framebuffer to Canvas
// ============================================================================

static void syncFramebufferToCanvas() {
    if (g_frame_synced) return;

    uint8_t* w4_fb = w4_getFramebuffer();
    uint8_t* fc_fb = c.bitmap();

    const int width = W4_LCD_WIDTH;
    const int height = W4_LCD_HEIGHT;
    const int offsetX = W4_OFFSET_X;
    const int offsetY = W4_OFFSET_Y;

    // Clear Z buffer for the WASM-4 screen area
    // Z buffer is stored in the second half of frame_buff
    uint8_t* zbuff = fc_fb + FRAME_BUF_SIZE;
    for (int y = 0; y < height; y++) {
        int fc_y = y + offsetY;
        memset(&zbuff[fc_y * CANVAS_WIDTH + offsetX], 0, width);
    }

    // Copy WASM-4 framebuffer to Canvas (same as renderToFC)
    for (int y = 0; y < height; y++) {
        int fc_y = y + offsetY;
        uint8_t* dst = &fc_fb[fc_y * CANVAS_WIDTH + offsetX];
        int srcIdx = (y * width) >> 2;

        for (int x = 0; x < width; x += 4) {
            uint8_t packed = w4_fb[srcIdx++];
            dst[x + 0] = (packed >> 0) & 0x03;
            dst[x + 1] = (packed >> 2) & 0x03;
            dst[x + 2] = (packed >> 4) & 0x03;
            dst[x + 3] = (packed >> 6) & 0x03;
        }
    }

    g_frame_synced = true;
}

// ============================================================================
// Initialization
// ============================================================================

void w4_draw3d_init(void) {
    if (g_draw3d_initialized) return;

    // Setup ArduinoGL canvas
    glUseCanvas(&c);

    // Setup default projection matrix
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, (float)c.width() / (float)c.height(), 0.1f, 100.0f);

    // Setup default light
    setLight(0.5f, -1.0f, -0.5f);

    // Initialize modelview with game camera
    glMatrixMode(GL_MODELVIEW);
    initLookAt(1);  // mode 1: game camera

    g_draw3d_initialized = true;
    g_frame_synced = false;
    g_draw3d_used = false;
}

void w4_draw3d_set_perspective(float fov, float nearPlane, float farPlane) {
    if (!g_draw3d_initialized) {
        w4_draw3d_init();
    }
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fov, (float)c.width() / (float)c.height(), nearPlane, farPlane);
    glMatrixMode(GL_MODELVIEW);
}

void w4_draw3d_set_light(float x, float y, float z) {
    if (!g_draw3d_initialized) {
        w4_draw3d_init();
    }
    setLight(x, y, z);
}

void w4_draw3d_set_camera(
    float eyeX, float eyeY, float eyeZ,
    float centerX, float centerY, float centerZ,
    float upX, float upY, float upZ
) {
    if (!g_draw3d_initialized) {
        w4_draw3d_init();
    }
    // Store custom camera parameters
    g_custom_camera = true;
    g_cam_eyeX = eyeX; g_cam_eyeY = eyeY; g_cam_eyeZ = eyeZ;
    g_cam_centerX = centerX; g_cam_centerY = centerY; g_cam_centerZ = centerZ;
    g_cam_upX = upX; g_cam_upY = upY; g_cam_upZ = upZ;

    // Apply immediately and update LookAtMatrices for Obj3d::draw()
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(eyeX, eyeY, eyeZ, centerX, centerY, centerZ, upX, upY, upZ);
    copyMatrix(LookAtMatrices, NULL);  // Save for reloadLookAt()
}

void w4_draw3d_begin(void) {
    // Ensure initialized
    if (!g_draw3d_initialized) {
        w4_draw3d_init();
    }

    // Reset frame tracking flags for new frame
    g_frame_synced = false;
    g_draw3d_used = false;
}

bool w4_draw3d_was_used(void) {
    return g_draw3d_used;
}

// ============================================================================
// Flush 3D: Commit 3D rendering to WASM-4 framebuffer
// ============================================================================

void w4_draw3d_flush(void) {
    if (!g_draw3d_used) return;  // No 3D drawing, nothing to flush

    uint8_t* w4_fb = w4_getFramebuffer();
    uint8_t* fc_fb = c.bitmap();

    const int width = W4_LCD_WIDTH;
    const int height = W4_LCD_HEIGHT;
    const int offsetX = W4_OFFSET_X;
    const int offsetY = W4_OFFSET_Y;

    // Copy Canvas back to WASM-4 framebuffer (pack 4 pixels into 1 byte)
    for (int y = 0; y < height; y++) {
        int fc_y = y + offsetY;
        uint8_t* src = &fc_fb[fc_y * CANVAS_WIDTH + offsetX];
        int dstIdx = (y * width) >> 2;

        for (int x = 0; x < width; x += 4) {
            // Extract color bits only (mask off Z value bits 2-7)
            uint8_t p0 = src[x + 0] & 0x03;
            uint8_t p1 = src[x + 1] & 0x03;
            uint8_t p2 = src[x + 2] & 0x03;
            uint8_t p3 = src[x + 3] & 0x03;
            // Pack 4 pixels into 1 byte (LSB-first)
            w4_fb[dstIdx++] = p0 | (p1 << 2) | (p2 << 4) | (p3 << 6);
        }
    }

    // Reset sync flag so next 3D draw will re-sync from WASM-4 FB
    g_frame_synced = false;
}

// ============================================================================
// Coordinate Conversion
// ============================================================================

void w4_draw3d_conv_xy(int gameX, int gameY, float* outX, float* outZ) {
    *outX = 0.08f * (128 - gameX);
    *outZ = 0.1f * (128 - gameY);
}

// ============================================================================
// Immediate Drawing Functions
// ============================================================================

// Helper: prepare for 3D drawing (sync FB and setup camera)
static void prepareForDraw() {
    if (!g_draw3d_initialized) {
        w4_draw3d_init();
    }

    // Sync WASM-4 framebuffer to Canvas before first 3D draw
    syncFramebufferToCanvas();

    // Reload camera matrix (in case it was modified)
    // Note: Obj3d::draw() calls reloadLookAt() which uses LookAtMatrices,
    // so we need to ensure LookAtMatrices is up to date
    glMatrixMode(GL_MODELVIEW);
    if (g_custom_camera) {
        glLoadIdentity();
        gluLookAt(g_cam_eyeX, g_cam_eyeY, g_cam_eyeZ,
                  g_cam_centerX, g_cam_centerY, g_cam_centerZ,
                  g_cam_upX, g_cam_upY, g_cam_upZ);
        copyMatrix(LookAtMatrices, NULL);  // Update for reloadLookAt()
    } else {
        initLookAt(1);  // Default game camera (also updates LookAtMatrices)
    }

    g_draw3d_used = true;
}

void w4_draw3d_model(
    const float* modelData,
    int polygonCount,
    const uint8_t* colorData,
    float x, float y, float z,
    int angleX, int angleY, int angleZ,
    float scale,
    uint8_t color
) {
    prepareForDraw();

    g_obj3d.init();
    g_obj3d.m_x = x;
    g_obj3d.m_y = y;
    g_obj3d.m_z = z;
    g_obj3d.m_angle_x = (uint8_t)angleX;
    g_obj3d.m_angle_y = (uint8_t)angleY;
    g_obj3d.m_angle_z = (uint8_t)angleZ;
    g_obj3d.m_scale = scale;
    g_obj3d.m_color = color;
    g_obj3d.setModelData(modelData, polygonCount, colorData);
    g_obj3d.draw();
}

void w4_draw3d_cube(
    float x, float y, float z,
    int angleX, int angleY, int angleZ,
    float scale,
    uint8_t color
) {
    prepareForDraw();

    g_obj3d.init();
    g_obj3d.m_x = x;
    g_obj3d.m_y = y;
    g_obj3d.m_z = z;
    g_obj3d.m_angle_x = (uint8_t)angleX;
    g_obj3d.m_angle_y = (uint8_t)angleY;
    g_obj3d.m_angle_z = (uint8_t)angleZ;
    g_obj3d.m_scale = scale;
    g_obj3d.m_color = color;
    g_obj3d.m_mode = OMD_CUBE;
    g_obj3d.draw();
}

void w4_draw3d_point(
    float x, float y, float z,
    uint8_t color
) {
    prepareForDraw();

    g_obj3d.init();
    g_obj3d.m_x = x;
    g_obj3d.m_y = y;
    g_obj3d.m_z = z;
    g_obj3d.m_color = color;
    g_obj3d.m_mode = OMD_PSET;
    g_obj3d.draw();
}

void w4_draw3d_sprite16(
    uint8_t chrNo,
    const uint8_t* sprData,
    float x, float y, float z,
    uint8_t color
) {
    prepareForDraw();

    // Set sprite data in Canvas
    c.pSprData = sprData;
    c.SprChr = chrNo;
    c.setDefCol(color);

    g_obj3d.init();
    g_obj3d.m_x = x;
    g_obj3d.m_y = y;
    g_obj3d.m_z = z;
    g_obj3d.m_chrNo = chrNo;
    g_obj3d.m_color = color;
    g_obj3d.m_mode = OMD_SPR16;
    g_obj3d.draw();
}

void w4_draw3d_sprite8(
    uint8_t chrNo,
    const uint8_t* sprData,
    float x, float y, float z,
    uint8_t color
) {
    prepareForDraw();

    // Set sprite data in Canvas
    c.pSprData = sprData;
    c.SprChr = chrNo;
    c.setDefCol(color);

    g_obj3d.init();
    g_obj3d.m_x = x;
    g_obj3d.m_y = y;
    g_obj3d.m_z = z;
    g_obj3d.m_chrNo = chrNo;
    g_obj3d.m_color = color;
    g_obj3d.m_mode = OMD_SPR8;
    g_obj3d.draw();
}

void w4_draw3d_set_dither(int ditherAdd) {
    if (!g_draw3d_initialized) {
        w4_draw3d_init();
    }
    c.setDitherAdd(ditherAdd);
}

#else
// Stub implementations when not using wasm2c

void w4_draw3d_init(void) {}
void w4_draw3d_begin(void) {}
bool w4_draw3d_was_used(void) { return false; }
void w4_draw3d_flush(void) {}
void w4_draw3d_model(const float*, int, const uint8_t*, float, float, float, int, int, int, float, uint8_t) {}
void w4_draw3d_cube(float, float, float, int, int, int, float, uint8_t) {}
void w4_draw3d_point(float, float, float, uint8_t) {}
void w4_draw3d_conv_xy(int, int, float*, float*) {}
void w4_draw3d_set_perspective(float, float, float) {}
void w4_draw3d_set_light(float, float, float) {}
void w4_draw3d_set_camera(float, float, float, float, float, float, float, float, float) {}
void w4_draw3d_sprite16(uint8_t, const uint8_t*, float, float, float, uint8_t) {}
void w4_draw3d_sprite8(uint8_t, const uint8_t*, float, float, float, uint8_t) {}
void w4_draw3d_set_dither(int) {}

#endif // WASM4_USE_WASM2C
