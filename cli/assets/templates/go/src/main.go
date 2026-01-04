// ============================================================================
// FC PICO WASM-4 Template (256x240)
// ============================================================================
//
// Controls:
//   - Arrow keys: Move
//   - A key: Button 1 (FC A button)
//   - B key: Button 2 (FC B button)
//
// FC Palette:
//   Use w4.SetPaletteFC() with w4.FC_* constants for exact Famicom colors.
//   Available hues: GREY, AZURE, BLUE, VIOLET, MAGENTA, ROSE, RED,
//                   ORANGE, TAN, OLIVE, GREEN, TEAL, CYAN
//   Brightness levels: _DARK, _MEDIUM, _LIGHT, _PALE
//   Special: FC_BLACK, FC_WHITE, FC_WHITE_PALE
//
// ============================================================================

package main

import "cart/w4"

// Required: Export getFamicomMode for FC PICO mode detection
//
//go:export getFamicomMode
func getFamicomMode() uint32 {
	return 1 // This game uses Famicom mode (256x240)
}

// Smiley face sprite (8x8, 1BPP)
var smiley = [8]byte{
	0b11000011,
	0b10000001,
	0b00100100,
	0b00100100,
	0b00000000,
	0b00100100,
	0b10011001,
	0b11000011,
}

// Game state
var playerX int = 124
var playerY int = 116
var frameCount uint32 = 0
var prevGamepad uint8 = 0
var playerColor uint16 = 4 // Current sprite color (2-4, skip 1=background)

//go:export start
func start() {
	// Set FC palette directly (recommended for accurate colors on Famicom)
	// Uses FC palette indices instead of RGB conversion
	w4.SetPaletteFC(
		w4.FC_AZURE_DARK,  // Background (dark blue)
		w4.FC_GREEN_LIGHT, // Color 1 (bright green)
		w4.FC_WHITE,       // Color 2 (white)
		w4.FC_RED_LIGHT,   // Color 3 (bright red)
	)

	// Alternative: Use RGB palette (will be converted to nearest FC colors)
	// w4.PALETTE[0] = 0x1a1a2e  // Background
	// w4.PALETTE[1] = 0x86c06c  // Color 1
	// w4.PALETTE[2] = 0xe0f8cf  // Color 2
	// w4.PALETTE[3] = 0xf8746d  // Color 3
}

//go:export update
func update() {
	frameCount++

	// --- INPUT ---
	gamepad := *w4.GAMEPAD1
	justPressed := gamepad & ^prevGamepad

	if gamepad&w4.BUTTON_LEFT != 0 {
		playerX -= 2
	}
	if gamepad&w4.BUTTON_RIGHT != 0 {
		playerX += 2
	}
	if gamepad&w4.BUTTON_UP != 0 {
		playerY -= 2
	}
	if gamepad&w4.BUTTON_DOWN != 0 {
		playerY += 2
	}

	// Button 1 (A): Change color with sound
	if justPressed&w4.BUTTON_1 != 0 {
		playerColor = (playerColor % 3) + 2 // Cycle 2-4 (skip background)
		// Play a happy ascending tone
		w4.Tone(
			w4.ToneFrequency(440, 880),   // freq1=440Hz -> freq2=880Hz
			w4.ToneDuration(0, 0, 5, 10), // sustain=5, release=10 frames
			w4.ToneVolume(80, 0),         // volume
			w4.ToneFlags(w4.TONE_PULSE1, 0, 0),
		)
	}

	// Button 2 (B): Play a different sound
	if justPressed&w4.BUTTON_2 != 0 {
		// Play a lower descending tone
		w4.Tone(
			w4.ToneFrequency(330, 220),  // freq1=330Hz -> freq2=220Hz
			w4.ToneDuration(0, 0, 8, 8), // sustain=8, release=8 frames
			w4.ToneVolume(70, 0),        // volume
			w4.ToneFlags(w4.TONE_TRIANGLE, 0, 0),
		)
	}

	prevGamepad = gamepad

	// Keep player in bounds (256x240)
	if playerX < 0 {
		playerX = 0
	}
	if playerX > 248 {
		playerX = 248
	}
	if playerY < 0 {
		playerY = 0
	}
	if playerY > 232 {
		playerY = 232
	}

	// --- DRAW ---

	// Clear background
	w4.SetFillColor(1)
	w4.Rect(0, 0, 256, 240)

	// Draw title
	w4.SetFillColor(4)
	w4.Text("FC PICO WASM-4", 64, 8)

	// Draw player sprite with current color
	w4.SetFillColor(playerColor)
	w4.Blit(&smiley[0], playerX, playerY, 8, 8, w4.BLIT_1BPP)

	// Draw instructions
	w4.SetFillColor(3)
	w4.Text("Arrow keys: Move", 72, 200)
	w4.Text("A: Color  B: Sound", 64, 216)

	// --- 3D EXAMPLE (uncomment to enable) ---
	// w4.Draw3dSetPerspective(30.0, 0.1, 200.0)
	// w4.Draw3dSetCamera(0, 10, -15, 0, 0, 0, 0, 1, 0)
	// w4.Draw3dCube(0, 0, 0, 0, frameCount, 0, 1.0, 3)
	// w4.Flush3d()
}
