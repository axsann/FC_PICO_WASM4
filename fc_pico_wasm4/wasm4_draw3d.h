/*
    wasm4_draw3d.h - 3D Drawing API for WASM-4 using ArduinoGL

    Provides 3D rendering capabilities for WASM-4 games.
    Model data is stored in WASM memory and passed via pointers.

    Immediate Rendering Mode:
    - 3D objects are drawn immediately when draw functions are called
    - Allows flexible draw order: 2D background -> 3D objects -> 2D UI
    - First 3D draw automatically syncs WASM-4 framebuffer to Canvas
*/

#ifndef wasm4_draw3d_h
#define wasm4_draw3d_h

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize 3D rendering system
void w4_draw3d_init(void);

// Reset frame state (call once per frame before game update)
// Clears the "frame synced" flag so next 3D draw will sync the framebuffer
void w4_draw3d_begin(void);

// Check if any 3D drawing was done this frame
// Returns true if draw3d functions were called since last w4_draw3d_begin()
bool w4_draw3d_was_used(void);

// Flush 3D rendering to WASM-4 framebuffer
// Call this after 3D drawing to commit the result and allow 2D drawing on top
// Similar to OpenGL's glFlush() - commits pending 3D operations
void w4_draw3d_flush(void);

// Draw a 3D model (immediate rendering)
// modelData: pointer to float array (9 floats per triangle: 3 vertices * 3 coords)
// polygonCount: number of triangles
// colorData: pointer to color data (1 byte per triangle, or NULL for default color)
// x, y, z: world position (using game coordinate conversion)
// angleX, angleY, angleZ: rotation (0-255 maps to 0-360 degrees)
// scale: scale factor (1.0 = normal)
// color: default color (1-4)
void w4_draw3d_model(
    const float* modelData,
    int polygonCount,
    const uint8_t* colorData,
    float x, float y, float z,
    int angleX, int angleY, int angleZ,
    float scale,
    uint8_t color
);

// Draw a 3D cube (immediate rendering)
void w4_draw3d_cube(
    float x, float y, float z,
    int angleX, int angleY, int angleZ,
    float scale,
    uint8_t color
);

// Draw a 3D point (immediate rendering)
void w4_draw3d_point(
    float x, float y, float z,
    uint8_t color
);

// Convert game coordinates (0-255) to 3D world coordinates
// gameX, gameY: game coordinates
// outX, outZ: output 3D coordinates (y is always 0)
void w4_draw3d_conv_xy(int gameX, int gameY, float* outX, float* outZ);

// Set perspective projection (call before drawing)
// fov: field of view in degrees (default: 45)
// nearPlane: near clipping plane (default: 0.1)
// farPlane: far clipping plane (default: 100)
void w4_draw3d_set_perspective(float fov, float nearPlane, float farPlane);

// Set light direction (call before drawing)
// x, y, z: light direction vector (will be normalized)
void w4_draw3d_set_light(float x, float y, float z);

// Set camera position and orientation (call before drawing)
// eyeX, eyeY, eyeZ: camera position
// centerX, centerY, centerZ: look-at target
// upX, upY, upZ: up vector (typically 0, 1, 0)
void w4_draw3d_set_camera(
    float eyeX, float eyeY, float eyeZ,
    float centerX, float centerY, float centerZ,
    float upX, float upY, float upZ
);

// Draw a 16x16 sprite in 3D space (immediate rendering)
// chrNo: CHR number for top-left tile (16x16 uses 4 CHRs in 2x2 grid)
// sprData: pointer to CHR data (4096 bytes = 256 CHRs, 16 bytes each)
// x, y, z: world position
// color: sprite color (1-4)
void w4_draw3d_sprite16(
    uint8_t chrNo,
    const uint8_t* sprData,
    float x, float y, float z,
    uint8_t color
);

// Draw an 8x8 sprite in 3D space (immediate rendering)
// chrNo: CHR number
// sprData: pointer to CHR data
// x, y, z: world position
// color: sprite color (1-4)
void w4_draw3d_sprite8(
    uint8_t chrNo,
    const uint8_t* sprData,
    float x, float y, float z,
    uint8_t color
);

// Set dithering offset for 3D shading control
// ditherAdd: offset value (-15 to +15, negative=brighter, positive=darker)
void w4_draw3d_set_dither(int ditherAdd);

#ifdef __cplusplus
}
#endif

#endif // wasm4_draw3d_h
