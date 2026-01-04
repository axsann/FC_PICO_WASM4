// FC PICO Web Runtime - WASM-4 compatible runtime for browser preview
// Supports both standard WASM-4 (160x160) and Famicom mode (256x240)
// Uses native WASM 3D rendering (ArduinoGL compiled to WebAssembly)

// ============================================================================
// Global GL3D Module (loaded asynchronously)
// ============================================================================
let gl3dModule = null;
let gl3dReady = false;

// Load GL3D WASM module
async function loadGL3DModule() {
    if (gl3dReady) return gl3dModule;

    try {
        // createGL3D is defined in gl3d.js (Emscripten output)
        gl3dModule = await createGL3D({
            locateFile: (path) => {
                // Handle both local development and deployed scenarios
                if (path.endsWith('.wasm')) {
                    return path;  // gl3d.wasm should be in same directory
                }
                return path;
            }
        });
        gl3dReady = true;
        console.log('GL3D WASM module loaded successfully');
        return gl3dModule;
    } catch (e) {
        console.error('Failed to load GL3D WASM module:', e);
        throw e;
    }
}

// ============================================================================
// 3D Renderer using WASM (ArduinoGL compiled to WebAssembly)
// ============================================================================

class Renderer3DWASM {
    constructor(runtime) {
        this.runtime = runtime;
        this.width = 256;
        this.height = 240;
        this.initialized = false;
        this.draw3dUsed = false;
        this.frameSynced = false;
    }

    async init() {
        if (this.initialized) return;

        await loadGL3DModule();
        gl3dModule._gl3d_init();
        this.initialized = true;
    }

    setPerspective(fov, near, far) {
        if (!this.initialized) return;
        gl3dModule._gl3d_set_perspective(fov, near, far);
    }

    setCamera(eyeX, eyeY, eyeZ, centerX, centerY, centerZ, upX, upY, upZ) {
        if (!this.initialized) return;
        gl3dModule._gl3d_set_camera(eyeX, eyeY, eyeZ, centerX, centerY, centerZ, upX, upY, upZ);
    }

    setLight(x, y, z) {
        if (!this.initialized) return;
        gl3dModule._gl3d_set_light(x, y, z);
    }

    begin() {
        this.frameSynced = false;
        this.draw3dUsed = false;
    }

    prepareForDraw() {
        if (!this.initialized) return;

        if (!this.frameSynced) {
            // Copy WASM-4 framebuffer to GL3D canvas
            this.syncToGL3D();
            this.frameSynced = true;
        }
        this.draw3dUsed = true;
    }

    syncToGL3D() {
        if (!this.initialized || !this.runtime.framebuffer) return;

        const fb = this.runtime.framebuffer;
        const fbSize = fb.length;

        // Allocate temporary buffer in WASM memory
        const srcPtr = gl3dModule._malloc(fbSize);
        gl3dModule.HEAPU8.set(fb, srcPtr);

        // Copy to GL3D canvas with proper offset
        const offsetX = this.runtime.famicomMode ? 0 : 48;
        const offsetY = this.runtime.famicomMode ? 0 : 40;
        gl3dModule._gl3d_copy_to_framebuffer(srcPtr, this.runtime.width, this.runtime.height, offsetX, offsetY);

        gl3dModule._free(srcPtr);
    }

    syncFromGL3D() {
        if (!this.initialized || !this.runtime.framebuffer) return;

        const fb = this.runtime.framebuffer;
        const fbSize = fb.length;

        // Allocate temporary buffer in WASM memory
        const dstPtr = gl3dModule._malloc(fbSize);

        // Copy from GL3D canvas
        const offsetX = this.runtime.famicomMode ? 0 : 48;
        const offsetY = this.runtime.famicomMode ? 0 : 40;
        gl3dModule._gl3d_copy_from_framebuffer(dstPtr, this.runtime.width, this.runtime.height, offsetX, offsetY);

        // Copy back to JavaScript
        const result = gl3dModule.HEAPU8.subarray(dstPtr, dstPtr + fbSize);
        fb.set(result);

        gl3dModule._free(dstPtr);
    }

    drawCube(x, y, z, angleX, angleY, angleZ, scale, color) {
        this.prepareForDraw();
        if (!this.initialized) return;
        gl3dModule._gl3d_draw_cube(x, y, z, angleX, angleY, angleZ, scale, color);
    }

    drawPoint(x, y, z, color) {
        this.prepareForDraw();
        if (!this.initialized) return;
        gl3dModule._gl3d_draw_point(x, y, z, color);
    }

    drawModel(modelPtr, polygonCount, colorPtr, x, y, z, angleX, angleY, angleZ, scale, color) {
        this.prepareForDraw();
        if (!this.initialized) return;

        // Model data: polygonCount * 3 vertices * 3 floats * 4 bytes = polygonCount * 36 bytes
        const modelSize = polygonCount * 9 * 4;

        // Allocate and copy model data from game WASM memory to GL3D WASM memory
        const modelPtr_gl3d = gl3dModule._malloc(modelSize);
        const gameBytes = this.runtime.bytes;
        gl3dModule.HEAPU8.set(gameBytes.subarray(modelPtr, modelPtr + modelSize), modelPtr_gl3d);

        // Handle color data if provided
        let colorPtr_gl3d = 0;
        if (colorPtr !== 0) {
            colorPtr_gl3d = gl3dModule._malloc(polygonCount);
            gl3dModule.HEAPU8.set(gameBytes.subarray(colorPtr, colorPtr + polygonCount), colorPtr_gl3d);
        }

        // Call the actual model rendering function
        gl3dModule._gl3d_draw_model(modelPtr_gl3d, polygonCount, colorPtr_gl3d, x, y, z, angleX, angleY, angleZ, scale, color);

        // Free allocated memory
        gl3dModule._free(modelPtr_gl3d);
        if (colorPtr_gl3d !== 0) {
            gl3dModule._free(colorPtr_gl3d);
        }
    }

    drawSprite16(chrNo, sprDataPtr, x, y, z, color) {
        this.prepareForDraw();
        if (!this.initialized) return;

        // Sprite data: 16x16 sprite = 4 tiles of 8x8, each tile is 16 bytes = 64 bytes total
        // But we need the full sprite sheet, so copy a reasonable chunk
        const spriteSheetSize = 8192;  // 256 characters * 32 bytes per 8x8 tile (2bpp)

        // Allocate and copy sprite data from game WASM memory to GL3D WASM memory
        const sprPtr_gl3d = gl3dModule._malloc(spriteSheetSize);
        const gameBytes = this.runtime.bytes;
        gl3dModule.HEAPU8.set(gameBytes.subarray(sprDataPtr, sprDataPtr + spriteSheetSize), sprPtr_gl3d);

        // Call the sprite rendering function
        gl3dModule._gl3d_draw_sprite16(chrNo, sprPtr_gl3d, x, y, z, color);

        // Free allocated memory
        gl3dModule._free(sprPtr_gl3d);
    }

