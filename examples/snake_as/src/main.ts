// Snake Game for FC PICO (256x240 full screen)
import { Point, Snake, GRID_WIDTH, GRID_HEIGHT, CELL_SIZE } from "./snake"
import * as w4 from "./wasm4";

// Re-export for FC PICO mode detection (required)
export { getFamicomMode } from "./wasm4";

const snake = new Snake()
const fruit = new Point(rndX(), rndY())
let frameCount = 0
let prevState: u8

// 16x16 Apple sprite (2BPP) - rounder shape
// Colors: 0=transparent, 1=red (fruit), 2=green (leaf), 3=stem (green)
const appleSprite = memory.data<u8>([
    0b00000000, 0b11000000, 0b00000000, 0b00000000,  // row 0:       stem
    0b00000010, 0b11110000, 0b00000000, 0b00000000,  // row 1:      stem+leaf
    0b00001010, 0b10101000, 0b00000000, 0b00000000,  // row 2:       leaf
    0b00000000, 0b01010101, 0b00000000, 0b00000000,  // row 3:       ****
    0b00000001, 0b01010101, 0b01010000, 0b00000000,  // row 4:     ******
    0b00000101, 0b01010101, 0b01010100, 0b00000000,  // row 5:    ********
    0b00000101, 0b01010101, 0b01010100, 0b00000000,  // row 6:    ********
    0b00010101, 0b01010101, 0b01010101, 0b00000000,  // row 7:   **********
    0b00010101, 0b01010101, 0b01010101, 0b00000000,  // row 8:   **********
    0b00010101, 0b01010101, 0b01010101, 0b00000000,  // row 9:   **********
    0b00010101, 0b01010101, 0b01010101, 0b00000000,  // row 10:  **********
    0b00000101, 0b01010101, 0b01010100, 0b00000000,  // row 11:   ********
    0b00000101, 0b01010101, 0b01010100, 0b00000000,  // row 12:   ********
    0b00000001, 0b01010101, 0b01010000, 0b00000000,  // row 13:    ******
    0b00000000, 0b01010101, 0b00000000, 0b00000000,  // row 14:     ****
    0b00000000, 0b00000000, 0b00000000, 0b00000000,  // row 15:
])

function rndX(): u16 {
    return u16(Math.floor(Math.random() * GRID_WIDTH))
}

function rndY(): u16 {
    return u16(Math.floor(Math.random() * GRID_HEIGHT))
}

export function start(): void {
    // Set palette - Classic snake game style
    // 0: Background (black)
    // 1: Fruit (red)
    // 2: Snake body (green)
    // 3: Snake head (bright green)
    store<u32>(w4.PALETTE, 0x000000, 0 * sizeof<u32>())  // Black - background
    store<u32>(w4.PALETTE, 0xB01262, 1 * sizeof<u32>())  // Red (FC $14) - fruit
    store<u32>(w4.PALETTE, 0x008900, 2 * sizeof<u32>())  // Green (FC $1A) - body
    store<u32>(w4.PALETTE, 0x56D522, 3 * sizeof<u32>())  // Bright green (FC $2A) - head/leaf
}

function input(): void {
    const gamepad = load<u8>(w4.GAMEPAD1)
    const justPressed = gamepad & (gamepad ^ prevState)

    if (justPressed & w4.BUTTON_UP) snake.up()
    if (justPressed & w4.BUTTON_DOWN) snake.down()
    if (justPressed & w4.BUTTON_LEFT) snake.left()
    if (justPressed & w4.BUTTON_RIGHT) snake.right()

    prevState = gamepad
}

export function update(): void {
    frameCount++

    input()

    if (frameCount % 15 == 0) {
        snake.update()

        // Reset on death
        if (snake.isDead()) {
            // Death sound (low rumble with frequency sweep)
            // tone(frequency, duration, volume, flags)
            // frequency: freq1 | (freq2 << 16) for sweep
            // duration: sustain | (release << 8)
            w4.tone(
                200 | (50 << 16),   // sweep 200Hz → 50Hz
                30,                  // sustain 30 frames
                80,                  // volume 80
                w4.TONE_NOISE        // noise channel
            )

            snake.body = [
                new Point(4, 2),
                new Point(3, 2),
                new Point(2, 2)
            ]
            snake.direction.x = 1
            snake.direction.y = 0
        }

        // Eat fruit
        if (snake.body[0].equals(fruit)) {
            // Eat sound (high chirp with upward sweep)
            w4.tone(
                w4.toneFrequency(800, 1200), // sweep 800Hz → 1200Hz
                w4.toneDuration(0, 0, 8, 0), // sustain 8 frames
                w4.toneVolume(60),           // volume 60
                w4.toneFlags(w4.TONE_PULSE1) // pulse1 channel
            )

            let tail = snake.body[snake.body.length - 1]
            snake.body.push(new Point(tail.x, tail.y))
            fruit.x = rndX()
            fruit.y = rndY()
        }
    }

    // Clear screen (fill=1 black)
    w4.setFillColor(1)
    w4.rect(0, 0, 256, 240)

    // Draw snake
    snake.draw()

    // Draw apple
    // Sprite colors: 0=transparent, 1=red, 2=leaf(green), 3=stem(green)
    w4.setColors(0, 2, 4, 4)
    w4.blit(appleSprite, fruit.x * CELL_SIZE, fruit.y * CELL_SIZE, 16, 16, w4.BLIT_2BPP)
}
