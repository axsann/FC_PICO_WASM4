// ============================================================================
// Cube Collect - FC PICO WASM-4 3D Tutorial Game (Go version)
// ============================================================================
//
// A simple 3D game tutorial for FC PICO.
// Collect the orange cubes with your green player cube!
//
// Controls:
//   - Arrow keys: Move the player
//   - The player automatically rotates
//
// 3D Coordinate System:
//   - X axis: Left (-) / Right (+)
//   - Y axis: Down (-) / Up (+)
//   - Z axis: Toward camera (-) / Away from camera (+)
//
// The camera is positioned above and behind the play area,
// looking down at the origin (0, 0, 0).
//
// ============================================================================

package main

import (
	"cart/w4"
	"math"
)

// ============================================================================
// FC PICO Mode Detection (required export)
// ============================================================================

//go:export getFamicomMode
func getFamicomMode() uint32 {
	return 1 // This game uses Famicom mode (256x240)
}

// ============================================================================
// Game Settings - Adjust these to change game behavior!
// ============================================================================

const PLAYER_SPEED float32 = 0.15     // How fast the player moves
const WORLD_SIZE float32 = 7.0        // Play area boundary (-7 to +7)
const NUM_ITEMS int = 5               // Number of collectible cubes
const COLLECT_DISTANCE float32 = 1.44 // How close to collect an item (squared)

// ============================================================================
// Color Palette (4 colors: index 0-3)
// ============================================================================
// FC PICO uses a 4-color palette. Colors are converted to FC's 64-color palette.
//
// 3D color format: (shadeColor << 4) | brightColor
//   - Lower 4 bits: bright color (palette index 0-3)
//   - Upper 4 bits: shade color (palette index 0-3)
//   Example: 0x12 = bright is index 2, shade is index 1
//
// FC Palette reference:
//   0x57A5FF (bright blue), 0x56D522 (bright green), 0xDE9020 (orange)

const COLOR_BACKGROUND uint32 = 0x1904AC // Deep purple-blue - index 0
const COLOR_GRID uint32 = 0x57A5FF       // Bright blue - index 1
const COLOR_PLAYER uint32 = 0x56D522     // Bright green - index 2
const COLOR_ITEM uint32 = 0xDE9020       // Orange - index 3

// ============================================================================
// Game State Variables
// ============================================================================

// Player state
var playerX float32 = 0.0  // Player X position (left/right)
var playerZ float32 = 0.0  // Player Z position (forward/back)
var playerAngle uint32 = 0 // Player rotation (0-255 = 0-360 degrees)

// Item state (arrays for multiple items)
var itemX [NUM_ITEMS]float32
var itemZ [NUM_ITEMS]float32
var itemActive [NUM_ITEMS]bool
var itemAngle uint32 = 0 // Shared rotation for all items

// Game state
var score int32 = 0
var frameCount uint32 = 0 // Counts frames (60 per second)

// Random number generator
var rngState uint32 = 12345

// ============================================================================
// Random Number Generator
// ============================================================================

// Simple xorshift RNG
func random() float32 {
	rngState ^= rngState << 13
	rngState ^= rngState >> 17
	rngState ^= rngState << 5
	return float32(rngState&0xFFFF) / 65536.0
}

// ============================================================================
// Initialization Functions
// ============================================================================

// Place all items at random positions
func initItems() {
	for i := 0; i < NUM_ITEMS; i++ {
		respawnItem(i)
	}
}

// Place a single item at a random position
func respawnItem(index int) {
	// Random position within play area (-6 to +6)
	itemX[index] = random()*12.0 - 6.0
	itemZ[index] = random()*12.0 - 6.0
	itemActive[index] = true
}

// ============================================================================
// Update Functions (called every frame)
// ============================================================================

// Handle player input and movement
func updatePlayer() {
	// Read gamepad state
	gamepad := *w4.GAMEPAD1

	// Move left/right (camera looks from behind, so X is flipped)
	if gamepad&w4.BUTTON_LEFT != 0 {
		playerX += PLAYER_SPEED
	}
	if gamepad&w4.BUTTON_RIGHT != 0 {
		playerX -= PLAYER_SPEED
	}

	// Move forward/back (up key = move away from camera)
	if gamepad&w4.BUTTON_UP != 0 {
		playerZ += PLAYER_SPEED
	}
	if gamepad&w4.BUTTON_DOWN != 0 {
		playerZ -= PLAYER_SPEED
	}

	// Keep player within world bounds
	if playerX < -WORLD_SIZE {
		playerX = -WORLD_SIZE
	}
	if playerX > WORLD_SIZE {
		playerX = WORLD_SIZE
	}
	if playerZ < -WORLD_SIZE {
		playerZ = -WORLD_SIZE
	}
	if playerZ > WORLD_SIZE {
		playerZ = WORLD_SIZE
	}

	// Rotate player (0-255 wraps around)
	playerAngle = (playerAngle + 2) % 256
}

