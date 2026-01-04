//
// WASM-4: https://wasm4.org/docs
// Extended for FC PICO 3D Drawing (256x240 Famicom mode)
// Version: v2026.01.10
//

package w4

import "unsafe"

// ============================================================================
// Platform Constants (FC PICO Mode: 256x240)
// ============================================================================

const SCREEN_WIDTH int = 256
const SCREEN_HEIGHT int = 240
const FONT_SIZE int = 8
const FRAMEBUFFER_SIZE int = 15360 // 256 * 240 / 4 (2bpp)

// ============================================================================
// Memory Addresses
// ============================================================================

var PALETTE = (*[4]uint32)(unsafe.Pointer(uintptr(0x04)))
var DRAW_COLORS = (*uint16)(unsafe.Pointer(uintptr(0x14)))
var GAMEPAD1 = (*uint8)(unsafe.Pointer(uintptr(0x16)))
var GAMEPAD2 = (*uint8)(unsafe.Pointer(uintptr(0x17)))
var GAMEPAD3 = (*uint8)(unsafe.Pointer(uintptr(0x18)))
var GAMEPAD4 = (*uint8)(unsafe.Pointer(uintptr(0x19)))
var MOUSE_X = (*int16)(unsafe.Pointer(uintptr(0x1a)))
var MOUSE_Y = (*int16)(unsafe.Pointer(uintptr(0x1c)))
var MOUSE_BUTTONS = (*uint8)(unsafe.Pointer(uintptr(0x1e)))
var SYSTEM_FLAGS = (*uint8)(unsafe.Pointer(uintptr(0x1f)))
var FC_PALETTE_ADDR = (*[4]uint8)(unsafe.Pointer(uintptr(0x20)))
var FC_PALETTE_FLAG = (*uint8)(unsafe.Pointer(uintptr(0x24)))
var FRAMEBUFFER = (*[15360]uint8)(unsafe.Pointer(uintptr(0xa0)))

// ============================================================================
// Button Constants
// ============================================================================

const BUTTON_1 byte = 1
const BUTTON_2 byte = 2
const BUTTON_LEFT byte = 16
const BUTTON_RIGHT byte = 32
const BUTTON_UP byte = 64
const BUTTON_DOWN byte = 128

const MOUSE_LEFT byte = 1
const MOUSE_RIGHT byte = 2
const MOUSE_MIDDLE byte = 4

const SYSTEM_PRESERVE_FRAMEBUFFER byte = 1
const SYSTEM_HIDE_GAMEPAD_OVERLAY byte = 2

// ============================================================================
// FC (Famicom/NES) Palette Constants
// ============================================================================
// Naming format: FC_[HUE]_[BRIGHTNESS]
// Brightness levels: DARK ($0x), MEDIUM ($1x), LIGHT ($2x), PALE ($3x)

// Black and White
const FC_BLACK uint8 = 0x0F
const FC_WHITE uint8 = 0x20
const FC_WHITE_PALE uint8 = 0x30

// Grey
const FC_GREY_DARK uint8 = 0x00
const FC_GREY_MEDIUM uint8 = 0x10
const FC_GREY_LIGHT uint8 = 0x2D
const FC_GREY_PALE uint8 = 0x3D

// Azure (Dark Blue-Violet)
const FC_AZURE_DARK uint8 = 0x01
const FC_AZURE_MEDIUM uint8 = 0x11
const FC_AZURE_LIGHT uint8 = 0x21
const FC_AZURE_PALE uint8 = 0x31

// Blue
const FC_BLUE_DARK uint8 = 0x02
const FC_BLUE_MEDIUM uint8 = 0x12
const FC_BLUE_LIGHT uint8 = 0x22
const FC_BLUE_PALE uint8 = 0x32

// Violet
const FC_VIOLET_DARK uint8 = 0x03
const FC_VIOLET_MEDIUM uint8 = 0x13
const FC_VIOLET_LIGHT uint8 = 0x23
const FC_VIOLET_PALE uint8 = 0x33

// Magenta
const FC_MAGENTA_DARK uint8 = 0x04
const FC_MAGENTA_MEDIUM uint8 = 0x14
const FC_MAGENTA_LIGHT uint8 = 0x24
const FC_MAGENTA_PALE uint8 = 0x34

// Rose (Pink-Red)
const FC_ROSE_DARK uint8 = 0x05
const FC_ROSE_MEDIUM uint8 = 0x15
const FC_ROSE_LIGHT uint8 = 0x25
const FC_ROSE_PALE uint8 = 0x35

// Red
const FC_RED_DARK uint8 = 0x06
const FC_RED_MEDIUM uint8 = 0x16
const FC_RED_LIGHT uint8 = 0x26
const FC_RED_PALE uint8 = 0x36