    drawSprite8(chrNo, sprDataPtr, x, y, z, color) {
        this.prepareForDraw();
        if (!this.initialized) return;

        // Sprite data: copy sprite sheet
        const spriteSheetSize = 8192;  // 256 characters * 32 bytes per 8x8 tile (2bpp)

        // Allocate and copy sprite data from game WASM memory to GL3D WASM memory
        const sprPtr_gl3d = gl3dModule._malloc(spriteSheetSize);
        const gameBytes = this.runtime.bytes;
        gl3dModule.HEAPU8.set(gameBytes.subarray(sprDataPtr, sprDataPtr + spriteSheetSize), sprPtr_gl3d);

        // Call the sprite rendering function
        gl3dModule._gl3d_draw_sprite8(chrNo, sprPtr_gl3d, x, y, z, color);

        // Free allocated memory
        gl3dModule._free(sprPtr_gl3d);
    }

    setDither(ditherAdd) {
        if (!this.initialized) return;
        gl3dModule._gl3d_set_dither(ditherAdd);
    }

    flush() {
        if (!this.draw3dUsed) return;

        // Copy GL3D canvas back to WASM-4 framebuffer
        this.syncFromGL3D();
        this.frameSynced = false;
    }
}

// Standard WASM-4 dimensions
const WASM4_WIDTH = 160;
const WASM4_HEIGHT = 160;

// Famicom mode dimensions
const FAMICOM_WIDTH = 256;
const FAMICOM_HEIGHT = 240;

const STORAGE_SIZE = 1024;

// Memory layout
const ADDR_PALETTE = 0x04;
const ADDR_DRAW_COLORS = 0x14;
const ADDR_GAMEPAD1 = 0x16;
const ADDR_GAMEPAD2 = 0x17;
const ADDR_GAMEPAD3 = 0x18;
const ADDR_GAMEPAD4 = 0x19;
const ADDR_MOUSE_X = 0x1a;
const ADDR_MOUSE_Y = 0x1c;
const ADDR_MOUSE_BUTTONS = 0x1e;
const ADDR_SYSTEM_FLAGS = 0x1f;
const ADDR_FC_PALETTE = 0x20;      // FC direct palette (4 bytes)
const ADDR_FC_PALETTE_FLAG = 0x24; // FC palette mode flag (1 byte)
const ADDR_FRAMEBUFFER = 0xa0;

// Button flags
const BUTTON_1 = 1;
const BUTTON_2 = 2;
const BUTTON_LEFT = 16;
const BUTTON_RIGHT = 32;
const BUTTON_UP = 64;
const BUTTON_DOWN = 128;

// System flags
const SYSTEM_PRESERVE_FRAMEBUFFER = 1;
const SYSTEM_HIDE_GAMEPAD_OVERLAY = 2;

// Pause flags
const PAUSE_CRASHED = 1;
const PAUSE_MANUAL = 2;

// Default palette (WASM-4 default)
const DEFAULT_PALETTE = [0xe0f8cf, 0x86c06c, 0x306850, 0x071821];

// FC (Famicom/NES) 64-color palette RGB values (2C02 from NESdev Wiki)
// Format: 0xRRGGBB
const FC_PALETTE_RGB = [
    // Row 0 ($0x): Dark colors
    0x626262, 0x001C95, 0x1904AC, 0x42009D,  // 00-03: Grey, Azure, Blue, Violet
    0x61006B, 0x6E0025, 0x650500, 0x491E00,  // 04-07: Magenta, Rose, Red, Orange
    0x223700, 0x004900, 0x004F00, 0x004816,  // 08-0B: Tan, Olive, Green, Teal
    0x00355E, 0x000000, 0x000000, 0x000000,  // 0C-0F: Cyan, Black, Black, Black
    // Row 1 ($1x): Medium colors
    0xABABAB, 0x0C4EDB, 0x3D2EFF, 0x7115F3,  // 10-13
    0x9B0BB9, 0xB01262, 0xA92704, 0x894600,  // 14-17
    0x576600, 0x237F00, 0x008900, 0x008332,  // 18-1B
    0x006D90, 0x000000, 0x000000, 0x000000,  // 1C-1F
    // Row 2 ($2x): Light colors (most saturated)
    0xFFFFFF, 0x57A5FF, 0x8287FF, 0xB46DFF,  // 20-23
    0xDF60FF, 0xF863C6, 0xF8746D, 0xDE9020,  // 24-27
    0xB3AE00, 0x81C800, 0x56D522, 0x3DD36F,  // 28-2B
    0x3EC1C8, 0x4E4E4E, 0x000000, 0x000000,  // 2C-2F
    // Row 3 ($3x): Pale colors
    0xFFFFFF, 0xBEE0FF, 0xCDD4FF, 0xE0CAFF,  // 30-33
    0xF1C4FF, 0xFCC4EF, 0xFDCACD, 0xF5D4AF,  // 34-37
    0xE6DF9C, 0xD3E99A, 0xC2EFA8, 0xB7EFC4,  // 38-3B
    0xB6EAE5, 0xB8B8B8, 0x000000, 0x000000,  // 3C-3F
];

