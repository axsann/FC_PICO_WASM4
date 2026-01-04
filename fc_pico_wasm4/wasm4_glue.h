/*
 * wasm4_glue.h - Glue code connecting wasm2c output to WASM-4 runtime
 *
 * This header provides:
 * 1. w2c_env struct definition with memory
 * 2. env.* function implementations that wasm2c expects
 * 3. Entry point wrappers for cart start/update
 *
 * wasm2c 1.0.34+ uses instance-based API with w2c_env and w2c_cart structs.
 */

#ifndef WASM4_GLUE_H
#define WASM4_GLUE_H

#include "wasm-rt.h"
#include "wasm4_env.h"
#include "wasm4_config.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// w2c_env structure (required by wasm2c-generated code)
// ============================================================================

typedef struct w2c_env {
    wasm_rt_memory_t memory;
} w2c_env;

// Declared in cart.h, implemented in wasm4_glue.cpp
// wasm_rt_memory_t* w2c_env_memory(struct w2c_env* env);

// ============================================================================
// Memory buffer (shared between wasm2c and W4Memory)
// ============================================================================

extern uint8_t wasm4_memory_buffer[W4_MEMORY_SIZE];

// ============================================================================
// Cart Entry Point Wrappers (declarations)
// ============================================================================

void wasm4_cart_init(void);
void wasm4_cart_start(void);
void wasm4_cart_update(void);

// Returns true if cart is TinyGo (has go_scheduler export)
bool wasm4_is_tinygo_cart(void);

#ifdef __cplusplus
}
#endif

#endif // WASM4_GLUE_H
