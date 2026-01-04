//
// Snake Game Module for FC PICO WASM-4
//

#include "snake.h"
#include "wasm4.h"

// ============================================================================
// Snake Implementation
// ============================================================================

void snake_reset(struct snake *snake)
{
    snake->length = 3;
    snake->body[0] = (struct point){4, 2};
    snake->body[1] = (struct point){3, 2};
    snake->body[2] = (struct point){2, 2};
    snake->direction = (struct point){1, 0};
}

void snake_draw(struct snake *snake)
{
    // Draw body (fill=3 green, stroke=4 bright green)
    *DRAW_COLORS = 0x0043;
    for (uint16_t i = 0; i < snake->length; i++)
    {
        rect(snake->body[i].x * CELL_SIZE,
             snake->body[i].y * CELL_SIZE,
             CELL_SIZE, CELL_SIZE);
    }

    // Draw head (fill=4 bright green)
    *DRAW_COLORS = 0x0004;
    rect(snake->body[0].x * CELL_SIZE,
         snake->body[0].y * CELL_SIZE,
         CELL_SIZE, CELL_SIZE);
}

void snake_update(struct snake *snake)
{
    // Move body segments
    for (int i = snake->length - 1; i > 0; i--)
    {
        snake->body[i] = snake->body[i - 1];
    }

    // Move head with wrap-around
    snake->body[0].x = (snake->body[0].x + snake->direction.x + GRID_WIDTH) % GRID_WIDTH;
    snake->body[0].y = (snake->body[0].y + snake->direction.y + GRID_HEIGHT) % GRID_HEIGHT;
}

void snake_up(struct snake *snake)
{
    if (snake->direction.y == 0)
    {
        snake->direction = (struct point){0, -1};
    }
}

void snake_down(struct snake *snake)
{
    if (snake->direction.y == 0)
    {
        snake->direction = (struct point){0, 1};
    }
}

void snake_left(struct snake *snake)
{
    if (snake->direction.x == 0)
    {
        snake->direction = (struct point){-1, 0};
    }
}

void snake_right(struct snake *snake)
{
    if (snake->direction.x == 0)
    {
        snake->direction = (struct point){1, 0};
    }
}

void snake_grow(struct snake *snake)
{
    if (snake->length < MAX_SNAKE_LENGTH)
    {
        snake->body[snake->length] = snake->body[snake->length - 1];
        snake->length++;
    }
}

int snake_isdead(struct snake *snake)
{
    for (uint16_t i = 1; i < snake->length; i++)
    {
        if (snake->body[i].x == snake->body[0].x &&
            snake->body[i].y == snake->body[0].y)
        {
            return 1;
        }
    }
    return 0;
}
