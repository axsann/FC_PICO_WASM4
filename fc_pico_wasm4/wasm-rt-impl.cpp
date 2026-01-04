/*
 * wasm-rt-impl.cpp - Minimal WASM runtime implementation for FC PICO
 *
 * This provides the runtime functions required by wasm2c-generated code.
 * Simplified for embedded use - no signal handlers, minimal memory allocation.
 */

#include "Arduino.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" {
#include "wasm-rt.h"
}

// ============================================================================
// Runtime State
// ============================================================================

static bool g_wasm_rt_initialized = false;

#if WASM_RT_STACK_DEPTH_COUNT
WASM_RT_THREAD_LOCAL uint32_t wasm_rt_call_stack_depth = 0;
#endif

// Jump buffer for trap handling
static wasm_rt_jmp_buf g_wasm_rt_jmp_buf;

// ============================================================================
// Initialization
// ============================================================================

extern "C" void wasm_rt_init(void) {
    g_wasm_rt_initialized = true;
#if WASM_RT_STACK_DEPTH_COUNT
    wasm_rt_call_stack_depth = 0;
#endif
}

extern "C" bool wasm_rt_is_initialized(void) {
    return g_wasm_rt_initialized;
}

extern "C" void wasm_rt_free(void) {
    g_wasm_rt_initialized = false;
}

extern "C" void wasm_rt_init_thread(void) {
    // Single-threaded - nothing to do
}

extern "C" void wasm_rt_free_thread(void) {
    // Single-threaded - nothing to do
}

// ============================================================================
// Trap Handling
// ============================================================================

extern "C" const char* wasm_rt_strerror(wasm_rt_trap_t trap) {
    switch (trap) {
        case WASM_RT_TRAP_NONE: return "none";
        case WASM_RT_TRAP_OOB: return "out of bounds";
        case WASM_RT_TRAP_INT_OVERFLOW: return "integer overflow";
        case WASM_RT_TRAP_DIV_BY_ZERO: return "divide by zero";
        case WASM_RT_TRAP_INVALID_CONVERSION: return "invalid conversion";
        case WASM_RT_TRAP_UNREACHABLE: return "unreachable";
        case WASM_RT_TRAP_CALL_INDIRECT: return "call indirect error";
        case WASM_RT_TRAP_NULL_REF: return "null reference";
        case WASM_RT_TRAP_UNCAUGHT_EXCEPTION: return "uncaught exception";
        case WASM_RT_TRAP_UNALIGNED: return "unaligned access";
#if !WASM_RT_MERGED_OOB_AND_EXHAUSTION_TRAPS
        case WASM_RT_TRAP_EXHAUSTION: return "stack exhaustion";
#endif
        default: return "unknown";
    }
}

extern "C" void wasm_rt_trap(wasm_rt_trap_t trap) {
    // Print trap message before halting
    Serial.printf("WASM TRAP: %s (%d)\n", wasm_rt_strerror(trap), trap);
    Serial.flush();
    // Halt
    while(1) {
        delay(500);
    }
}

// ============================================================================
// Memory Management
// ============================================================================

// For embedded, we use pre-allocated memory buffer
// Memory is allocated externally and passed in via wasm4_glue.cpp

extern "C" void wasm_rt_allocate_memory(wasm_rt_memory_t* mem,
                             uint64_t initial_pages,
                             uint64_t max_pages,
                             bool is64,
                             uint32_t page_size) {
    // For FC PICO, we expect memory to be pre-allocated
    // This is called during instantiation, memory.data should be set beforehand
    mem->pages = initial_pages;
    mem->max_pages = max_pages;
    mem->is64 = is64;
    mem->page_size = page_size;
    mem->size = initial_pages * page_size;

    // If data is not set, allocate it (for testing on PC)
    if (mem->data == NULL && initial_pages > 0) {
        mem->data = (uint8_t*)calloc(initial_pages * page_size, 1);
    }
    if (mem->data) {
        mem->data_end = mem->data + mem->size;
    }
}

