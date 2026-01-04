// ============================================================================
// Snake Game for FC PICO (256x240 full screen) - Go version
// ============================================================================

package main

import (
	"math/rand"

	"cart/w4"
)

// ============================================================================
// FC PICO Mode Detection (required export)
// ============================================================================

//go:export getFamicomMode
func getFamicomMode() uint32 {
	return 1 // This game uses Famicom mode (256x240)
}

// ============================================================================
// Game State
// ============================================================================

var (
	snake      = &Snake{}
	frameCount = 0
	prevState  uint8
	fruit      = Point{X: 10, Y: 8}
	rnd        func(int) int
)

// ============================================================================
// 16x16 Apple Sprite (2BPP)
// Colors: 0=transparent, 1=red (fruit), 2=green (leaf), 3=stem (green)
// ============================================================================

var appleSprite = [64]byte{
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
}

// ============================================================================
// Input Handling
// ============================================================================

func input() {
	justPressed := *w4.GAMEPAD1 & (*w4.GAMEPAD1 ^ prevState)

	// Initialize random on first button press (like original)
	if *w4.GAMEPAD1 != 0 && rnd == nil {
		rnd = rand.New(rand.NewSource(int64(frameCount))).Intn
	}

	if justPressed&w4.BUTTON_UP != 0 {
		snake.Up()
	}
	if justPressed&w4.BUTTON_DOWN != 0 {
		snake.Down()
	}
	if justPressed&w4.BUTTON_LEFT != 0 {
		snake.Left()
	}
	if justPressed&w4.BUTTON_RIGHT != 0 {
		snake.Right()
	}

	prevState = *w4.GAMEPAD1
}

// ============================================================================
// Game Entry Points
// ============================================================================

//go:export start
func start() {
	// Set palette - Classic snake game style
	// 0: Background (black)
	// 1: Fruit (red)
	// 2: Snake body (green)
	// 3: Snake head (bright green)
	w4.PALETTE[0] = 0x000000 // Black - background
	w4.PALETTE[1] = 0xB01262 // Red (FC $14) - fruit
	w4.PALETTE[2] = 0x008900 // Green (FC $1A) - body
	w4.PALETTE[3] = 0x56D522 // Bright green (FC $2A) - head/leaf

	snake.Reset()
}

//go:export update
func update() {
	frameCount++

	input()

	if frameCount%15 == 0 {
		snake.Update()

		// Check death
		if snake.IsDead() {
			// Death sound (low rumble with frequency sweep)
			w4.Tone(
				w4.ToneFrequency(200, 50),         // sweep 200Hz -> 50Hz
				w4.ToneDuration(0, 0, 30, 0),      // sustain 30 frames
				w4.ToneVolume(80, 0),              // volume 80
				w4.ToneFlags(w4.TONE_NOISE, 0, 0), // noise channel
			)
			snake.Reset()
		}

		// Check fruit collision
		if snake.Body[0] == fruit {
			// Eat sound (high chirp with upward sweep)
			w4.Tone(
				w4.ToneFrequency(800, 1200),        // sweep 800Hz -> 1200Hz
				w4.ToneDuration(0, 0, 8, 0),        // sustain 8 frames
				w4.ToneVolume(60, 0),               // volume 60
				w4.ToneFlags(w4.TONE_PULSE1, 0, 0), // pulse1 channel
			)
			snake.Body = append(snake.Body, snake.Body[len(snake.Body)-1])
			if rnd != nil {
				fruit.X = rnd(GRID_WIDTH)
				fruit.Y = rnd(GRID_HEIGHT)
			}
		}
	}

	// Clear screen (fill=1 black)
	w4.SetFillColor(1)
	w4.Rect(0, 0, 256, 240)

	// Draw snake
	snake.Draw()

	// Draw apple
	// Sprite colors: 0=transparent, 1=red, 2=leaf(green), 3=stem(green)
	w4.SetColors(0, 2, 4, 4)
	w4.Blit(&appleSprite[0], fruit.X*CELL_SIZE, fruit.Y*CELL_SIZE, 16, 16, w4.BLIT_2BPP)
}
