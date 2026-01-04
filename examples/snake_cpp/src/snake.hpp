//
// Snake Game Module for FC PICO WASM-4
// C++ version
//

#pragma once

#include <stdint.h>

// ============================================================================
// Grid Settings for FC PICO WASM-4
// ============================================================================

constexpr int GRID_WIDTH = 16;  // 256 / 16 = 16 cells
constexpr int GRID_HEIGHT = 15; // 240 / 16 = 15 cells
constexpr int CELL_SIZE = 16;   // 16px per cell
constexpr int MAX_SNAKE_LENGTH = GRID_WIDTH * GRID_HEIGHT;

// ============================================================================
// Point Structure
// ============================================================================

struct Point
{
    int16_t x = 0;
    int16_t y = 0;

    Point() = default;
    Point(int16_t x_, int16_t y_) : x(x_), y(y_) {}

    bool operator==(const Point &other) const
    {
        return x == other.x && y == other.y;
    }
};

// ============================================================================
// Snake Class
// ============================================================================

class Snake
{
public:
    void reset();
    void draw() const;
    void update();

    void up();
    void down();
    void left();
    void right();

    void grow();
    bool isDead() const;

    const Point &head() const { return body_[0]; }

private:
    Point body_[MAX_SNAKE_LENGTH];
    Point direction_{1, 0};
    uint16_t length_ = 0;
};
