use crate::palette::set_draw_color;
use crate::snake::{Point, Snake, CELL_SIZE, GRID_HEIGHT, GRID_WIDTH};
use crate::wasm4;

// ============================================================================
// 16x16 Apple Sprite (2BPP)
// Colors: 0=transparent, 1=red (fruit), 2=green (leaf), 3=stem (green)
// ============================================================================

const FRUIT_SPRITE: [u8; 64] = [
    0x00, 0xC0, 0x00, 0x00, // row 0:      |
    0x02, 0xF0, 0x00, 0x00, // row 1:     @||
    0x0A, 0xA8, 0x00, 0x00, // row 2:    @@@@@
    0x00, 0x55, 0x00, 0x00, // row 3:     ****
    0x01, 0x55, 0x50, 0x00, // row 4:    *******
    0x05, 0x55, 0x54, 0x00, // row 5:   *********
    0x05, 0x55, 0x54, 0x00, // row 6:   *********
    0x15, 0x55, 0x55, 0x00, // row 7:  ***********
    0x15, 0x55, 0x55, 0x00, // row 8:  ***********
    0x15, 0x55, 0x55, 0x00, // row 9:  ***********
    0x15, 0x55, 0x55, 0x00, // row 10: ***********
    0x05, 0x55, 0x54, 0x00, // row 11:  *********
    0x05, 0x55, 0x54, 0x00, // row 12:  *********
    0x01, 0x55, 0x50, 0x00, // row 13:   *******
    0x00, 0x55, 0x00, 0x00, // row 14:    ****
    0x00, 0x00, 0x00, 0x00, // row 15:
];

// ============================================================================
// Simple XorShift PRNG
// ============================================================================

struct Rng {
    state: u32,
}

impl Rng {
    const fn new(seed: u32) -> Self {
        Self { state: seed }
    }

    fn next(&mut self) -> u32 {
        self.state ^= self.state << 13;
        self.state ^= self.state >> 17;
        self.state ^= self.state << 5;
        self.state
    }

    fn next_range(&mut self, max: i32) -> i32 {
        (self.next() % (max as u32)) as i32
    }

    fn seed(&mut self, seed: u32) {
        self.state = seed;
    }
}

// ============================================================================
// Game
// ============================================================================

pub struct Game {
    rng: Rng,
    frame_count: u32,
    snake: Snake,
    prev_gamepad: u8,
    fruit: Point,
}

impl Game {
    pub const fn new() -> Self {
        Self {
            rng: Rng::new(12345),
            frame_count: 0,
            snake: Snake::new(),
            prev_gamepad: 0,
            fruit: Point::new(10, 8),
        }
    }

    fn input(&mut self) {
        let gamepad = unsafe { *wasm4::GAMEPAD1 };
        let just_pressed = gamepad & (gamepad ^ self.prev_gamepad);

        if just_pressed & wasm4::BUTTON_LEFT != 0 {
            self.snake.left();
        }
        if just_pressed & wasm4::BUTTON_RIGHT != 0 {
            self.snake.right();
        }
        if just_pressed & wasm4::BUTTON_UP != 0 {
            self.snake.up();
        }
        if just_pressed & wasm4::BUTTON_DOWN != 0 {
            self.snake.down();
        }

        self.prev_gamepad = gamepad;
    }

    pub fn update(&mut self) {
        self.frame_count += 1;

        self.input();

        if self.frame_count % 15 == 0 {
            let dropped_pos = self.snake.update();

            if self.snake.is_dead() {
                // Death sound (low rumble with frequency sweep)
                wasm4::tone(
                    wasm4::tone_frequency(200, 50),
                    wasm4::tone_duration(0, 0, 30, 0),
                    wasm4::tone_volume(80, 0),
                    wasm4::tone_flags(wasm4::TONE_NOISE, 0, 0),
                );
                self.snake.reset();
                self.fruit = Point::new(
                    self.rng.next_range(GRID_WIDTH),
                    self.rng.next_range(GRID_HEIGHT),
                );
            }

            if self.snake.body[0] == self.fruit {
                // Eat sound (high chirp with upward sweep)
                wasm4::tone(
                    wasm4::tone_frequency(800, 1200),
                    wasm4::tone_duration(0, 0, 8, 0),
                    wasm4::tone_volume(60, 0),
                    wasm4::tone_flags(wasm4::TONE_PULSE1, 0, 0),
                );

                if let Some(last_pos) = dropped_pos {
                    self.snake.grow(last_pos);
                }

                self.rng.seed(self.frame_count);
                self.fruit.x = self.rng.next_range(GRID_WIDTH);
                self.fruit.y = self.rng.next_range(GRID_HEIGHT);
            }
        }

        // Clear screen (fill=1 black)
        set_draw_color(0x1);
        wasm4::rect(0, 0, 256, 240);

        // Draw snake
        self.snake.draw();

        // Draw apple
        // Sprite colors: 0=transparent, 1=red, 2=leaf(green), 3=stem(green)
        set_draw_color(0x4320);
        wasm4::blit(
            &FRUIT_SPRITE,
            self.fruit.x * CELL_SIZE,
            self.fruit.y * CELL_SIZE,
            16,
            16,
            wasm4::BLIT_2BPP,
        );
    }
}
