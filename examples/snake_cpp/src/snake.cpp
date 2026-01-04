//
// Snake Game Module for FC PICO WASM-4
// C++ version
//

#include "snake.hpp"
#include "wasm4.hpp"

// ============================================================================
// Snake Implementation
// ============================================================================

void Snake::reset()
{
    length_ = 3;
    body_[0] = Point{4, 2};
    body_[1] = Point{3, 2};
    body_[2] = Point{2, 2};
    direction_ = Point{1, 0};
}

void Snake::draw() const
{
    // Draw body (fill=3 green, stroke=4 bright green)
    *DRAW_COLORS = 0x0043;
    for (uint16_t i = 0; i < length_; i++)
    {
        rect(body_[i].x * CELL_SIZE,
             body_[i].y * CELL_SIZE,
             CELL_SIZE, CELL_SIZE);
    }

    // Draw head (fill=4 bright green)
    *DRAW_COLORS = 0x0004;
    rect(body_[0].x * CELL_SIZE,
         body_[0].y * CELL_SIZE,
         CELL_SIZE, CELL_SIZE);
}

void Snake::update()
{
    // Move body segments
    for (int i = length_ - 1; i > 0; i--)
    {
        body_[i] = body_[i - 1];
    }

    // Move head with wrap-around
    body_[0].x = (body_[0].x + direction_.x + GRID_WIDTH) % GRID_WIDTH;
    body_[0].y = (body_[0].y + direction_.y + GRID_HEIGHT) % GRID_HEIGHT;
}

void Snake::up()
{
    if (direction_.y == 0)
    {
        direction_ = Point{0, -1};
    }
}

void Snake::down()
{
    if (direction_.y == 0)
    {
        direction_ = Point{0, 1};
    }
}

void Snake::left()
{
    if (direction_.x == 0)
    {
        direction_ = Point{-1, 0};
    }
}

void Snake::right()
{
    if (direction_.x == 0)
    {
        direction_ = Point{1, 0};
    }
}

void Snake::grow()
{
    if (length_ < MAX_SNAKE_LENGTH)
    {
        body_[length_] = body_[length_ - 1];
        length_++;
    }
}

bool Snake::isDead() const
{
    for (uint16_t i = 1; i < length_; i++)
    {
        if (body_[i] == body_[0])
        {
            return true;
        }
    }
    return false;
}
