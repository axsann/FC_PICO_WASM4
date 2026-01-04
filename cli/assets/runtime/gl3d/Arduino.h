/*
    Arduino.h - Stub for WebAssembly compilation
    Provides minimal Arduino compatibility layer
*/

#ifndef Arduino_h
#define Arduino_h

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

// Arduino-style abs for integers
#ifndef abs
#define abs(x) ((x) < 0 ? -(x) : (x))
#endif

// Program memory macros (no-op on WASM)
#define PROGMEM
#define pgm_read_float(addr) (*(const float*)(addr))
#define pgm_read_byte(addr) (*(const uint8_t*)(addr))

// Serial stub (no-op)
class SerialStub {
public:
    void begin(int) {}
    void printf(const char*, ...) {}
    void print(const char*) {}
    void println(const char*) {}
};

extern SerialStub Serial;

#endif