// Update items: check collection and respawn
func updateItems() {
	// Rotate all items
	itemAngle = (itemAngle + 3) % 256

	// Check if player collected any items
	for i := 0; i < NUM_ITEMS; i++ {
		if !itemActive[i] {
			continue // Skip inactive items
		}

		// Calculate distance to player (squared, no sqrt needed)
		dx := itemX[i] - playerX
		dz := itemZ[i] - playerZ
		distSquared := dx*dx + dz*dz

		// Check if close enough to collect
		if distSquared < COLLECT_DISTANCE {
			itemActive[i] = false // Deactivate item
			score += 100          // Add points

			// Play collection sound
			// tone(frequency, duration, volume, flags)
			// frequency: start | (end << 16) for sweep
			w4.Tone(
				w4.ToneFrequency(600, 900),          // sweep 600Hz -> 900Hz
				w4.ToneDuration(0, 0, 10, 0),        // sustain 10 frames
				w4.ToneVolume(50, 0),                // volume 50
				w4.ToneFlags(w4.TONE_PULSE1, 0, 0),  // pulse1 channel
			)
		}
	}

	// Respawn inactive items after a delay
	// (frameCount % 128 == 0) triggers every ~2 seconds at 60fps
	if frameCount%128 == 0 {
		for i := 0; i < NUM_ITEMS; i++ {
			if !itemActive[i] {
				respawnItem(i)
			}
		}
	}
}

// ============================================================================
// Draw Functions
// ============================================================================

// Draw floor grid using 3D points
func drawFloor() {
	// Draw dots at regular intervals to show the floor
	for x := -8; x <= 8; x += 2 {
		for z := -8; z <= 8; z += 2 {
			// draw3dPoint(x, y, z, color)
			// y=0 means on the floor
			// Points don't use dithering, so just use palette index directly
			w4.Draw3dPoint(float32(x), 0.0, float32(z), 1) // shade color
		}
	}
}

// Draw the player cube
func drawPlayer() {
	// draw3dCube(x, y, z, angleX, angleY, angleZ, scale, color)
	// - Position: (playerX, 0.6, playerZ) - slightly above floor
	// - Rotation: only Y-axis rotation (spinning)
	// - Scale: 0.5 (half size)
	// - Color format: (shadeColor << 4) | brightColor
	w4.Draw3dCube(
		playerX,
		0.6,
		playerZ,
		0,
		playerAngle,
		0,
		0.5,
		2, // Same as Zig version
	)
}

// Draw all collectible items
func drawItems() {
	for i := 0; i < NUM_ITEMS; i++ {
		if !itemActive[i] {
			continue // Skip inactive items
		}

		// Floating animation using sine wave
		// sin() returns -1 to 1, so floatY goes from 0.5 to 1.1
		phase := float32(frameCount+uint32(i)*30) * 0.1
		floatY := float32(0.8) + float32(math.Sin(float64(phase)))*0.3

		// Draw cube with tumbling rotation
		// Color format: (shadeColor << 4) | brightColor
		w4.Draw3dCube(
			itemX[i],
			floatY,
			itemZ[i],
			itemAngle,
			itemAngle*2,
			0,
			0.4,
			3, // Same as Zig version
		)
	}
}

// Draw 2D UI elements on top of 3D scene
func drawUI() {
	// IMPORTANT: Call flush3d() before 2D drawing!
	// This commits 3D rendering and allows 2D to draw on top.
	w4.Flush3d()

	// Draw score (top-left)
	// DRAW_COLORS uses palette indices (1-4, where 0 = transparent)
	w4.SetFillColor(4) // Color 4 = orange
	w4.Text("SCORE:", 8, 8)

	// Draw score value
	w4.TextInt(score, 64, 8)

	// Draw instructions (bottom)
	w4.SetFillColor(3) // Color 3 = green
	w4.Text("COLLECT THE CUBES!", 8, 220)
}

// ============================================================================
// WASM-4 Entry Points
// ============================================================================

// Called once at game start
//
//go:export start
func start() {
	w4.PALETTE[0] = COLOR_BACKGROUND
	w4.PALETTE[1] = COLOR_GRID
	w4.PALETTE[2] = COLOR_PLAYER
	w4.PALETTE[3] = COLOR_ITEM

	// Setup 3D camera
	// Perspective: field of view, near plane, far plane
	w4.Draw3dSetPerspective(30.0, 0.1, 200.0)

	// Camera position and orientation
	// Eye: where the camera is (above and behind the play area)
	// Center: what the camera looks at (origin)
	// Up: which direction is "up" (Y axis)
	w4.Draw3dSetCamera(
		0.0, 26.0, -20.0, // Eye position
		0.0, 0.0, 0.0, // Look at point
		0.0, 1.0, 0.0, // Up vector
	)

	// Set light direction (for shading)
	w4.Draw3dSetLight(1.0, 0.0, 0.5)

	// Initialize items
	initItems()
}

// Called every frame (60 times per second)
//
//go:export update
func update() {
	frameCount++

	// --- UPDATE PHASE ---
	updatePlayer()
	updateItems()

	// --- DRAW PHASE ---

	// Clear screen with background color
	w4.SetFillColor(1) // Color 1 = background
	w4.Rect(0, 0, 256, 240)

	// Draw 3D objects (order matters for depth!)
	drawFloor()  // Draw floor first (behind everything)
	drawItems()  // Draw items
	drawPlayer() // Draw player last (on top if same depth)

	// Draw 2D UI on top of everything
	drawUI()
}