// Orange
const FC_ORANGE_DARK uint8 = 0x07
const FC_ORANGE_MEDIUM uint8 = 0x17
const FC_ORANGE_LIGHT uint8 = 0x27
const FC_ORANGE_PALE uint8 = 0x37

// Tan (Yellow-Orange / Brown)
const FC_TAN_DARK uint8 = 0x08
const FC_TAN_MEDIUM uint8 = 0x18
const FC_TAN_LIGHT uint8 = 0x28
const FC_TAN_PALE uint8 = 0x38

// Olive (Yellow-Green)
const FC_OLIVE_DARK uint8 = 0x09
const FC_OLIVE_MEDIUM uint8 = 0x19
const FC_OLIVE_LIGHT uint8 = 0x29
const FC_OLIVE_PALE uint8 = 0x39

// Green
const FC_GREEN_DARK uint8 = 0x0A
const FC_GREEN_MEDIUM uint8 = 0x1A
const FC_GREEN_LIGHT uint8 = 0x2A
const FC_GREEN_PALE uint8 = 0x3A

// Teal (Cyan-Green)
const FC_TEAL_DARK uint8 = 0x0B
const FC_TEAL_MEDIUM uint8 = 0x1B
const FC_TEAL_LIGHT uint8 = 0x2B
const FC_TEAL_PALE uint8 = 0x3B

// Cyan
const FC_CYAN_DARK uint8 = 0x0C
const FC_CYAN_MEDIUM uint8 = 0x1C
const FC_CYAN_LIGHT uint8 = 0x2C
const FC_CYAN_PALE uint8 = 0x3C

// ============================================================================
// FC Palette Functions
// ============================================================================

// Set palette using FC palette indices directly.
// Bypasses RGB->FC conversion for exact color matching.
//
//go:wasmimport env setPaletteFC
func setPaletteFC(fc0 uint32, fc1 uint32, fc2 uint32, fc3 uint32)

// SetPaletteFC sets palette using FC palette indices directly.
func SetPaletteFC(fc0 uint8, fc1 uint8, fc2 uint8, fc3 uint8) {
	setPaletteFC(uint32(fc0), uint32(fc1), uint32(fc2), uint32(fc3))
}

// Reset to standard RGB palette mode.
//
//go:wasmimport env setPaletteRGB
func SetPaletteRGB()

// ============================================================================
// 2D Drawing Functions (WASM-4 Standard)
// ============================================================================

// Copies pixels to the framebuffer.
//
//go:wasmimport env blit
func blit(sprite *byte, x int32, y int32, width uint32, height uint32, flags uint32)

// Blit copies pixels to the framebuffer.
func Blit(sprite *byte, x int, y int, width int, height int, flags uint32) {
	blit(sprite, int32(x), int32(y), uint32(width), uint32(height), flags)
}

// Copies a subregion within a larger sprite atlas to the framebuffer.
//
//go:wasmimport env blitSub
func blitSub(sprite *byte, x int32, y int32, width uint32, height uint32,
	srcX uint32, srcY uint32, stride int32, flags uint32)

// BlitSub copies a subregion within a larger sprite atlas to the framebuffer.
func BlitSub(sprite *byte, x int, y int, width int, height int,
	srcX int, srcY int, stride int, flags uint32) {
	blitSub(sprite, int32(x), int32(y), uint32(width), uint32(height),
		uint32(srcX), uint32(srcY), int32(stride), flags)
}

const BLIT_1BPP uint32 = 0
const BLIT_2BPP uint32 = 1
const BLIT_FLIP_X uint32 = 2
const BLIT_FLIP_Y uint32 = 4
const BLIT_ROTATE uint32 = 8

// Draws a line between two points.
//
//go:wasmimport env line
func line(x1 int32, y1 int32, x2 int32, y2 int32)

// Line draws a line between two points.
func Line(x1 int, y1 int, x2 int, y2 int) {
	line(int32(x1), int32(y1), int32(x2), int32(y2))
}

// Draws a horizontal line.
//
//go:wasmimport env hline
func hline(x int32, y int32, length uint32)

// HLine draws a horizontal line.
func HLine(x int, y int, length int) {
	hline(int32(x), int32(y), uint32(length))
}

// Draws a vertical line.
//
//go:wasmimport env vline
func vline(x int32, y int32, length uint32)

// VLine draws a vertical line.
func VLine(x int, y int, length int) {
	vline(int32(x), int32(y), uint32(length))
}

// Draws an oval (or circle).
//
//go:wasmimport env oval
func oval(x int32, y int32, width uint32, height uint32)

// Oval draws an oval (or circle).
func Oval(x int, y int, width int, height int) {
	oval(int32(x), int32(y), uint32(width), uint32(height))
}

// Draws a rectangle.
//
//go:wasmimport env rect
func rect(x int32, y int32, width uint32, height uint32)

