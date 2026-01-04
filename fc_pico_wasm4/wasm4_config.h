/*
 * wasm4_config.h - WASM-4 runtime configuration
 *
 * Set WASM4_USE_WASM2C to 1 to use wasm2c-converted cart.c
 * Set WASM4_USE_WASM2C to 0 to use built-in demo cart
 */

// Include game name (auto-generated, in .gitignore)
#if __has_include("wasm4_game.h")
#include "wasm4_game.h"
#endif

#ifndef WASM4_CONFIG_H
#define WASM4_CONFIG_H

// ============================================================================
// Cart Source Configuration
// ============================================================================

// Set to 1 to use wasm2c-converted cart (cart.c/cart.h)
// Set to 0 to use built-in demo cart (cart_demo.cpp)
#define WASM4_USE_WASM2C 1

// ============================================================================
// Display Configuration
// ============================================================================

// FC screen dimensions (fixed)
#define CANVAS_WIDTH  256
#define CANVAS_HEIGHT 240

// Famicom Mode flag (auto-detected from cart at runtime)
// 0 = standard WASM-4 (160x160), 1 = Famicom mode (256x240)
// Declared in wasm4_glue.cpp, set by wasm4_cart_init()
#ifdef __cplusplus
extern "C" {
#endif
extern int g_famicom_mode;
#ifdef __cplusplus
}
#endif

// Screen dimensions (runtime-dependent, for rendering only)
// NOTE: These do NOT affect W4Memory structure (which is always 160x160)
#define W4_LCD_WIDTH  (g_famicom_mode ? 256 : 160)
#define W4_LCD_HEIGHT (g_famicom_mode ? 240 : 160)
#define W4_OFFSET_X   (g_famicom_mode ? 0 : 48)
#define W4_OFFSET_Y   (g_famicom_mode ? 0 : 40)

// ============================================================================
// Memory Configuration
// ============================================================================

// WASM-4 memory size (extended to 128KB for larger NSF files)
#define W4_MEMORY_SIZE 131072

// ============================================================================
// Debug Configuration
// ============================================================================

// Set to 1 to enable debug output via Serial
#define WASM4_DEBUG 1

// ============================================================================
// Game Name (for save file separation)
// ============================================================================

// Game name for save file (set by switch_game.py, game_selector.py, or Makefile)
// Save file will be created at /saves/[WASM4_GAME_NAME].sav
#ifndef WASM4_GAME_NAME
#define WASM4_GAME_NAME "unknown"
#endif

#endif // WASM4_CONFIG_H
