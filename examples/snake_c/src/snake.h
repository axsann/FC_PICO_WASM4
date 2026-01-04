//
// Snake Game Module for FC PICO WASM-4
//

#pragma once

#include <stdint.h>

// ============================================================================
// Grid Settings for FC PICO WASM-4
// ============================================================================

#define GRID_WIDTH 16  // 256 / 16 = 16 cells
#define GRID_HEIGHT 15 // 240 / 16 = 15 cells
#define CELL_SIZE 16   // 16px per cell
#define MAX_SNAKE_LENGTH (GRID_WIDTH * GRID_HEIGHT)

// ============================================================================
// Point Structure
// ============================================================================

struct point
{
    int16_t x;
    int16_t y;
};

// ============================================================================
// Snake Structure
// ============================================================================

struct snake
{
    struct point body[MAX_SNAKE_LENGTH];
    struct point direction;
    uint16_t length;
};

// ============================================================================
// Snake Functions
// ============================================================================

void snake_reset(struct snake *snake);
void snake_draw(struct snake *snake);
void snake_update(struct snake *snake);

void snake_up(struct snake *snake);
void snake_down(struct snake *snake);
void snake_left(struct snake *snake);
void snake_right(struct snake *snake);

void snake_grow(struct snake *snake);
int snake_isdead(struct snake *snake);