// Rect draws a rectangle.
func Rect(x int, y int, width int, height int) {
	rect(int32(x), int32(y), uint32(width), uint32(height))
}

// Draws text using the built-in system font.
//
//go:wasmimport env textUtf8
func textUtf8(text *byte, length int32, x int32, y int32)

// Text draws text at the given position.
func Text(text string, x int, y int) {
	textUtf8(unsafe.StringData(text), int32(len(text)), int32(x), int32(y))
}

// TextInt draws an integer value at the given position.
// Uses a shared buffer internally - no heap allocation.
var textIntBuf [16]byte

func TextInt(value int32, x int, y int) {
	if value == 0 {
		textIntBuf[0] = '0'
		textUtf8(&textIntBuf[0], 1, int32(x), int32(y))
		return
	}

	i := len(textIntBuf) - 1
	v := value
	negative := false

	if v < 0 {
		negative = true
		v = -v
	}

	for v > 0 {
		textIntBuf[i] = byte('0' + v%10)
		v /= 10
		i--
	}

	if negative {
		textIntBuf[i] = '-'
		i--
	}

	textUtf8(&textIntBuf[i+1], int32(len(textIntBuf)-i-1), int32(x), int32(y))
}

// ============================================================================
// Sound Functions
// ============================================================================

// Plays a sound tone.
//
//go:wasmimport env tone
func Tone(frequency uint32, duration uint32, volume uint32, flags uint32)

const TONE_PULSE1 uint32 = 0
const TONE_PULSE2 uint32 = 1
const TONE_TRIANGLE uint32 = 2
const TONE_NOISE uint32 = 3
const TONE_MODE1 uint32 = 0  // 12.5%
const TONE_MODE2 uint32 = 4  // 25%
const TONE_MODE3 uint32 = 8  // 50%
const TONE_MODE4 uint32 = 12 // 75%
const TONE_PAN_LEFT uint32 = 16
const TONE_PAN_RIGHT uint32 = 32

// ============================================================================
// Tone Helper Functions
// ============================================================================

// Build frequency parameter for Tone().
// freq1: Start frequency in Hz
// freq2: End frequency in Hz (0 = no sweep)
func ToneFrequency(freq1 int, freq2 int) uint32 {
	return uint32(freq1) | (uint32(freq2) << 16)
}

// Build duration parameter for Tone() using ADSR envelope.
// All values are in frames (60 frames = 1 second).
func ToneDuration(attack int, decay int, sustain int, release int) uint32 {
	return (uint32(attack) << 24) | (uint32(decay) << 16) | uint32(sustain) | (uint32(release) << 8)
}

// Build volume parameter for Tone().
// volume: Sustain volume (0-100)
// peak: Peak volume for attack (0-100, 0 = same as volume)
func ToneVolume(volume int, peak int) uint32 {
	return uint32(volume) | (uint32(peak) << 8)
}

// Build flags parameter for Tone().
func ToneFlags(channel uint32, mode uint32, pan uint32) uint32 {
	return channel | mode | pan
}

// ============================================================================
// Storage Functions
// ============================================================================

// Reads up to `size` bytes from persistent storage into the pointer `destPtr`.
//
//go:wasmimport env diskr
func DiskR(ptr unsafe.Pointer, count uint32) uint32

// Writes up to `size` bytes from the pointer `srcPtr` into persistent storage.
//
//go:wasmimport env diskw
func DiskW(src unsafe.Pointer, count uint32) uint32

// ============================================================================
// Debug Functions
// ============================================================================

// Prints a message to the debug console.
//
//go:wasmimport env traceUtf8
func traceUtf8(text *byte, length int32)

// Trace prints a message to the debug console.
func Trace(str string) {
	traceUtf8(unsafe.StringData(str), int32(len(str)))
}

// ============================================================================
// 3D Drawing Functions (FC PICO Extended - ArduinoGL)
// ============================================================================

// Draw a 3D model from vertex data.
// modelData: Pointer to float array (9 floats per triangle)
// polygonCount: Number of triangles
// colorData: Pointer to color data (1 byte per triangle), or nil
// x, y, z: World position
// angleX, angleY, angleZ: Rotation (0-255 = 0-360 degrees)
// scale: Scale factor
// color: Default color (1-4)
//
//go:wasmimport env draw3d
func Draw3d(modelData *float32, polygonCount uint32, colorData *uint8,
	x float32, y float32, z float32,
	angleX uint32, angleY uint32, angleZ uint32,
	scale float32, color uint32)

// Draw a 3D cube.
// x, y, z: World position
// angleX, angleY, angleZ: Rotation (0-255 = 0-360 degrees)
// scale: Scale factor
// color: Color (1-4)
//
//go:wasmimport env draw3dCube
func Draw3dCube(x float32, y float32, z float32,
	angleX uint32, angleY uint32, angleZ uint32,
	scale float32, color uint32)