// Font data (8x8, 1bpp, inverted)
const FONT = new Uint8Array([
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xc7, 0xc7, 0xc7, 0xcf, 0xcf, 0xff, 0xcf, 0xff,
    0x93, 0x93, 0x93, 0xff, 0xff, 0xff, 0xff, 0xff,
    0x93, 0x01, 0x93, 0x93, 0x93, 0x01, 0x93, 0xff,
    0xef, 0x83, 0x2f, 0x83, 0xe9, 0x03, 0xef, 0xff,
    0x9d, 0x5b, 0x37, 0xef, 0xd9, 0xb5, 0x73, 0xff,
    0x8f, 0x27, 0x27, 0x8f, 0x25, 0x33, 0x81, 0xff,
    0xcf, 0xcf, 0xcf, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xf3, 0xe7, 0xcf, 0xcf, 0xcf, 0xe7, 0xf3, 0xff,
    0x9f, 0xcf, 0xe7, 0xe7, 0xe7, 0xcf, 0x9f, 0xff,
    0xff, 0x93, 0xc7, 0x01, 0xc7, 0x93, 0xff, 0xff,
    0xff, 0xe7, 0xe7, 0x81, 0xe7, 0xe7, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xcf, 0xcf, 0x9f,
    0xff, 0xff, 0xff, 0x81, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xcf, 0xcf, 0xff,
    0xfd, 0xfb, 0xf7, 0xef, 0xdf, 0xbf, 0x7f, 0xff,
    0xc7, 0xb3, 0x39, 0x39, 0x39, 0x9b, 0xc7, 0xff,
    0xe7, 0xc7, 0xe7, 0xe7, 0xe7, 0xe7, 0x81, 0xff,
    0x83, 0x39, 0xf1, 0xc3, 0x87, 0x1f, 0x01, 0xff,
    0x81, 0xf3, 0xe7, 0xc3, 0xf9, 0x39, 0x83, 0xff,
    0xe3, 0xc3, 0x93, 0x33, 0x01, 0xf3, 0xf3, 0xff,
    0x03, 0x3f, 0x03, 0xf9, 0xf9, 0x39, 0x83, 0xff,
    0xc3, 0x9f, 0x3f, 0x03, 0x39, 0x39, 0x83, 0xff,
    0x01, 0x39, 0xf3, 0xe7, 0xcf, 0xcf, 0xcf, 0xff,
    0x87, 0x3b, 0x1b, 0x87, 0x61, 0x79, 0x83, 0xff,
    0x83, 0x39, 0x39, 0x81, 0xf9, 0xf3, 0x87, 0xff,
    0xff, 0xcf, 0xcf, 0xff, 0xcf, 0xcf, 0xff, 0xff,
    0xff, 0xcf, 0xcf, 0xff, 0xcf, 0xcf, 0x9f, 0xff,
    0xf3, 0xe7, 0xcf, 0x9f, 0xcf, 0xe7, 0xf3, 0xff,
    0xff, 0xff, 0x01, 0xff, 0x01, 0xff, 0xff, 0xff,
    0x9f, 0xcf, 0xe7, 0xf3, 0xe7, 0xcf, 0x9f, 0xff,
    0x83, 0x01, 0x39, 0xf3, 0xc7, 0xff, 0xc7, 0xff,
    0x83, 0x7d, 0x45, 0x55, 0x41, 0x7f, 0x83, 0xff,
    0xc7, 0x93, 0x39, 0x39, 0x01, 0x39, 0x39, 0xff,
    0x03, 0x39, 0x39, 0x03, 0x39, 0x39, 0x03, 0xff,
    0xc3, 0x99, 0x3f, 0x3f, 0x3f, 0x99, 0xc3, 0xff,
    0x07, 0x33, 0x39, 0x39, 0x39, 0x33, 0x07, 0xff,
    0x01, 0x3f, 0x3f, 0x03, 0x3f, 0x3f, 0x01, 0xff,
    0x01, 0x3f, 0x3f, 0x03, 0x3f, 0x3f, 0x3f, 0xff,
    0xc1, 0x9f, 0x3f, 0x31, 0x39, 0x99, 0xc1, 0xff,
    0x39, 0x39, 0x39, 0x01, 0x39, 0x39, 0x39, 0xff,
    0x81, 0xe7, 0xe7, 0xe7, 0xe7, 0xe7, 0x81, 0xff,
    0xf9, 0xf9, 0xf9, 0xf9, 0xf9, 0x39, 0x83, 0xff,
    0x39, 0x33, 0x27, 0x0f, 0x07, 0x23, 0x31, 0xff,
    0x9f, 0x9f, 0x9f, 0x9f, 0x9f, 0x9f, 0x81, 0xff,
    0x39, 0x11, 0x01, 0x01, 0x29, 0x39, 0x39, 0xff,
    0x39, 0x19, 0x09, 0x01, 0x21, 0x31, 0x39, 0xff,
    0x83, 0x39, 0x39, 0x39, 0x39, 0x39, 0x83, 0xff,
    0x03, 0x39, 0x39, 0x39, 0x03, 0x3f, 0x3f, 0xff,
    0x83, 0x39, 0x39, 0x39, 0x21, 0x33, 0x85, 0xff,
    0x03, 0x39, 0x39, 0x31, 0x07, 0x23, 0x31, 0xff,
    0x87, 0x33, 0x3f, 0x83, 0xf9, 0x39, 0x83, 0xff,
    0x81, 0xe7, 0xe7, 0xe7, 0xe7, 0xe7, 0xe7, 0xff,
    0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x83, 0xff,
    0x39, 0x39, 0x39, 0x11, 0x83, 0xc7, 0xef, 0xff,
    0x39, 0x39, 0x29, 0x01, 0x01, 0x11, 0x39, 0xff,
    0x39, 0x11, 0x83, 0xc7, 0x83, 0x11, 0x39, 0xff,
    0x99, 0x99, 0x99, 0xc3, 0xe7, 0xe7, 0xe7, 0xff,
    0x01, 0xf1, 0xe3, 0xc7, 0x8f, 0x1f, 0x01, 0xff,
    0xc3, 0xcf, 0xcf, 0xcf, 0xcf, 0xcf, 0xc3, 0xff,
    0x7f, 0xbf, 0xdf, 0xef, 0xf7, 0xfb, 0xfd, 0xff,
    0x87, 0xe7, 0xe7, 0xe7, 0xe7, 0xe7, 0x87, 0xff,
    0xc7, 0x93, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x01,
    0xef, 0xf7, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0x83, 0xf9, 0x81, 0x39, 0x81, 0xff,
    0x3f, 0x3f, 0x03, 0x39, 0x39, 0x39, 0x83, 0xff,
    0xff, 0xff, 0x81, 0x3f, 0x3f, 0x3f, 0x81, 0xff,
    0xf9, 0xf9, 0x81, 0x39, 0x39, 0x39, 0x81, 0xff,
    0xff, 0xff, 0x83, 0x39, 0x01, 0x3f, 0x83, 0xff,
    0xf1, 0xe7, 0x81, 0xe7, 0xe7, 0xe7, 0xe7, 0xff,
    0xff, 0xff, 0x81, 0x39, 0x39, 0x81, 0xf9, 0x83,
    0x3f, 0x3f, 0x03, 0x39, 0x39, 0x39, 0x39, 0xff,
    0xe7, 0xff, 0xc7, 0xe7, 0xe7, 0xe7, 0x81, 0xff,
    0xf3, 0xff, 0xe3, 0xf3, 0xf3, 0xf3, 0xf3, 0x87,
    0x3f, 0x3f, 0x31, 0x03, 0x07, 0x23, 0x31, 0xff,
    0xc7, 0xe7, 0xe7, 0xe7, 0xe7, 0xe7, 0x81, 0xff,
    0xff, 0xff, 0x03, 0x49, 0x49, 0x49, 0x49, 0xff,
    0xff, 0xff, 0x03, 0x39, 0x39, 0x39, 0x39, 0xff,
    0xff, 0xff, 0x83, 0x39, 0x39, 0x39, 0x83, 0xff,
    0xff, 0xff, 0x03, 0x39, 0x39, 0x03, 0x3f, 0x3f,
    0xff, 0xff, 0x81, 0x39, 0x39, 0x81, 0xf9, 0xf9,
    0xff, 0xff, 0x91, 0x8f, 0x9f, 0x9f, 0x9f, 0xff,
    0xff, 0xff, 0x83, 0x3f, 0x83, 0xf9, 0x03, 0xff,
    0xe7, 0xe7, 0x81, 0xe7, 0xe7, 0xe7, 0xe7, 0xff,
    0xff, 0xff, 0x39, 0x39, 0x39, 0x39, 0x81, 0xff,
    0xff, 0xff, 0x99, 0x99, 0x99, 0xc3, 0xe7, 0xff,
    0xff, 0xff, 0x49, 0x49, 0x49, 0x49, 0x81, 0xff,
    0xff, 0xff, 0x39, 0x01, 0xc7, 0x01, 0x39, 0xff,
    0xff, 0xff, 0x39, 0x39, 0x39, 0x81, 0xf9, 0x83,
    0xff, 0xff, 0x01, 0xe3, 0xc7, 0x8f, 0x01, 0xff,
    0xf3, 0xe7, 0xe7, 0xcf, 0xe7, 0xe7, 0xf3, 0xff,
    0xe7, 0xe7, 0xe7, 0xe7, 0xe7, 0xe7, 0xe7, 0xff,
    0x9f, 0xcf, 0xcf, 0xe7, 0xcf, 0xcf, 0x9f, 0xff,
    0xff, 0xff, 0x8f, 0x45, 0xe3, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0x93, 0x93, 0xff,
]);

