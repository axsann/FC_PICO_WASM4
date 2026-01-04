/*
 * wasm4_glue.cpp - Glue code connecting wasm2c output to WASM-4 runtime
 *
 * This file is only compiled when WASM4_USE_WASM2C is enabled.
 * It provides the env.* function implementations that wasm2c expects.
 *
 * wasm2c 1.0.34+ uses instance-based API with w2c_env and w2c_cart structs.
 */

#include "wasm4_config.h"

#if WASM4_USE_WASM2C

#include "Arduino.h"
#include "wasm-rt.h"
#include "wasm4_env.h"
#include "wasm4_glue.h"
#include "wasm4_draw3d.h"
#include "wasm4_nsf.h"
#include "cart.h"
#include "rp_debug.h"  // for WDT_update()

// ============================================================================
// Global instances
// ============================================================================

static w2c_env g_env;
static w2c_cart g_cart;
static bool g_initialized = false;

// Memory buffer (defined in wasm4_runtime.cpp)
extern uint8_t wasm4_memory_buffer[W4_MEMORY_SIZE];

// ============================================================================
// env.* Function Implementations (wasm2c instance-based API)
// ============================================================================

extern "C" {

// Famicom mode flag (auto-detected from cart)
// 0 = standard WASM-4 (160x160), 1 = Famicom mode (256x240)
int g_famicom_mode = 0;

// ============================================================================
// Memory accessor (required by wasm2c)
// ============================================================================

wasm_rt_memory_t* w2c_env_memory(struct w2c_env* env) {
    return &env->memory;
}

// ============================================================================
// env.* Function Implementations (wasm2c instance-based API)
// ============================================================================

// env.blit(spritePtr, x, y, width, height, flags)
void w2c_env_blit(struct w2c_env* env, u32 spritePtr, u32 x, u32 y,
                  u32 width, u32 height, u32 flags) {
    extern int g_frame_blit_count;
    g_frame_blit_count++;
    WDT_update();  // Feed watchdog during heavy processing
    const uint8_t* sprite = &env->memory.data[spritePtr];
    w4_blit(sprite, (int32_t)x, (int32_t)y, width, height, flags);
}

// env.blitSub(spritePtr, x, y, width, height, srcX, srcY, stride, flags)
void w2c_env_blitSub(struct w2c_env* env, u32 spritePtr, u32 x, u32 y,
                     u32 width, u32 height, u32 srcX, u32 srcY,
                     u32 stride, u32 flags) {
    extern int g_frame_blit_count;
    g_frame_blit_count++;
    if (g_frame_blit_count > 10000) {
        Serial.println("!!! BLITSUB LOOP DETECTED !!!");
        return;
    }
    const uint8_t* sprite = &env->memory.data[spritePtr];
    w4_blitSub(sprite, (int32_t)x, (int32_t)y, width, height,
               srcX, srcY, stride, flags);
}

// env.line(x1, y1, x2, y2)
void w2c_env_line(struct w2c_env* env, u32 x1, u32 y1, u32 x2, u32 y2) {
    (void)env;
    static int glue_line_count = 0;
    if (glue_line_count < 5) {
        Serial.printf("GLUE line(%u,%u,%u,%u)\n", x1, y1, x2, y2);
        glue_line_count++;
    }
    w4_line((int32_t)x1, (int32_t)y1, (int32_t)x2, (int32_t)y2);
}

// env.hline(x, y, len)
void w2c_env_hline(struct w2c_env* env, u32 x, u32 y, u32 len) {
    (void)env;
    w4_hline((int32_t)x, (int32_t)y, len);
}

// env.vline(x, y, len)
void w2c_env_vline(struct w2c_env* env, u32 x, u32 y, u32 len) {
    (void)env;
    w4_vline((int32_t)x, (int32_t)y, len);
}

// env.oval(x, y, width, height)
void w2c_env_oval(struct w2c_env* env, u32 x, u32 y, u32 width, u32 height) {
    (void)env;
    w4_oval((int32_t)x, (int32_t)y, width, height);
}

// env.rect(x, y, width, height)
void w2c_env_rect(struct w2c_env* env, u32 x, u32 y, u32 width, u32 height) {
    extern int g_frame_rect_count;
    g_frame_rect_count++;
    if (g_frame_rect_count > 10000) {
        Serial.println("!!! RECT LOOP DETECTED !!!");
        return;
    }
    w4_rect((int32_t)x, (int32_t)y, width, height);
}

// env.text(strPtr, x, y)
void w2c_env_text(struct w2c_env* env, u32 strPtr, u32 x, u32 y) {
    const char* str = (const char*)&env->memory.data[strPtr];
    uint16_t dc = ((W4Memory*)env->memory.data)->drawColors;
    static int glue_text_count = 0;
    if (glue_text_count < 10) {
        Serial.printf("GLUE text(\"%s\",%u,%u) dc=%04X\n", str, x, y, dc);
        glue_text_count++;
    }
    w4_text(str, (int32_t)x, (int32_t)y);
}

// env.textUtf8(strPtr, byteLength, x, y)
void w2c_env_textUtf8(struct w2c_env* env, u32 strPtr, u32 byteLength,
                      u32 x, u32 y) {
    // TinyGo strings may not be null-terminated, use byteLength
    const char* str = (const char*)&env->memory.data[strPtr];

    // Temporarily null-terminate (save and restore original byte)
    char* strEnd = (char*)&env->memory.data[strPtr + byteLength];
    char saved = *strEnd;
    *strEnd = '\0';

    w4_text(str, (int32_t)x, (int32_t)y);

    *strEnd = saved;
}

// env.textUtf16(strPtr, byteLength, x, y)
void w2c_env_textUtf16(struct w2c_env* env, u32 strPtr, u32 byteLength,
                       u32 x, u32 y) {
    // UTF-16LE to ASCII conversion
    // WASM-4 font supports chars 32-255, so we convert what we can
    const uint8_t* src = &env->memory.data[strPtr];
    uint32_t numChars = byteLength / 2;

    // Use stack buffer for small strings, limit to reasonable size
    char buf[128];
    if (numChars >= sizeof(buf)) {
        numChars = sizeof(buf) - 1;
    }

    for (uint32_t i = 0; i < numChars; i++) {
        // Little-endian UTF-16
        uint16_t codeUnit = src[i * 2] | (src[i * 2 + 1] << 8);

        if (codeUnit < 256) {
            // Latin-1 compatible, use directly
            buf[i] = (char)codeUnit;
        } else {
            // Outside Latin-1, replace with '?'
            buf[i] = '?';
        }
    }
    buf[numChars] = '\0';

    w4_text(buf, (int32_t)x, (int32_t)y);
}

// env.tone(frequency, duration, volume, flags)
void w2c_env_tone(struct w2c_env* env, u32 frequency, u32 duration,
                  u32 volume, u32 flags) {
    (void)env;
    w4_tone(frequency, duration, volume, flags);
}

// env.diskr(destPtr, size) -> bytesRead
u32 w2c_env_diskr(struct w2c_env* env, u32 destPtr, u32 size) {
    void* dest = &env->memory.data[destPtr];
    return w4_diskr(dest, size);
}

// env.diskw(srcPtr, size) -> bytesWritten
u32 w2c_env_diskw(struct w2c_env* env, u32 srcPtr, u32 size) {
    const void* src = &env->memory.data[srcPtr];
    return w4_diskw(src, size);
}

// env.trace(strPtr)
void w2c_env_trace(struct w2c_env* env, u32 strPtr) {
    const char* str = (const char*)&env->memory.data[strPtr];
    w4_trace(str);
}

// env.tracef(fmtPtr, stackPtr)
void w2c_env_tracef(struct w2c_env* env, u32 fmtPtr, u32 stackPtr) {
    (void)stackPtr;
    const char* fmt = (const char*)&env->memory.data[fmtPtr];
    w4_trace(fmt);
}

// env.traceUtf8(strPtr, byteLength)
void w2c_env_traceUtf8(struct w2c_env* env, u32 strPtr, u32 byteLength) {
    // Similar to textUtf8, handle non-null-terminated strings
    const char* str = (const char*)&env->memory.data[strPtr];
    char* strEnd = (char*)&env->memory.data[strPtr + byteLength];
    char saved = *strEnd;
    *strEnd = '\0';
    w4_trace(str);
    *strEnd = saved;
}

// env.traceUtf16(strPtr, byteLength)
void w2c_env_traceUtf16(struct w2c_env* env, u32 strPtr, u32 byteLength) {
    // Convert UTF-16 to ASCII for trace output
    const uint8_t* src = &env->memory.data[strPtr];
    uint32_t numChars = byteLength / 2;
    char buf[128];
    if (numChars >= sizeof(buf)) numChars = sizeof(buf) - 1;
    for (uint32_t i = 0; i < numChars; i++) {
        uint16_t codeUnit = src[i * 2] | (src[i * 2 + 1] << 8);
        buf[i] = (codeUnit < 256) ? (char)codeUnit : '?';
    }
    buf[numChars] = '\0';
    w4_trace(buf);
}

// ============================================================================
// FC Palette API
// ============================================================================

// env.setPaletteFC(fc0, fc1, fc2, fc3)
void w2c_env_setPaletteFC(struct w2c_env* env, u32 fc0, u32 fc1, u32 fc2, u32 fc3) {
    (void)env;
    w4_setPaletteFC((uint8_t)fc0, (uint8_t)fc1, (uint8_t)fc2, (uint8_t)fc3);
}

// env.setPaletteRGB()
void w2c_env_setPaletteRGB(struct w2c_env* env) {
    (void)env;
    w4_setPaletteRGB();
}

// ============================================================================
// 3D Drawing API (ArduinoGL integration)
// ============================================================================

// env.draw3dBegin() - call once per frame before 3D drawing
void w2c_env_draw3dBegin(struct w2c_env* env) {
    (void)env;
    w4_draw3d_begin();
}

// env.draw3d(modelPtr, polygonCount, colorPtr, x, y, z, angleX, angleY, angleZ, scale, color)
void w2c_env_draw3d(struct w2c_env* env, u32 modelPtr, u32 polygonCount, u32 colorPtr,
                    f32 x, f32 y, f32 z,
                    u32 angleX, u32 angleY, u32 angleZ,
                    f32 scale, u32 color) {
    const float* modelData = (const float*)&env->memory.data[modelPtr];
    const uint8_t* colorData = colorPtr ? (const uint8_t*)&env->memory.data[colorPtr] : NULL;
    w4_draw3d_model(modelData, (int)polygonCount, colorData,
                    x, y, z,
                    (int)angleX, (int)angleY, (int)angleZ,
                    scale, (uint8_t)color);
}

// env.draw3dCube(x, y, z, angleX, angleY, angleZ, scale, color)
void w2c_env_draw3dCube(struct w2c_env* env, f32 x, f32 y, f32 z,
                        u32 angleX, u32 angleY, u32 angleZ,
                        f32 scale, u32 color) {
    (void)env;
    w4_draw3d_cube(x, y, z,
                   (int)angleX, (int)angleY, (int)angleZ,
                   scale, (uint8_t)color);
}

// env.draw3dPoint(x, y, z, color)
void w2c_env_draw3dPoint(struct w2c_env* env, f32 x, f32 y, f32 z, u32 color) {
    (void)env;
    w4_draw3d_point(x, y, z, (uint8_t)color);
}

// env.draw3dSetPerspective(fov, nearPlane, farPlane)
void w2c_env_draw3dSetPerspective(struct w2c_env* env, f32 fov, f32 nearPlane, f32 farPlane) {
    (void)env;
    w4_draw3d_set_perspective(fov, nearPlane, farPlane);
}

// env.draw3dSetLight(x, y, z)
void w2c_env_draw3dSetLight(struct w2c_env* env, f32 x, f32 y, f32 z) {
    (void)env;
    w4_draw3d_set_light(x, y, z);
}

// env.draw3dSetCamera(eyeX, eyeY, eyeZ, centerX, centerY, centerZ, upX, upY, upZ)
void w2c_env_draw3dSetCamera(struct w2c_env* env,
                             f32 eyeX, f32 eyeY, f32 eyeZ,
                             f32 centerX, f32 centerY, f32 centerZ,
                             f32 upX, f32 upY, f32 upZ) {
    (void)env;
    w4_draw3d_set_camera(eyeX, eyeY, eyeZ, centerX, centerY, centerZ, upX, upY, upZ);
}

// env.flush3d() - commit 3D rendering to framebuffer
// Call after 3D drawing to allow subsequent 2D drawing on top
void w2c_env_flush3d(struct w2c_env* env) {
    (void)env;
    w4_draw3d_flush();
}

// env.draw3dSprite16(chrNo, sprDataPtr, x, y, z, color)
void w2c_env_draw3dSprite16(struct w2c_env* env, u32 chrNo, u32 sprDataPtr,
                            f32 x, f32 y, f32 z, u32 color) {
    const uint8_t* sprData = (const uint8_t*)&env->memory.data[sprDataPtr];
    w4_draw3d_sprite16((uint8_t)chrNo, sprData, x, y, z, (uint8_t)color);
}

// env.draw3dSprite8(chrNo, sprDataPtr, x, y, z, color)
void w2c_env_draw3dSprite8(struct w2c_env* env, u32 chrNo, u32 sprDataPtr,
                           f32 x, f32 y, f32 z, u32 color) {
    const uint8_t* sprData = (const uint8_t*)&env->memory.data[sprDataPtr];
    w4_draw3d_sprite8((uint8_t)chrNo, sprData, x, y, z, (uint8_t)color);
}

// env.draw3dSetDither(ditherAdd)
void w2c_env_draw3dSetDither(struct w2c_env* env, s32 ditherAdd) {
    (void)env;
    w4_draw3d_set_dither((int)ditherAdd);
}

// ============================================================================
// NSF Music API
// ============================================================================

// env.nsfLoad(dataPtr, size) -> success
u32 w2c_env_nsfLoad(struct w2c_env* env, u32 dataPtr, u32 size) {
    const uint8_t* data = &env->memory.data[dataPtr];
    return w4_nsfLoad(data, size);
}

// env.nsfPlay(track)
void w2c_env_nsfPlay(struct w2c_env* env, u32 track) {
    (void)env;
    w4_nsfPlay(track);
}

// env.nsfStop()
void w2c_env_nsfStop(struct w2c_env* env) {
    (void)env;
    w4_nsfStop();
}

// env.nsfUpdate()
void w2c_env_nsfUpdate(struct w2c_env* env) {
    (void)env;
    w4_nsfUpdate();
}

// env.nsfPause()
void w2c_env_nsfPause(struct w2c_env* env) {
    (void)env;
    w4_nsfPause();
}

// env.nsfResume()
void w2c_env_nsfResume(struct w2c_env* env) {
    (void)env;
    w4_nsfResume();
}

// env.nsfIsPlaying() -> playing
u32 w2c_env_nsfIsPlaying(struct w2c_env* env) {
    (void)env;
    return w4_nsfIsPlaying();
}

// env.nsfTrackCount() -> count
u32 w2c_env_nsfTrackCount(struct w2c_env* env) {
    (void)env;
    return w4_nsfTrackCount();
}

// env.nsfCurrentTrack() -> track
u32 w2c_env_nsfCurrentTrack(struct w2c_env* env) {
    (void)env;
    return w4_nsfCurrentTrack();
}

// env.nsfGetApuReg(reg) -> value
u32 w2c_env_nsfGetApuReg(struct w2c_env* env, u32 reg) {
    (void)env;
    return w4_nsfGetApuReg(reg);
}

// ============================================================================
// Cart Entry Point Wrappers
// ============================================================================

// Weak symbols for optional exports
// If cart doesn't export these, they'll be NULL
__attribute__((weak)) void w2c_cart_start(w2c_cart*);          // start (WASM-4 standard)
__attribute__((weak)) void w2c_cart_0x5Fstart(w2c_cart*);      // _start (WASI)
__attribute__((weak)) void w2c_cart_0x5Finitialize(w2c_cart*); // _initialize (TinyGo)
__attribute__((weak)) void w2c_cart_go_scheduler(w2c_cart*);   // go_scheduler (TinyGo)
__attribute__((weak)) u32 w2c_cart_getFamicomMode(w2c_cart*);  // getFamicomMode (FC PICO extended)

void wasm4_cart_init(void) {
    // Initialize wasm runtime
    wasm_rt_init();

    // Setup env memory to point to our buffer
    // Must initialize ALL fields of wasm_rt_memory_t
    g_env.memory.data = wasm4_memory_buffer;
    g_env.memory.data_end = wasm4_memory_buffer + W4_MEMORY_SIZE;
    g_env.memory.page_size = 65536;
    g_env.memory.pages = W4_MEMORY_SIZE / 65536;
    g_env.memory.max_pages = W4_MEMORY_SIZE / 65536;
    g_env.memory.size = W4_MEMORY_SIZE;
    g_env.memory.is64 = false;

    // Point w4_memory to the same buffer
    w4_memory = (W4Memory*)wasm4_memory_buffer;

    // Instantiate the cart module
    wasm2c_cart_instantiate(&g_cart, &g_env);

    // Auto-detect Famicom mode from cart
    // If cart exports getFamicomMode(), use its return value
    // Otherwise default to standard WASM-4 mode (160x160)
    if (w2c_cart_getFamicomMode) {
        g_famicom_mode = w2c_cart_getFamicomMode(&g_cart) ? 1 : 0;
        Serial.printf("Cart exports getFamicomMode() -> %d\n", g_famicom_mode);
    } else {
        g_famicom_mode = 0;  // Standard WASM-4
        Serial.println("Cart does not export getFamicomMode(), using standard mode");
    }

    // Initialize framebuffer for current mode
    w4_initFramebufferMode();

    // TinyGo/WASI runtime initialization (if available)
    // TinyGo exports both _initialize and _start: call both in order
    // WASI exports only _start
    if (w2c_cart_0x5Finitialize) {
        w2c_cart_0x5Finitialize(&g_cart);
    }
    if (w2c_cart_0x5Fstart) {
        w2c_cart_0x5Fstart(&g_cart);
    }

    g_initialized = true;
}

void wasm4_cart_start(void) {
    Serial.println("wasm4_cart_start() called");
    if (g_initialized && w2c_cart_start) {
        w2c_cart_start(&g_cart);
        Serial.println("w2c_cart_start() done");
    }
}

// Debug counters for API calls within a frame
int g_frame_blit_count = 0;
int g_frame_rect_count = 0;
int g_frame_text_count = 0;

void wasm4_cart_update(void) {
    static int update_count = 0;

    // Reset per-frame counters
    g_frame_blit_count = 0;
    g_frame_rect_count = 0;
    g_frame_text_count = 0;

    // Measure frame time
    unsigned long start_us = micros();

    if (g_initialized) {
        w2c_cart_update(&g_cart);
        WDT_update();  // Feed watchdog after heavy update
        // Run Go scheduler if available (TinyGo carts)
        if (w2c_cart_go_scheduler) {
            w2c_cart_go_scheduler(&g_cart);
        }
    }

    unsigned long elapsed_us = micros() - start_us;

    // Print if frame takes too long (> 50ms) or every 100 frames
    if (elapsed_us > 50000 || update_count % 100 == 0) {
        Serial.printf("U#%d %lums blit=%d\n", update_count, elapsed_us/1000, g_frame_blit_count);
    }
    update_count++;
}

// Increment counters (called from API functions)
void debug_inc_blit() { g_frame_blit_count++; }
void debug_inc_rect() { g_frame_rect_count++; }

bool wasm4_is_tinygo_cart(void) {
    // TinyGo carts export go_scheduler
    return w2c_cart_go_scheduler != NULL;
}

}  // extern "C"

#endif // WASM4_USE_WASM2C