// Draw a 3D point (for stars, particles).
// x, y, z: World position
// color: Color (1-4)
//
//go:wasmimport env draw3dPoint
func Draw3dPoint(x float32, y float32, z float32, color uint32)

// Flush 3D rendering to framebuffer.
// Call this after 3D drawing to allow 2D drawing on top.
//
//go:wasmimport env flush3d
func Flush3d()

// Set perspective projection.
// fov: Field of view in degrees
// nearPlane: Near clipping plane
// farPlane: Far clipping plane
//
//go:wasmimport env draw3dSetPerspective
func Draw3dSetPerspective(fov float32, nearPlane float32, farPlane float32)

// Set camera position and orientation.
// eyeX, eyeY, eyeZ: Camera position
// centerX, centerY, centerZ: Look-at target
// upX, upY, upZ: Up vector
//
//go:wasmimport env draw3dSetCamera
func Draw3dSetCamera(eyeX float32, eyeY float32, eyeZ float32,
	centerX float32, centerY float32, centerZ float32,
	upX float32, upY float32, upZ float32)

// Set light direction.
// x, y, z: Light direction vector
//
//go:wasmimport env draw3dSetLight
func Draw3dSetLight(x float32, y float32, z float32)

// Draw a 16x16 sprite in 3D space.
// The sprite is composed of 4 CHR tiles (2x2 grid).
// chrNo: CHR number for top-left tile
// sprData: Pointer to CHR data (4096 bytes = 256 CHRs, 16 bytes each)
// x, y, z: World position
// color: Color (1-4)
//
//go:wasmimport env draw3dSprite16
func Draw3dSprite16(chrNo uint32, sprData *uint8,
	x float32, y float32, z float32, color uint32)

// Draw an 8x8 sprite in 3D space.
// chrNo: CHR number
// sprData: Pointer to CHR data
// x, y, z: World position
// color: Color (1-4)
//
//go:wasmimport env draw3dSprite8
func Draw3dSprite8(chrNo uint32, sprData *uint8,
	x float32, y float32, z float32, color uint32)

// Set dithering offset for 3D shading control.
// ditherAdd: Offset value (-15 to +15, negative=brighter, positive=darker)
//
//go:wasmimport env draw3dSetDither
func Draw3dSetDither(ditherAdd int32)

// ============================================================================
// Coordinate Conversion Helpers
// ============================================================================

// Convert game X coordinate to 3D world X.
func GameToWorldX(gameX int) float32 {
	return 0.08 * float32(128-gameX)
}

// Convert game Y coordinate to 3D world Z.
func GameToWorldZ(gameY int) float32 {
	return 0.1 * float32(128-gameY)
}

// ============================================================================
// DRAW_COLORS Helper Functions
// ============================================================================

// Set all 4 draw colors at once.
// For rect/oval/line: c1 = fill, c2 = stroke
// For blit (2BPP): maps sprite colors 0-3 to palette colors
func SetColors(c1 uint16, c2 uint16, c3 uint16, c4 uint16) {
	*DRAW_COLORS = c1 | (c2 << 4) | (c3 << 8) | (c4 << 12)
}

// Set fill color only (no stroke).
func SetFillColor(fill uint16) {
	*DRAW_COLORS = fill
}

// Set fill and stroke colors.
func SetFillStroke(fill uint16, stroke uint16) {
	*DRAW_COLORS = fill | (stroke << 4)
}

// ============================================================================
// NSF API (FC PICO Extension)
// ============================================================================

// Load an NSF file from memory. Returns 1 on success, 0 on failure.
//
//go:wasmimport env nsfLoad
func NsfLoad(data *byte, size uint32) uint32

// Start playing a track (0-based index).
//
//go:wasmimport env nsfPlay
func NsfPlay(track uint32)

// Stop playback.
//
//go:wasmimport env nsfStop
func NsfStop()

// Pause playback.
//
//go:wasmimport env nsfPause
func NsfPause()

// Resume playback.
//
//go:wasmimport env nsfResume
func NsfResume()

// Update NSF playback (call once per frame).
//
//go:wasmimport env nsfUpdate
func NsfUpdate()

// Check if NSF is currently playing. Returns 1 if playing.
//
//go:wasmimport env nsfIsPlaying
func NsfIsPlaying() uint32

// Get the number of tracks in the loaded NSF.
//
//go:wasmimport env nsfTrackCount
func NsfTrackCount() uint32

// Get the current track number (0-based).
//
//go:wasmimport env nsfCurrentTrack
func NsfCurrentTrack() uint32

// Get APU register value (for visualizer).
// reg: 0-23 corresponding to $4000-$4017.
//
//go:wasmimport env nsfGetApuReg
func NsfGetApuReg(reg uint32) uint32
