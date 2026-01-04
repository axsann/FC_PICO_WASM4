const std = @import("std");
const w4 = @import("wasm4.zig");

// ============================================================================
// Grid Settings for FC PICO WASM-4
// ============================================================================

pub const GRID_WIDTH: i32 = 16; // 256 / 16 = 16 cells
pub const GRID_HEIGHT: i32 = 15; // 240 / 16 = 15 cells
pub const CELL_SIZE: i32 = 16; // 16px per cell
pub const CELL_SIZE_U: u32 = 16; // u32 version for rect()

// ============================================================================
// Point
// ============================================================================

pub const Point = struct {
    x: i32,
    y: i32,
};

// ============================================================================
// Snake
// ============================================================================

pub const Snake = struct {
    body: [GRID_WIDTH * GRID_HEIGHT]Point,
    direction: Point,
    length: usize,

    const Self = @This();

    pub fn reset(self: *Self) void {
        self.length = 3;
        self.body[0] = .{ .x = 4, .y = 2 };
        self.body[1] = .{ .x = 3, .y = 2 };
        self.body[2] = .{ .x = 2, .y = 2 };
        self.direction = .{ .x = 1, .y = 0 };
    }

    pub fn draw(self: Self) void {
        // Draw body (fill=3 green, stroke=4 bright green)
        w4.setFillStroke(3, 4);

        var i: usize = 0;
        while (i < self.length) : (i += 1) {
            w4.rect(
                self.body[i].x * CELL_SIZE,
                self.body[i].y * CELL_SIZE,
                CELL_SIZE_U,
                CELL_SIZE_U,
            );
        }

        // Draw head (fill=4 bright green)
        w4.setFillColor(4);
        w4.rect(
            self.body[0].x * CELL_SIZE,
            self.body[0].y * CELL_SIZE,
            CELL_SIZE_U,
            CELL_SIZE_U,
        );
    }

    pub fn update(self: *Self) void {
        // Move body segments
        var i: usize = self.length - 1;
        while (i > 0) : (i -= 1) {
            self.body[i] = self.body[i - 1];
        }

        // Move head with wrap-around
        self.body[0] = Point{
            .x = @rem(self.body[0].x + self.direction.x + GRID_WIDTH, GRID_WIDTH),
            .y = @rem(self.body[0].y + self.direction.y + GRID_HEIGHT, GRID_HEIGHT),
        };
    }

    pub fn up(self: *Self) void {
        if (self.direction.y == 0) {
            self.direction = .{ .x = 0, .y = -1 };
        }
    }

    pub fn down(self: *Self) void {
        if (self.direction.y == 0) {
            self.direction = .{ .x = 0, .y = 1 };
        }
    }

    pub fn left(self: *Self) void {
        if (self.direction.x == 0) {
            self.direction = .{ .x = -1, .y = 0 };
        }
    }

    pub fn right(self: *Self) void {
        if (self.direction.x == 0) {
            self.direction = .{ .x = 1, .y = 0 };
        }
    }

    pub fn grow(self: *Self) void {
        self.body[self.length] = self.body[self.length - 1];
        self.length += 1;
    }

    pub fn isDead(self: Self) bool {
        var i: usize = 1;
        while (i < self.length) : (i += 1) {
            if (std.meta.eql(self.body[0], self.body[i])) {
                return true;
            }
        }
        return false;
    }
};