class Runtime {
    constructor(canvas, diskName) {
        this.canvas = canvas;
        this.ctx = canvas.getContext('2d');
        this.diskName = diskName;

        // Screen dimensions (will be set after detecting Famicom mode)
        this.width = WASM4_WIDTH;
        this.height = WASM4_HEIGHT;
        this.famicomMode = false;

        // WASM memory (128KB = 2 pages for larger NSF files)
        this.memory = new WebAssembly.Memory({ initial: 2, maximum: 2 });
        this.data = new DataView(this.memory.buffer);
        this.bytes = new Uint8Array(this.memory.buffer);

        // Framebuffer view (will be recreated after mode detection)
        this.framebuffer = null;
        this.drawColors = new Uint16Array(this.memory.buffer, ADDR_DRAW_COLORS, 1);

        // Image data for rendering (will be recreated after mode detection)
        this.imageData = null;

        // Disk storage
        this.diskBuffer = new ArrayBuffer(STORAGE_SIZE);
        this.diskSize = 0;
        this.loadDisk();

        // Audio (NES APU emulation via AudioWorklet)
        this.audioCtx = null;
        this.apuNode = null;
        this.apuReady = false;
        this.useNesApu = true;  // Toggle between NES APU and basic oscillator

        // NSF Player
        this.nsfPlayer = null;
        this.pendingNsfLoad = null;  // {dataPtr, size} - pending load before audio ready

        // State
        this.wasm = null;
        this.running = false;
        this.gamepadState = [0, 0, 0, 0];
        this.pauseState = 0;

        // 3D Renderer (initialized async in load())
        this.renderer3d = null;
    }

    initFramebuffer() {
        const fbSize = (this.width * this.height) >>> 2;
        this.framebuffer = new Uint8Array(this.memory.buffer, ADDR_FRAMEBUFFER, fbSize);
        this.imageData = this.ctx.createImageData(this.width, this.height);

        // Update canvas size
        this.canvas.width = this.width;
        this.canvas.height = this.height;

        this.reset();
    }

    reset(zeroMemory = false) {
        // Zero all memory if requested
        if (zeroMemory) {
            new Uint32Array(this.memory.buffer).fill(0);
        }

        // Clear crashed state
        this.pauseState &= ~PAUSE_CRASHED;

        // Set default palette
        const palette = new Uint32Array(this.memory.buffer, ADDR_PALETTE, 4);
        palette.set(DEFAULT_PALETTE);

        // Set default draw colors
        this.data.setUint16(ADDR_DRAW_COLORS, 0x1203, true);

        // Clear FC palette mode
        this.data.setUint8(ADDR_FC_PALETTE_FLAG, 0);

        // Clear framebuffer
        if (this.framebuffer) {
            this.framebuffer.fill(0);
        }

        // Mouse off screen
        this.data.setInt16(ADDR_MOUSE_X, 0x7fff, true);
        this.data.setInt16(ADDR_MOUSE_Y, 0x7fff, true);
    }

    loadDisk() {
        try {
            const str = localStorage.getItem(this.diskName);
            if (str) {
                const bytes = atob(str);
                const dest = new Uint8Array(this.diskBuffer);
                for (let i = 0; i < bytes.length; i++) {
                    dest[i] = bytes.charCodeAt(i);
                }
                this.diskSize = bytes.length;
            }
        } catch (e) {
            console.error('Error loading disk:', e);
        }
    }

    saveDisk(src, size) {
        try {
            let str = '';
            for (let i = 0; i < size; i++) {
                str += String.fromCharCode(src[i]);
            }
            localStorage.setItem(this.diskName, btoa(str));
        } catch (e) {
            console.error('Error saving disk:', e);
        }
    }

    async load(wasmBuffer) {
        const env = {
            memory: this.memory,
            rect: this.rect.bind(this),
            oval: this.oval.bind(this),
            line: this.line.bind(this),
            hline: this.hline.bind(this),
            vline: this.vline.bind(this),
            text: this.text.bind(this),
            textUtf8: this.textUtf8.bind(this),
            textUtf16: this.textUtf16.bind(this),
            blit: this.blit.bind(this),
            blitSub: this.blitSub.bind(this),
            tone: this.tone.bind(this),
            diskr: this.diskr.bind(this),
            diskw: this.diskw.bind(this),
            trace: this.trace.bind(this),
            traceUtf8: this.traceUtf8.bind(this),
            traceUtf16: this.traceUtf16.bind(this),
            tracef: this.tracef.bind(this),
            // FC Palette API
            setPaletteFC: this.setPaletteFC.bind(this),
            setPaletteRGB: this.setPaletteRGB.bind(this),
            // FC PICO 3D API
            draw3d: this.draw3d.bind(this),
            draw3dCube: this.draw3dCube.bind(this),
            draw3dPoint: this.draw3dPoint.bind(this),
            draw3dBegin: this.draw3dBegin.bind(this),
            flush3d: this.flush3d.bind(this),
            draw3dSetPerspective: this.draw3dSetPerspective.bind(this),
            draw3dSetCamera: this.draw3dSetCamera.bind(this),
            draw3dSetLight: this.draw3dSetLight.bind(this),
            draw3dSprite16: this.draw3dSprite16.bind(this),
            draw3dSprite8: this.draw3dSprite8.bind(this),
            draw3dSetDither: this.draw3dSetDither.bind(this),
            // FC PICO NSF API
            nsfLoad: this.nsfLoad.bind(this),
            nsfPlay: this.nsfPlay.bind(this),
            nsfStop: this.nsfStop.bind(this),
            nsfPause: this.nsfPause.bind(this),
            nsfResume: this.nsfResume.bind(this),
            nsfUpdate: this.nsfUpdate.bind(this),
            nsfIsPlaying: this.nsfIsPlaying.bind(this),
            nsfTrackCount: this.nsfTrackCount.bind(this),
            nsfCurrentTrack: this.nsfCurrentTrack.bind(this),
            nsfGetApuReg: this.nsfGetApuReg.bind(this),
        };

        const module = await WebAssembly.instantiate(wasmBuffer, { env });
        this.wasm = module.instance;

        // Detect Famicom mode by checking for getFamicomMode export
        this.famicomMode = false;
        if (typeof this.wasm.exports.getFamicomMode === 'function') {
            const mode = this.wasm.exports.getFamicomMode();
            this.famicomMode = (mode !== 0);
        }

        // Set dimensions based on mode
        if (this.famicomMode) {
            this.width = FAMICOM_WIDTH;
            this.height = FAMICOM_HEIGHT;
            console.log('Famicom mode: 256x240');
        } else {
            this.width = WASM4_WIDTH;
            this.height = WASM4_HEIGHT;
            console.log('Standard WASM-4 mode: 160x160');
        }

        // Initialize framebuffer with correct size
        this.initFramebuffer();

        // Initialize 3D renderer (WASM-based)
        this.renderer3d = new Renderer3DWASM(this);
        await this.renderer3d.init();

        // Call WASI initialization
        if (typeof this.wasm.exports._start === 'function') {
            this.wasm.exports._start();
        }
        if (typeof this.wasm.exports._initialize === 'function') {
            this.wasm.exports._initialize();
        }
    }

    start() {
        if (typeof this.wasm.exports.start === 'function') {
            this.bluescreenOnError(() => this.wasm.exports.start());
        }
    }

