/*
    gl3d_api.cpp - WebAssembly API exports for 3D rendering

    This file provides the interface between JavaScript and the ArduinoGL renderer.
    All exported functions are called from runtime.js.
*/

#include <emscripten.h>
#include "Arduino.h"
#include "ArduinoGL.h"
#include "Canvas.h"
#include "Obj3d.h"

// Global Obj3d instance for rendering
static Obj3d g_obj3d;
static bool g_initialized = false;

// Custom camera state
static bool g_custom_camera = false;
static float g_cam_eyeX, g_cam_eyeY, g_cam_eyeZ;
static float g_cam_centerX, g_cam_centerY, g_cam_centerZ;
static float g_cam_upX, g_cam_upY, g_cam_upZ;

extern "C" {

// ============================================================================
// Initialization and setup
// ============================================================================

EMSCRIPTEN_KEEPALIVE
void gl3d_init(void) {
    if (g_initialized) return;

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

    g_initialized = true;
}

EMSCRIPTEN_KEEPALIVE
void gl3d_set_perspective(float fov, float nearPlane, float farPlane) {
    if (!g_initialized) gl3d_init();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fov, (float)c.width() / (float)c.height(), nearPlane, farPlane);
    glMatrixMode(GL_MODELVIEW);
}

EMSCRIPTEN_KEEPALIVE
void gl3d_set_light(float x, float y, float z) {
    if (!g_initialized) gl3d_init();
    setLight(x, y, z);
}

EMSCRIPTEN_KEEPALIVE
void gl3d_set_camera(
    float eyeX, float eyeY, float eyeZ,
    float centerX, float centerY, float centerZ,
    float upX, float upY, float upZ
) {
    if (!g_initialized) gl3d_init();

    // Store custom camera parameters
    g_custom_camera = true;
    g_cam_eyeX = eyeX; g_cam_eyeY = eyeY; g_cam_eyeZ = eyeZ;
    g_cam_centerX = centerX; g_cam_centerY = centerY; g_cam_centerZ = centerZ;
    g_cam_upX = upX; g_cam_upY = upY; g_cam_upZ = upZ;

    // Apply immediately
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(eyeX, eyeY, eyeZ, centerX, centerY, centerZ, upX, upY, upZ);
    copyMatrix(LookAtMatrices, NULL);
}

// ============================================================================
// Frame management
// ============================================================================

EMSCRIPTEN_KEEPALIVE
void gl3d_begin_frame(void) {
    if (!g_initialized) gl3d_init();
    // Clear canvas for new frame
    c.clear();
}

EMSCRIPTEN_KEEPALIVE
uint8_t* gl3d_get_framebuffer(void) {
    return c.bitmap();
}

EMSCRIPTEN_KEEPALIVE
uint8_t* gl3d_get_zbuffer(void) {
    return c.zbuffer();
}

EMSCRIPTEN_KEEPALIVE
int gl3d_get_width(void) {
    return c.width();
}

EMSCRIPTEN_KEEPALIVE
int gl3d_get_height(void) {
    return c.height();
}

// ============================================================================
// Helper function to prepare camera before drawing
// ============================================================================

static void prepareForDraw() {
    if (!g_initialized) gl3d_init();

    glMatrixMode(GL_MODELVIEW);
    if (g_custom_camera) {
        glLoadIdentity();
        gluLookAt(g_cam_eyeX, g_cam_eyeY, g_cam_eyeZ,
                  g_cam_centerX, g_cam_centerY, g_cam_centerZ,
                  g_cam_upX, g_cam_upY, g_cam_upZ);
        copyMatrix(LookAtMatrices, NULL);
    } else {
        initLookAt(1);
    }
}

// ============================================================================
// 3D Drawing functions
// ============================================================================

EMSCRIPTEN_KEEPALIVE
void gl3d_draw_cube(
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

EMSCRIPTEN_KEEPALIVE
void gl3d_draw_point(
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

EMSCRIPTEN_KEEPALIVE
void gl3d_draw_model(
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

EMSCRIPTEN_KEEPALIVE
void gl3d_draw_sprite16(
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

EMSCRIPTEN_KEEPALIVE
void gl3d_draw_sprite8(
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

EMSCRIPTEN_KEEPALIVE
void gl3d_set_dither(int ditherAdd) {
    if (!g_initialized) gl3d_init();
    c.setDitherAdd(ditherAdd);
}

// ============================================================================
// Coordinate conversion
// ============================================================================

EMSCRIPTEN_KEEPALIVE
float gl3d_game_to_world_x(int gameX) {
    return 0.08f * (128 - gameX);
}

EMSCRIPTEN_KEEPALIVE
float gl3d_game_to_world_z(int gameY) {
    return 0.1f * (128 - gameY);
}

// ============================================================================
// Direct framebuffer manipulation (for syncing with WASM-4 FB)
// ============================================================================

EMSCRIPTEN_KEEPALIVE
void gl3d_copy_to_framebuffer(const uint8_t* src, int width, int height, int offsetX, int offsetY) {
    uint8_t* dst = c.bitmap();
    uint8_t* zbuff = c.zbuffer();

    // Clear Z buffer in the target area
    for (int y = 0; y < height; y++) {
        int fc_y = y + offsetY;
        memset(&zbuff[fc_y * CANVAS_WIDTH + offsetX], 0, width);
    }

    // Copy pixels (WASM-4 2bpp format to Canvas 8-bit format)
    for (int y = 0; y < height; y++) {
        int fc_y = y + offsetY;
        uint8_t* dstRow = &dst[fc_y * CANVAS_WIDTH + offsetX];
        int srcIdx = (y * width) >> 2;  // 4 pixels per byte

        for (int x = 0; x < width; x += 4) {
            uint8_t packed = src[srcIdx++];
            dstRow[x + 0] = (packed >> 0) & 0x03;
            dstRow[x + 1] = (packed >> 2) & 0x03;
            dstRow[x + 2] = (packed >> 4) & 0x03;
            dstRow[x + 3] = (packed >> 6) & 0x03;
        }
    }
}

EMSCRIPTEN_KEEPALIVE
void gl3d_copy_from_framebuffer(uint8_t* dst, int width, int height, int offsetX, int offsetY) {
    uint8_t* src = c.bitmap();

    // Copy pixels (Canvas 8-bit format to WASM-4 2bpp format)
    for (int y = 0; y < height; y++) {
        int fc_y = y + offsetY;
        uint8_t* srcRow = &src[fc_y * CANVAS_WIDTH + offsetX];
        int dstIdx = (y * width) >> 2;

        for (int x = 0; x < width; x += 4) {
            // Extract color bits only (mask off Z value bits 2-7)
            uint8_t p0 = srcRow[x + 0] & 0x03;
            uint8_t p1 = srcRow[x + 1] & 0x03;
            uint8_t p2 = srcRow[x + 2] & 0x03;
            uint8_t p3 = srcRow[x + 3] & 0x03;
            // Pack 4 pixels into 1 byte (LSB-first)
            dst[dstIdx++] = p0 | (p1 << 2) | (p2 << 4) | (p3 << 6);
        }
    }
}

} // extern "C"
