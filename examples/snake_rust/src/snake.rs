use crate::{palette::set_draw_color, wasm4};

// ============================================================================
// Grid Settings for FC PICO WASM-4
// ============================================================================

pub const GRID_WIDTH: i32 = 16;  // 256 / 16 = 16 cells
pub const GRID_HEIGHT: i32 = 15; // 240 / 16 = 15 cells
pub const CELL_SIZE: i32 = 16;   // 16px per cell
pub const MAX_SNAKE_LENGTH: usize = (GRID_WIDTH * GRID_HEIGHT) as usize;

// ============================================================================
// Point
// ============================================================================

#[derive(Clone, Copy, PartialEq, Eq)]
pub struct Point {
    pub x: i32,
    pub y: i32,
}

impl Point {
    pub const fn new(x: i32, y: i32) -> Self {
        Self { x, y }
    }

    pub const fn zero() -> Self {
        Self { x: 0, y: 0 }
    }
}

// ============================================================================
// Snake
// ============================================================================

pub struct Snake {
    pub body: [Point; MAX_SNAKE_LENGTH],
    pub length: usize,
    pub direction: Point,
}

impl Snake {
    pub const fn new() -> Self {
        let mut body = [Point::zero(); MAX_SNAKE_LENGTH];
        body[0] = Point::new(4, 2);
        body[1] = Point::new(3, 2);
        body[2] = Point::new(2, 2);

        Self {
            body,
            length: 3,
            direction: Point::new(1, 0),
        }
    }

    pub fn reset(&mut self) {
        self.body[0] = Point::new(4, 2);
        self.body[1] = Point::new(3, 2);
        self.body[2] = Point::new(2, 2);
        self.length = 3;
        self.direction = Point::new(1, 0);
    }

    pub fn draw(&self) {
        // Draw body (fill=3 green, stroke=4 bright green)
        set_draw_color(0x43);

        for i in 0..self.length {
            let p = self.body[i];
            wasm4::rect(p.x * CELL_SIZE, p.y * CELL_SIZE, CELL_SIZE as u32, CELL_SIZE as u32);
        }

        // Draw head (fill=4 bright green)
        set_draw_color(0x4);
        wasm4::rect(
            self.body[0].x * CELL_SIZE,
            self.body[0].y * CELL_SIZE,
            CELL_SIZE as u32,
            CELL_SIZE as u32,
        );
    }

    pub fn update(&mut self) -> Option<Point> {
        // Save last position for potential growth
        let last = self.body[self.length - 1];

        // Move body segments
        for i in (1..self.length).rev() {
            self.body[i] = self.body[i - 1];
        }

        // Move head with wrap-around
        self.body[0] = Point::new(
            (self.body[0].x + self.direction.x + GRID_WIDTH) % GRID_WIDTH,
            (self.body[0].y + self.direction.y + GRID_HEIGHT) % GRID_HEIGHT,
        );

        Some(last)
    }

    pub fn grow(&mut self, pos: Point) {
        if self.length < MAX_SNAKE_LENGTH {
            self.body[self.length] = pos;
            self.length += 1;
        }
    }

    pub fn up(&mut self) {
        if self.direction.y == 0 {
            self.direction = Point::new(0, -1);
        }
    }

    pub fn down(&mut self) {
        if self.direction.y == 0 {
            self.direction = Point::new(0, 1);
        }
    }

    pub fn left(&mut self) {
        if self.direction.x == 0 {
            self.direction = Point::new(-1, 0);
        }
    }

    pub fn right(&mut self) {
        if self.direction.x == 0 {
            self.direction = Point::new(1, 0);
        }
    }

    pub fn is_dead(&self) -> bool {
        for i in 1..self.length {
            if self.body[i] == self.body[0] {
                return true;
            }
        }
        false
    }
}