extern "C" uint64_t wasm_rt_grow_memory(wasm_rt_memory_t* mem, uint64_t delta) {
    uint64_t old_pages = mem->pages;
    uint64_t new_pages = old_pages + delta;

    if (new_pages > mem->max_pages) {
        return (uint64_t)-1;
    }

    // For embedded, we don't actually grow - just update the count
    // This works because we pre-allocate max memory
    mem->pages = new_pages;
    mem->size = new_pages * mem->page_size;
    if (mem->data) {
        mem->data_end = mem->data + mem->size;
    }

    return old_pages;
}

extern "C" void wasm_rt_free_memory(wasm_rt_memory_t* mem) {
    // For embedded, memory is managed externally
    // Don't free pre-allocated buffer
    mem->data = NULL;
    mem->data_end = NULL;
    mem->pages = 0;
    mem->size = 0;
}

// ============================================================================
// Table Management
// ============================================================================

extern "C" void wasm_rt_allocate_funcref_table(wasm_rt_funcref_table_t* table,
                                    uint32_t elements,
                                    uint32_t max_elements) {
    table->size = elements;
    table->max_size = max_elements;
    if (elements > 0) {
        size_t alloc_size = elements * sizeof(wasm_rt_funcref_t);
        Serial.printf("Allocating funcref table: %lu elements, %lu bytes\n",
                      (unsigned long)elements, (unsigned long)alloc_size);
        table->data = (wasm_rt_funcref_t*)calloc(elements, sizeof(wasm_rt_funcref_t));
        if (table->data == NULL) {
            Serial.println("ERROR: funcref table allocation FAILED!");
        } else {
            Serial.println("funcref table allocation OK");
        }
    } else {
        table->data = NULL;
    }
}

extern "C" void wasm_rt_free_funcref_table(wasm_rt_funcref_table_t* table) {
    if (table->data) {
        free(table->data);
    }
    table->data = NULL;
    table->size = 0;
}

extern "C" void wasm_rt_allocate_externref_table(wasm_rt_externref_table_t* table,
                                      uint32_t elements,
                                      uint32_t max_elements) {
    table->size = elements;
    table->max_size = max_elements;
    if (elements > 0) {
        table->data = (wasm_rt_externref_t*)calloc(elements, sizeof(wasm_rt_externref_t));
    } else {
        table->data = NULL;
    }
}

extern "C" void wasm_rt_free_externref_table(wasm_rt_externref_table_t* table) {
    if (table->data) {
        free(table->data);
    }
    table->data = NULL;
    table->size = 0;
}

extern "C" uint32_t wasm_rt_grow_funcref_table(wasm_rt_funcref_table_t* table,
                                    uint32_t delta,
                                    wasm_rt_funcref_t init) {
    uint32_t old_size = table->size;
    uint32_t new_size = old_size + delta;

    if (new_size > table->max_size) {
        return UINT32_MAX;
    }

    wasm_rt_funcref_t* new_data = (wasm_rt_funcref_t*)realloc(
        table->data, new_size * sizeof(wasm_rt_funcref_t));
    if (!new_data && new_size > 0) {
        return UINT32_MAX;
    }

    // Initialize new elements
    for (uint32_t i = old_size; i < new_size; i++) {
        new_data[i] = init;
    }

    table->data = new_data;
    table->size = new_size;
    return old_size;
}

extern "C" uint32_t wasm_rt_grow_externref_table(wasm_rt_externref_table_t* table,
                                      uint32_t delta,
                                      wasm_rt_externref_t init) {
    uint32_t old_size = table->size;
    uint32_t new_size = old_size + delta;

    if (new_size > table->max_size) {
        return UINT32_MAX;
    }

    wasm_rt_externref_t* new_data = (wasm_rt_externref_t*)realloc(
        table->data, new_size * sizeof(wasm_rt_externref_t));
    if (!new_data && new_size > 0) {
        return UINT32_MAX;
    }

    // Initialize new elements
    for (uint32_t i = old_size; i < new_size; i++) {
        new_data[i] = init;
    }

    table->data = new_data;
    table->size = new_size;
    return old_size;
}