    update() {
        // Don't update if paused/crashed
        if (this.pauseState !== 0) {
            return;
        }

        // Update gamepad state
        for (let i = 0; i < 4; i++) {
            this.data.setUint8(ADDR_GAMEPAD1 + i, this.gamepadState[i]);
        }

        // Clear framebuffer unless preserve flag is set
        if (!(this.data.getUint8(ADDR_SYSTEM_FLAGS) & SYSTEM_PRESERVE_FRAMEBUFFER)) {
            this.framebuffer.fill(0);
        }

        // Reset 3D renderer state for new frame
        if (this.renderer3d) {
            this.renderer3d.begin();
        }

        // Update NSF player (called automatically like FC PICO runtime)
        if (this.nsfPlayer && this.nsfPlayer.isPlaying()) {
            this.nsfPlayer.update();
        }

        if (typeof this.wasm.exports.update === 'function') {
            this.bluescreenOnError(() => this.wasm.exports.update());
        }
    }

    render() {
        const pixels = this.imageData.data;
        const width = this.width;
        const height = this.height;

        // Check if FC direct palette mode is enabled
        const fcPaletteFlag = this.data.getUint8(ADDR_FC_PALETTE_FLAG);
        let colors;

        if (fcPaletteFlag) {
            // FC direct palette mode - use FC palette RGB values
            colors = [
                FC_PALETTE_RGB[this.data.getUint8(ADDR_FC_PALETTE + 0) & 0x3F],
                FC_PALETTE_RGB[this.data.getUint8(ADDR_FC_PALETTE + 1) & 0x3F],
                FC_PALETTE_RGB[this.data.getUint8(ADDR_FC_PALETTE + 2) & 0x3F],
                FC_PALETTE_RGB[this.data.getUint8(ADDR_FC_PALETTE + 3) & 0x3F],
            ];
        } else {
            // Standard WASM-4 RGB palette mode
            const palette = new Uint32Array(this.memory.buffer, ADDR_PALETTE, 4);
            colors = [palette[0], palette[1], palette[2], palette[3]];
        }

        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) {
                const idx = (width * y + x) >>> 2;
                const shift = (x & 0x3) << 1;
                const colorIdx = (this.framebuffer[idx] >>> shift) & 0x3;
                const color = colors[colorIdx];

                const pixelIdx = (y * width + x) * 4;
                pixels[pixelIdx + 0] = (color >>> 16) & 0xff;  // R
                pixels[pixelIdx + 1] = (color >>> 8) & 0xff;   // G
                pixels[pixelIdx + 2] = color & 0xff;           // B
                pixels[pixelIdx + 3] = 255;                    // A
            }
        }

        this.ctx.putImageData(this.imageData, 0, 0);
    }

    bluescreenOnError(fn) {
        try {
            fn();
        } catch (err) {
            console.error('WASM Error:', err);
            const errorText = this.errorToBlueScreenText(err);
            this.blueScreen(errorText);
            throw err;
        }
    }

    errorToBlueScreenText(err) {
        if (err instanceof WebAssembly.RuntimeError) {
            if (err.message.match(/unreachable/i)) {
                return "The cartridge has\nreached a code\nsegment marked as\nunreachable.";
            } else if (err.message.match(/out of bounds/i)) {
                return "The cartridge has\nattempted a memory\naccess that is\nout of bounds.";
            } else if (err.message.match(/integer overflow/i)) {
                return "The cartridge has\ncaused an integer\noverflow error.";
            } else if (err.message.match(/divide by zero/i)) {
                return "The cartridge has\nattempted to divide\nby zero.";
            }
        } else if (err instanceof WebAssembly.LinkError) {
            return "The cartridge has\ntried to import\na missing function.\n\nSee console for\nmore details.";
        } else if (err instanceof WebAssembly.CompileError) {
            return "The cartridge is\ncorrupted.\n\nSee console for\nmore details.";
        }
        return "Unknown error.\n\nSee console for\nmore details.";
    }

    blueScreen(text) {
        this.pauseState |= PAUSE_CRASHED;

        // Blue screen colors
        const BLUE_COLORS = [
            0x1111ee, // blue (background)
            0x86c06c, // green
            0xaaaaaa, // grey
            0xffffff, // white
        ];

        // Set blue screen palette
        const palette = new Uint32Array(this.memory.buffer, ADDR_PALETTE, 4);
        palette.set(BLUE_COLORS);
        this.data.setUint16(ADDR_DRAW_COLORS, 0x1203, true);
        this.data.setUint8(ADDR_FC_PALETTE_FLAG, 0);

        // Clear framebuffer
        this.framebuffer.fill(0);

        // Draw title bar
        const title = " FC PICO ";
        const titleX = Math.floor((this.width - title.length * 8) / 2);
        const titleY = this.famicomMode ? 30 : 20;

        // Draw title background line
        this.data.setUint16(ADDR_DRAW_COLORS, 0x0044, true);
        for (let x = titleX; x < titleX + title.length * 8; x++) {
            this.drawPoint(3, x, titleY - 1);
        }

        // Draw title text (inverted colors)
        this.data.setUint16(ADDR_DRAW_COLORS, 0x0041, true);
        this.drawText(title, titleX, titleY);

        // Draw error message
        this.data.setUint16(ADDR_DRAW_COLORS, 0x0044, true);
        const messageX = this.famicomMode ? 20 : 9;
        const messageY = this.famicomMode ? 80 : 60;
        this.drawText(text, messageX, messageY);

        // Draw reboot hint
        const hintY = this.famicomMode ? 200 : 140;
        this.drawText("Hit R to reboot.", messageX, hintY);

        // Render immediately
        this.render();
    }

    // Helper for bluescreen text drawing (bypasses WASM)
    drawText(str, x, y) {
        let currentX = x;
        for (let i = 0; i < str.length; i++) {
            const c = str.charCodeAt(i);
            if (c === 10) { // newline
                y += 8;
                currentX = x;
                continue;
            }
            if (c >= 32 && c <= 255) {
                this.blitFont(currentX, y, c - 32);
                currentX += 8;
            } else {
                currentX += 8;
            }
        }
    }

    setGamepad(idx, buttons) {
        this.gamepadState[idx] = buttons;
    }

    setMouse(x, y, buttons) {
        this.data.setInt16(ADDR_MOUSE_X, x, true);
        this.data.setInt16(ADDR_MOUSE_Y, y, true);
        this.data.setUint8(ADDR_MOUSE_BUTTONS, buttons);
    }

    togglePause() {
        // Can't toggle if crashed
        if (this.pauseState & PAUSE_CRASHED) {
            return;
        }

        if (this.pauseState & PAUSE_MANUAL) {
            // Resume
            this.pauseState &= ~PAUSE_MANUAL;
            this.resumeAudio();
        } else {
            // Pause and draw overlay
            this.pauseState |= PAUSE_MANUAL;
            this.pauseAudio();
            this.drawPauseOverlay();
        }
    }

    pauseAudio() {
        if (this.audioCtx && this.audioCtx.state === 'running') {
            this.audioCtx.suspend();
        }
    }

    resumeAudio() {
        if (this.audioCtx && this.audioCtx.state === 'suspended') {
            this.audioCtx.resume();
        }
    }

    isPaused() {
        return (this.pauseState & PAUSE_MANUAL) !== 0;
    }

    drawPauseOverlay() {
        // Save current draw colors
        const savedDrawColors = this.data.getUint16(ADDR_DRAW_COLORS, true);

        // Draw semi-transparent overlay by drawing a pattern (darken screen)
        for (let y = 0; y < this.height; y += 2) {
            for (let x = (y % 4 === 0) ? 0 : 1; x < this.width; x += 2) {
                this.drawPoint(0, x, y);
            }
        }

        // Draw "PAUSED" text in center
        const text = "PAUSED";
        const textWidth = text.length * 8;
        const textX = Math.floor((this.width - textWidth) / 2);
        const textY = Math.floor(this.height / 2) - 4;

        // Draw background box
        const boxPadding = 8;
        const boxX = textX - boxPadding;
        const boxY = textY - boxPadding;
        const boxWidth = textWidth + boxPadding * 2;
        const boxHeight = 8 + boxPadding * 2;

        // Fill box with dark color
        for (let py = boxY; py < boxY + boxHeight; py++) {
            for (let px = boxX; px < boxX + boxWidth; px++) {
                if (px >= 0 && px < this.width && py >= 0 && py < this.height) {
                    this.drawPoint(0, px, py);
                }
            }
        }

        // Draw border with bright color
        for (let px = boxX; px < boxX + boxWidth; px++) {
            if (px >= 0 && px < this.width) {
                if (boxY >= 0) this.drawPoint(3, px, boxY);
                if (boxY + boxHeight - 1 < this.height) this.drawPoint(3, px, boxY + boxHeight - 1);
            }
        }
        for (let py = boxY; py < boxY + boxHeight; py++) {
            if (py >= 0 && py < this.height) {
                if (boxX >= 0) this.drawPoint(3, boxX, py);
                if (boxX + boxWidth - 1 < this.width) this.drawPoint(3, boxX + boxWidth - 1, py);
            }
        }

        // Draw text (foreground=color4, background=transparent)
        this.data.setUint16(ADDR_DRAW_COLORS, 0x0004, true);
        this.drawText(text, textX, textY);

        // Restore draw colors
        this.data.setUint16(ADDR_DRAW_COLORS, savedDrawColors, true);

        // Render immediately
        this.render();
    }

    async unlockAudio() {
        if (!this.audioCtx) {
            this.audioCtx = new (window.AudioContext || window.webkitAudioContext)();
        }
        if (this.audioCtx.state === 'suspended') {
            await this.audioCtx.resume();
        }
        // Initialize NES APU AudioWorklet if not already done
        if (!this.apuReady) {
            await this.initAudioWorklet();
        }

        // Load and play pending NSF if any
        if (this.pendingNsfLoad && this.nsfPlayer) {
            console.log('NSF: Loading pending NSF after audio unlock');
            const success = this.nsfPlayer.load(this.pendingNsfLoad.data);
            if (success) {
                this.nsfPlayer.play(0);  // Auto-play first track
                this.pendingNsfLoad = null;
            }
        }
    }

    async initAudioWorklet() {
        if (this.apuReady) return;

        try {
            // Load the NES APU processor module
            console.log('Loading NES APU AudioWorklet...');
            await this.audioCtx.audioWorklet.addModule('nes-apu-processor.js');

            // Create the APU node
            this.apuNode = new AudioWorkletNode(this.audioCtx, 'nes-apu-processor');
            this.apuNode.connect(this.audioCtx.destination);

            this.apuReady = true;
            console.log('NES APU AudioWorklet initialized successfully');

            // Initialize NSF player
            if (typeof NsfPlayer !== 'undefined') {
                this.nsfPlayer = new NsfPlayer(this.apuNode);
                console.log('NSF Player initialized');
            }
        } catch (e) {
            console.error('Failed to initialize NES APU AudioWorklet:', e);
            console.log('Falling back to basic oscillator');
            // Fallback: apuReady stays false, tone() will use simple oscillator
        }
    }

    // Drawing functions
    drawPoint(color, x, y) {
        if (x < 0 || x >= this.width || y < 0 || y >= this.height) return;
        const idx = (this.width * y + x) >>> 2;
        const shift = (x & 0x3) << 1;
        const mask = 0x3 << shift;
        this.framebuffer[idx] = (color << shift) | (this.framebuffer[idx] & ~mask);
    }

    rect(x, y, width, height) {
        const startX = Math.max(0, x);
        const startY = Math.max(0, y);
        const endX = Math.min(this.width, x + width);
        const endY = Math.min(this.height, y + height);

        const dc = this.drawColors[0];
        const dc0 = dc & 0xf;
        const dc1 = (dc >>> 4) & 0xf;

        if (dc0 !== 0) {
            const fillColor = (dc0 - 1) & 0x3;
            for (let yy = startY; yy < endY; yy++) {
                for (let xx = startX; xx < endX; xx++) {
                    this.drawPoint(fillColor, xx, yy);
                }
            }
        }

        if (dc1 !== 0) {
            const strokeColor = (dc1 - 1) & 0x3;
            for (let yy = startY; yy < endY; yy++) {
                if (x >= 0 && x < this.width) this.drawPoint(strokeColor, x, yy);
                if (x + width - 1 >= 0 && x + width - 1 < this.width) this.drawPoint(strokeColor, x + width - 1, yy);
            }
            for (let xx = startX; xx < endX; xx++) {
                if (y >= 0 && y < this.height) this.drawPoint(strokeColor, xx, y);
                if (y + height - 1 >= 0 && y + height - 1 < this.height) this.drawPoint(strokeColor, xx, y + height - 1);
            }
        }
    }

    oval(x, y, width, height) {
        const dc = this.drawColors[0];
        const dc0 = dc & 0xf;
        const dc1 = (dc >>> 4) & 0xf;
        if (dc1 === 0xf) return;

        const strokeColor = (dc1 - 1) & 0x3;
        const fillColor = (dc0 - 1) & 0x3;

        const cx = x + width / 2;
        const cy = y + height / 2;
        const rx = width / 2;
        const ry = height / 2;

        for (let py = y; py < y + height; py++) {
            for (let px = x; px < x + width; px++) {
                const dx = (px - cx + 0.5) / rx;
                const dy = (py - cy + 0.5) / ry;
                const d = dx * dx + dy * dy;
                if (d <= 1) {
                    if (dc0 !== 0) this.drawPoint(fillColor, px, py);
                }
            }
        }

        if (dc1 !== 0) {
            // Simple ellipse outline using parametric form
            for (let a = 0; a < 360; a++) {
                const rad = a * Math.PI / 180;
                const px = Math.round(cx + rx * Math.cos(rad));
                const py = Math.round(cy + ry * Math.sin(rad));
                this.drawPoint(strokeColor, px, py);
            }
        }
    }

    line(x1, y1, x2, y2) {
        const dc = this.drawColors[0] & 0xf;
        if (dc === 0) return;
        const color = (dc - 1) & 0x3;

        const dx = Math.abs(x2 - x1);
        const dy = Math.abs(y2 - y1);
        const sx = x1 < x2 ? 1 : -1;
        const sy = y1 < y2 ? 1 : -1;
        let err = dx - dy;

        while (true) {
            this.drawPoint(color, x1, y1);
            if (x1 === x2 && y1 === y2) break;
            const e2 = 2 * err;
            if (e2 > -dy) { err -= dy; x1 += sx; }
            if (e2 < dx) { err += dx; y1 += sy; }
        }
    }

    hline(x, y, len) {
        const dc = this.drawColors[0] & 0xf;
        if (dc === 0) return;
        const color = (dc - 1) & 0x3;
        for (let i = 0; i < len; i++) {
            this.drawPoint(color, x + i, y);
        }
    }

    vline(x, y, len) {
        const dc = this.drawColors[0] & 0xf;
        if (dc === 0) return;
        const color = (dc - 1) & 0x3;
        for (let i = 0; i < len; i++) {
            this.drawPoint(color, x, y + i);
        }
    }

    text(textPtr, x, y) {
        let currentX = x;
        for (let i = 0; ; i++) {
            const c = this.data.getUint8(textPtr + i);
            if (c === 0) break;
            if (c === 10) { y += 8; currentX = x; continue; }
            if (c >= 32 && c <= 255) {
                this.blitFont(currentX, y, c - 32);
                currentX += 8;
            } else {
                currentX += 8;
            }
        }
    }

    textUtf8(textPtr, byteLength, x, y) {
        let currentX = x;
        for (let i = 0; i < byteLength; i++) {
            const c = this.data.getUint8(textPtr + i);
            if (c === 0) break;
            if (c === 10) { y += 8; currentX = x; continue; }
            if (c >= 32 && c <= 255) {
                this.blitFont(currentX, y, c - 32);
                currentX += 8;
            } else {
                currentX += 8;
            }
        }
    }

    textUtf16(textPtr, byteLength, x, y) {
        let currentX = x;
        for (let i = 0; i < byteLength; i += 2) {
            const c = this.data.getUint16(textPtr + i, true);
            if (c === 0) break;
            if (c === 10) { y += 8; currentX = x; continue; }
            if (c >= 32 && c <= 255) {
                this.blitFont(currentX, y, c - 32);
                currentX += 8;
            } else {
                currentX += 8;
            }
        }
    }

    blitFont(x, y, charIdx) {
        const dc = this.drawColors[0];
        for (let row = 0; row < 8; row++) {
            const byte = FONT[charIdx * 8 + row];
            for (let col = 0; col < 8; col++) {
                const bit = (byte >>> (7 - col)) & 1;
                const colorIdx = bit;  // 0=foreground, 1=background (same as blit)
                const dcColor = (dc >>> (colorIdx << 2)) & 0xf;
                if (dcColor !== 0) {
                    this.drawPoint((dcColor - 1) & 0x3, x + col, y + row);
                }
            }
        }
    }

    blit(spritePtr, x, y, width, height, flags) {
        this.blitSub(spritePtr, x, y, width, height, 0, 0, width, flags);
    }

    blitSub(spritePtr, dstX, dstY, width, height, srcX, srcY, stride, flags) {
        const dc = this.drawColors[0];
        const bpp2 = flags & 1;
        const flipX = flags & 2;
        const flipY = flags & 4;
        const rotate = flags & 8;

        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) {
                const tx = dstX + (rotate ? y : x);
                const ty = dstY + (rotate ? x : y);

                const sx = srcX + (flipX ? width - x - 1 : x);
                const sy = srcY + (flipY ? height - y - 1 : y);

                let colorIdx;
                const bitIndex = sy * stride + sx;
                if (bpp2) {
                    const byte = this.data.getUint8(spritePtr + (bitIndex >>> 2));
                    const shift = 6 - ((bitIndex & 0x03) << 1);
                    colorIdx = (byte >>> shift) & 0b11;
                } else {
                    const byte = this.data.getUint8(spritePtr + (bitIndex >>> 3));
                    const shift = 7 - (bitIndex & 0x7);
                    colorIdx = (byte >>> shift) & 0b1;
                }

                const dcColor = (dc >>> (colorIdx << 2)) & 0x0f;
                if (dcColor !== 0) {
                    this.drawPoint((dcColor - 1) & 0x03, tx, ty);
                }
            }
        }
    }

    tone(frequency, duration, volume, flags) {
        if (!this.audioCtx) {
            // Audio context not initialized yet - will work after user interaction
            return;
        }

        // Parse WASM-4 tone parameters
        let freq1 = frequency & 0xffff;
        let freq2 = (frequency >>> 16) & 0xffff;

        const sustainFrames = duration & 0xff;
        const releaseFrames = (duration >>> 8) & 0xff;
        const decayFrames = (duration >>> 16) & 0xff;
        const attackFrames = (duration >>> 24) & 0xff;

        const sustainVolume = volume & 0xff;
        const peakVolume = ((volume >>> 8) & 0xff) || 100;

        const channel = flags & 0x03;
        const mode = (flags >>> 2) & 0x03;
        const noteMode = (flags & 0x40) !== 0;

        // Convert MIDI notes to frequency if note mode is enabled
        if (noteMode) {
            freq1 = this.midiToFreq(freq1 & 0xff, (freq1 >>> 8) & 0xff);
            freq2 = freq2 === 0 ? 0 : this.midiToFreq(freq2 & 0xff, (freq2 >>> 8) & 0xff);
        }

        const totalFrames = attackFrames + decayFrames + sustainFrames + releaseFrames;
        if (totalFrames <= 0) return;

        // Use NES APU AudioWorklet if available and enabled
        if (this.useNesApu && this.apuReady && this.apuNode) {
            this.apuNode.port.postMessage({
                type: 'tone',
                channel,
                freq1,
                freq2: freq2 || freq1,
                attackFrames,
                decayFrames,
                sustainFrames,
                releaseFrames,
                peakVolume,
                sustainVolume,
                mode
            });
        } else {
            // Fallback to basic Web Audio oscillator
            this.toneFallback(freq1, freq2, attackFrames, decayFrames, sustainFrames,
                              releaseFrames, sustainVolume, peakVolume, channel, mode);
        }
    }

    // MIDI note to frequency conversion
    midiToFreq(note, bend) {
        return Math.pow(2, (note - 69 + bend / 256) / 12) * 440;
    }

    // Fallback tone implementation using basic oscillators
    toneFallback(freq1, freq2, attackFrames, decayFrames, sustainFrames,
                 releaseFrames, sustainVolume, peakVolume, channel, mode) {
        const attack = attackFrames / 60;
        const decay = decayFrames / 60;
        const sustain = sustainFrames / 60;
        const release = releaseFrames / 60;
        const peakVol = Math.min(peakVolume / 100, 1) * 0.3;  // Scale down for mixing
        const sustainVol = Math.min(sustainVolume / 100, 1) * 0.3;

        const totalDuration = attack + decay + sustain + release;
        if (totalDuration <= 0) return;

        const osc = this.audioCtx.createOscillator();
        const gain = this.audioCtx.createGain();

        // Basic waveform mapping (not as accurate as APU emulation)
        const waveforms = ['square', 'square', 'triangle', 'sawtooth'];
        osc.type = waveforms[channel];
        osc.frequency.value = freq1;

        if (freq2 && freq2 !== freq1) {
            osc.frequency.linearRampToValueAtTime(freq2, this.audioCtx.currentTime + totalDuration);
        }

        const now = this.audioCtx.currentTime;
        gain.gain.setValueAtTime(0, now);
        gain.gain.linearRampToValueAtTime(peakVol, now + attack);
        gain.gain.linearRampToValueAtTime(sustainVol, now + attack + decay);
        gain.gain.setValueAtTime(sustainVol, now + attack + decay + sustain);
        gain.gain.linearRampToValueAtTime(0, now + totalDuration);

        osc.connect(gain);
        gain.connect(this.audioCtx.destination);
        osc.start(now);
        osc.stop(now + totalDuration);
    }

    // FC Palette API: Set palette using FC palette indices directly
    setPaletteFC(fc0, fc1, fc2, fc3) {
        this.data.setUint8(ADDR_FC_PALETTE + 0, fc0 & 0x3F);
        this.data.setUint8(ADDR_FC_PALETTE + 1, fc1 & 0x3F);
        this.data.setUint8(ADDR_FC_PALETTE + 2, fc2 & 0x3F);
        this.data.setUint8(ADDR_FC_PALETTE + 3, fc3 & 0x3F);
        this.data.setUint8(ADDR_FC_PALETTE_FLAG, 1);
    }

    // FC Palette API: Reset to standard RGB palette mode
    setPaletteRGB() {
        this.data.setUint8(ADDR_FC_PALETTE_FLAG, 0);
    }

    diskr(destPtr, size) {
        const bytesRead = Math.min(size, this.diskSize);
        const src = new Uint8Array(this.diskBuffer, 0, bytesRead);
        const dest = new Uint8Array(this.memory.buffer, destPtr, bytesRead);
        dest.set(src);
        return bytesRead;
    }

    diskw(srcPtr, size) {
        const bytesWritten = Math.min(size, STORAGE_SIZE);
        const src = new Uint8Array(this.memory.buffer, srcPtr, bytesWritten);
        const dest = new Uint8Array(this.diskBuffer);
        dest.set(src);
        this.diskSize = bytesWritten;
        this.saveDisk(src, bytesWritten);
        return bytesWritten;
    }

    getCString(ptr) {
        let str = '';
        for (;;) {
            const c = this.data.getUint8(ptr++);
            if (c === 0) break;
            str += String.fromCharCode(c);
        }
        return str;
    }

    trace(cstrPtr) {
        console.log(this.getCString(cstrPtr));
    }

    traceUtf8(strPtr, byteLength) {
        const bytes = new Uint8Array(this.memory.buffer, strPtr, byteLength);
        console.log(new TextDecoder().decode(bytes));
    }

    traceUtf16(strPtr, byteLength) {
        const bytes = new Uint8Array(this.memory.buffer, strPtr, byteLength);
        console.log(new TextDecoder('utf-16').decode(bytes));
    }

    tracef(fmtPtr, argPtr) {
        let output = '';
        let ch;
        while ((ch = this.data.getUint8(fmtPtr++))) {
            if (ch === 37) {
                switch (ch = this.data.getUint8(fmtPtr++)) {
                    case 37: output += '%'; break;
                    case 99: output += String.fromCharCode(this.data.getInt32(argPtr, true)); argPtr += 4; break;
                    case 100: output += this.data.getInt32(argPtr, true).toString(10); argPtr += 4; break;
                    case 120: output += this.data.getInt32(argPtr, true).toString(16); argPtr += 4; break;
                    case 115: output += this.getCString(this.data.getUint32(argPtr, true)); argPtr += 4; break;
                    case 102: output += this.data.getFloat64(argPtr, true); argPtr += 8; break;
                    default: output += '%' + String.fromCharCode(ch); break;
                }
            } else {
                output += String.fromCharCode(ch);
            }
        }
        console.log(output);
    }

    // ========================================================================
    // 3D Drawing API
    // ========================================================================

    draw3dBegin() {
        if (this.renderer3d) this.renderer3d.begin();
    }

    draw3d(modelPtr, polygonCount, colorPtr, x, y, z, angleX, angleY, angleZ, scale, color) {
        if (!this.renderer3d) return;
        this.renderer3d.drawModel(modelPtr, polygonCount, colorPtr, x, y, z, angleX, angleY, angleZ, scale, color);
    }

    draw3dCube(x, y, z, angleX, angleY, angleZ, scale, color) {
        if (this.renderer3d) this.renderer3d.drawCube(x, y, z, angleX, angleY, angleZ, scale, color);
    }

    draw3dPoint(x, y, z, color) {
        if (this.renderer3d) this.renderer3d.drawPoint(x, y, z, color);
    }

    draw3dSetPerspective(fov, nearPlane, farPlane) {
        if (this.renderer3d) this.renderer3d.setPerspective(fov, nearPlane, farPlane);
    }

    draw3dSetCamera(eyeX, eyeY, eyeZ, centerX, centerY, centerZ, upX, upY, upZ) {
        if (this.renderer3d) this.renderer3d.setCamera(eyeX, eyeY, eyeZ, centerX, centerY, centerZ, upX, upY, upZ);
    }

    draw3dSetLight(x, y, z) {
        if (this.renderer3d) this.renderer3d.setLight(x, y, z);
    }

    draw3dSprite16(chrNo, sprDataPtr, x, y, z, color) {
        if (this.renderer3d) this.renderer3d.drawSprite16(chrNo, sprDataPtr, x, y, z, color);
    }

    draw3dSprite8(chrNo, sprDataPtr, x, y, z, color) {
        if (this.renderer3d) this.renderer3d.drawSprite8(chrNo, sprDataPtr, x, y, z, color);
    }

    draw3dSetDither(ditherAdd) {
        if (this.renderer3d) this.renderer3d.setDither(ditherAdd);
    }

    flush3d() {
        if (this.renderer3d) this.renderer3d.flush();
    }

    // ========================================================================
    // NSF (NES Sound Format) API
    // ========================================================================

    nsfLoad(dataPtr, size) {
        // Store NSF data for later (in case audio not ready yet)
        // We need to copy the data because WASM memory might change
        const dataCopy = new Uint8Array(size);
        dataCopy.set(new Uint8Array(this.memory.buffer, dataPtr, size));
        this.pendingNsfLoad = { data: dataCopy };

        // If audio not ready, return 1 (success) - will be loaded when audio unlocks
        if (!this.apuReady) {
            console.log('NSF: Audio not ready, will load after user interaction');
            return 1;  // Return success - will auto-play when ready
        }

        if (!this.nsfPlayer) {
            console.error('NSF: Player not initialized');
            return 0;
        }

        // Load immediately if audio is ready
        const success = this.nsfPlayer.load(dataCopy);
        if (success) {
            this.pendingNsfLoad = null;  // Clear pending
        }
        return success ? 1 : 0;
    }

    nsfPlay(track) {
        if (!this.nsfPlayer) return;
        this.nsfPlayer.play(track);
    }

    nsfStop() {
        if (!this.nsfPlayer) return;
        this.nsfPlayer.stop();
    }

    nsfPause() {
        if (!this.nsfPlayer) return;
        this.nsfPlayer.pause();
    }

    nsfResume() {
        if (!this.nsfPlayer) return;
        this.nsfPlayer.resume();
    }

    nsfUpdate() {
        if (!this.nsfPlayer) return;
        this.nsfPlayer.manualUpdate();
    }

    nsfIsPlaying() {
        if (!this.nsfPlayer) return 0;
        return this.nsfPlayer.isPlaying() ? 1 : 0;
    }

    nsfTrackCount() {
        if (!this.nsfPlayer) return 0;
        return this.nsfPlayer.getTrackCount();
    }

    nsfCurrentTrack() {
        if (!this.nsfPlayer) return 0;
        return this.nsfPlayer.getCurrentTrack();
    }

    nsfGetApuReg(reg) {
        if (!this.nsfPlayer) return 0;
        return this.nsfPlayer.getApuReg(reg);
    }
}

// Export for use
window.Runtime = Runtime;
window.BUTTON_1 = BUTTON_1;
window.BUTTON_2 = BUTTON_2;
window.BUTTON_LEFT = BUTTON_LEFT;
window.BUTTON_RIGHT = BUTTON_RIGHT;
window.BUTTON_UP = BUTTON_UP;
window.BUTTON_DOWN = BUTTON_DOWN;
