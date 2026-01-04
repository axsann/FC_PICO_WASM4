/*
    ap_wasm4.h - WASM-4 screen handler for FC PICO
*/

#ifndef ap_wasm4_h
#define ap_wasm4_h

#include "Arduino.h"
#include "wasm4_config.h"

class ap_wasm4 {

public:
    ap_wasm4() {};
    void init();
    void main();

private:
    void renderToFC();
    void mergeToFC();
    void drawBorder();
    void updatePalette();
    void updateMouse(uint8_t fc_key);
    void drawMouseCursor();

    uint32_t m_frame_count;

    // Mouse emulation state
    int16_t m_mouse_x;
    int16_t m_mouse_y;
    bool m_mouse_mode;      // true when mouse mode is active (START toggle)
    uint8_t m_prev_fc_key;  // previous frame's key state (for edge detection)

    // Player 2 emulation state
    bool m_player2_mode;    // true when player 2 mode is active (SELECT toggle)
};

extern ap_wasm4 ap_g_wasm4;

// Reset palette cache (called from w4_runtimeInit to fix palette issues after reset)
void w4_resetPaletteCache(void);

#endif
