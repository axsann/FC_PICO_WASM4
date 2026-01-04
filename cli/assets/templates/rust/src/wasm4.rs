//
// WASM-4: https://wasm4.org/docs
// Extended for FC PICO 3D Drawing (256x240 Famicom mode)
// Version: v2026.01.10
//

// ============================================================================
// Platform Constants (FC PICO Mode: 256x240)
// ============================================================================

#[allow(dead_code)]
pub const SCREEN_WIDTH: u32 = 256;
#[allow(dead_code)]
pub const SCREEN_HEIGHT: u32 = 240;
#[allow(dead_code)]
pub const CANVAS_SIZE: u32 = 160; // Keep for WASM-4 compatibility
#[allow(dead_code)]
pub const FONT_SIZE: u32 = 8;
#[allow(dead_code)]
pub const FRAMEBUFFER_SIZE: u32 = 15360; // 256 * 240 / 4 (2bpp)

// ============================================================================
// Memory Addresses
// ============================================================================

pub const PALETTE: *mut [u32; 4] = 0x04 as *mut [u32; 4];
pub const DRAW_COLORS: *mut u16 = 0x14 as *mut u16;
pub const GAMEPAD1: *const u8 = 0x16 as *const u8;
#[allow(dead_code)]
pub const GAMEPAD2: *const u8 = 0x17 as *const u8;
#[allow(dead_code)]
pub const GAMEPAD3: *const u8 = 0x18 as *const u8;
#[allow(dead_code)]
pub const GAMEPAD4: *const u8 = 0x19 as *const u8;
#[allow(dead_code)]
pub const MOUSE_X: *const i16 = 0x1a as *const i16;
#[allow(dead_code)]
pub const MOUSE_Y: *const i16 = 0x1c as *const i16;
#[allow(dead_code)]
pub const MOUSE_BUTTONS: *const u8 = 0x1e as *const u8;
#[allow(dead_code)]
pub const SYSTEM_FLAGS: *mut u8 = 0x1f as *mut u8;
#[allow(dead_code)]
pub const FC_PALETTE_ADDR: *mut [u8; 4] = 0x20 as *mut [u8; 4];
#[allow(dead_code)]
pub const FC_PALETTE_FLAG: *mut u8 = 0x24 as *mut u8;
#[allow(dead_code)]
pub const FRAMEBUFFER: *mut [u8; 15360] = 0xa0 as *mut [u8; 15360];

// ============================================================================
// FC (Famicom/NES) Palette Constants
// ============================================================================
// Naming format: FC_[HUE]_[BRIGHTNESS]
// Brightness levels: DARK ($0x), MEDIUM ($1x), LIGHT ($2x), PALE ($3x)

// Black and White
pub const FC_BLACK: u8 = 0x0F;
pub const FC_WHITE: u8 = 0x20;
#[allow(dead_code)]
pub const FC_WHITE_PALE: u8 = 0x30;

// Grey
#[allow(dead_code)]
pub const FC_GREY_DARK: u8 = 0x00;
#[allow(dead_code)]
pub const FC_GREY_MEDIUM: u8 = 0x10;
#[allow(dead_code)]
pub const FC_GREY_LIGHT: u8 = 0x2D;
#[allow(dead_code)]
pub const FC_GREY_PALE: u8 = 0x3D;

// Azure (Dark Blue-Violet)
pub const FC_AZURE_DARK: u8 = 0x01;
#[allow(dead_code)]
pub const FC_AZURE_MEDIUM: u8 = 0x11;
#[allow(dead_code)]
pub const FC_AZURE_LIGHT: u8 = 0x21;
#[allow(dead_code)]
pub const FC_AZURE_PALE: u8 = 0x31;

// Blue
#[allow(dead_code)]
pub const FC_BLUE_DARK: u8 = 0x02;
#[allow(dead_code)]
pub const FC_BLUE_MEDIUM: u8 = 0x12;
#[allow(dead_code)]
pub const FC_BLUE_LIGHT: u8 = 0x22;
#[allow(dead_code)]
pub const FC_BLUE_PALE: u8 = 0x32;

// Violet
#[allow(dead_code)]
pub const FC_VIOLET_DARK: u8 = 0x03;
#[allow(dead_code)]
pub const FC_VIOLET_MEDIUM: u8 = 0x13;
#[allow(dead_code)]
pub const FC_VIOLET_LIGHT: u8 = 0x23;
#[allow(dead_code)]
pub const FC_VIOLET_PALE: u8 = 0x33;

// Magenta
#[allow(dead_code)]
pub const FC_MAGENTA_DARK: u8 = 0x04;
#[allow(dead_code)]
pub const FC_MAGENTA_MEDIUM: u8 = 0x14;
#[allow(dead_code)]
pub const FC_MAGENTA_LIGHT: u8 = 0x24;
#[allow(dead_code)]
pub const FC_MAGENTA_PALE: u8 = 0x34;

// Rose (Pink-Red)
#[allow(dead_code)]
pub const FC_ROSE_DARK: u8 = 0x05;
#[allow(dead_code)]
pub const FC_ROSE_MEDIUM: u8 = 0x15;
#[allow(dead_code)]
pub const FC_ROSE_LIGHT: u8 = 0x25;
#[allow(dead_code)]
pub const FC_ROSE_PALE: u8 = 0x35;

// Red
#[allow(dead_code)]
pub const FC_RED_DARK: u8 = 0x06;
#[allow(dead_code)]
pub const FC_RED_MEDIUM: u8 = 0x16;
pub const FC_RED_LIGHT: u8 = 0x26;
#[allow(dead_code)]
pub const FC_RED_PALE: u8 = 0x36;

// Orange
#[allow(dead_code)]
pub const FC_ORANGE_DARK: u8 = 0x07;
#[allow(dead_code)]
pub const FC_ORANGE_MEDIUM: u8 = 0x17;
#[allow(dead_code)]
pub const FC_ORANGE_LIGHT: u8 = 0x27;
#[allow(dead_code)]
pub const FC_ORANGE_PALE: u8 = 0x37;

// Tan (Yellow-Orange / Brown)
#[allow(dead_code)]
pub const FC_TAN_DARK: u8 = 0x08;
#[allow(dead_code)]
pub const FC_TAN_MEDIUM: u8 = 0x18;
#[allow(dead_code)]
pub const FC_TAN_LIGHT: u8 = 0x28;
#[allow(dead_code)]
pub const FC_TAN_PALE: u8 = 0x38;

// Olive (Yellow-Green)
#[allow(dead_code)]
pub const FC_OLIVE_DARK: u8 = 0x09;
#[allow(dead_code)]
pub const FC_OLIVE_MEDIUM: u8 = 0x19;
#[allow(dead_code)]
pub const FC_OLIVE_LIGHT: u8 = 0x29;
#[allow(dead_code)]
pub const FC_OLIVE_PALE: u8 = 0x39;

// Green
#[allow(dead_code)]
pub const FC_GREEN_DARK: u8 = 0x0A;
#[allow(dead_code)]
pub const FC_GREEN_MEDIUM: u8 = 0x1A;
pub const FC_GREEN_LIGHT: u8 = 0x2A;
#[allow(dead_code)]
pub const FC_GREEN_PALE: u8 = 0x3A;

// Teal (Cyan-Green)
#[allow(dead_code)]
pub const FC_TEAL_DARK: u8 = 0x0B;
#[allow(dead_code)]
pub const FC_TEAL_MEDIUM: u8 = 0x1B;
#[allow(dead_code)]
pub const FC_TEAL_LIGHT: u8 = 0x2B;
#[allow(dead_code)]
pub const FC_TEAL_PALE: u8 = 0x3B;

// Cyan
#[allow(dead_code)]
pub const FC_CYAN_DARK: u8 = 0x0C;
#[allow(dead_code)]
pub const FC_CYAN_MEDIUM: u8 = 0x1C;
#[allow(dead_code)]
pub const FC_CYAN_LIGHT: u8 = 0x2C;
#[allow(dead_code)]
pub const FC_CYAN_PALE: u8 = 0x3C;

// ============================================================================
// Button Constants
// ============================================================================

pub const BUTTON_1: u8 = 1;
pub const BUTTON_2: u8 = 2;
pub const BUTTON_LEFT: u8 = 16;
pub const BUTTON_RIGHT: u8 = 32;
pub const BUTTON_UP: u8 = 64;
pub const BUTTON_DOWN: u8 = 128;

#[allow(dead_code)]
pub const MOUSE_LEFT: u8 = 1;
#[allow(dead_code)]
pub const MOUSE_RIGHT: u8 = 2;
#[allow(dead_code)]
pub const MOUSE_MIDDLE: u8 = 4;

#[allow(dead_code)]
pub const SYSTEM_PRESERVE_FRAMEBUFFER: u8 = 1;
#[allow(dead_code)]
pub const SYSTEM_HIDE_GAMEPAD_OVERLAY: u8 = 2;

// ============================================================================
// Blit Constants
// ============================================================================

pub const BLIT_1BPP: u32 = 0;
#[allow(dead_code)]
pub const BLIT_2BPP: u32 = 1;
#[allow(dead_code)]
pub const BLIT_FLIP_X: u32 = 2;
#[allow(dead_code)]
pub const BLIT_FLIP_Y: u32 = 4;
#[allow(dead_code)]
pub const BLIT_ROTATE: u32 = 8;

// ============================================================================
// Tone Constants
// ============================================================================

pub const TONE_PULSE1: u32 = 0;
#[allow(dead_code)]
pub const TONE_PULSE2: u32 = 1;
pub const TONE_TRIANGLE: u32 = 2;
#[allow(dead_code)]
pub const TONE_NOISE: u32 = 3;

#[allow(dead_code)]
pub const TONE_MODE1: u32 = 0;  // 12.5%
#[allow(dead_code)]
pub const TONE_MODE2: u32 = 4;  // 25%
#[allow(dead_code)]
pub const TONE_MODE3: u32 = 8;  // 50%
#[allow(dead_code)]
pub const TONE_MODE4: u32 = 12; // 75%

#[allow(dead_code)]
pub const TONE_PAN_LEFT: u32 = 16;
#[allow(dead_code)]
pub const TONE_PAN_RIGHT: u32 = 32;

// ============================================================================
// External Functions (WASM-4 Runtime)
// ============================================================================

extern "C" {
    #[link_name = "blit"]
    fn extern_blit(sprite: *const u8, x: i32, y: i32, width: u32, height: u32, flags: u32);

    #[link_name = "blitSub"]
    fn extern_blit_sub(
        sprite: *const u8,
        x: i32,
        y: i32,
        width: u32,
        height: u32,
        src_x: u32,
        src_y: u32,
        stride: u32,
        flags: u32,
    );

    #[link_name = "line"]
    fn extern_line(x1: i32, y1: i32, x2: i32, y2: i32);

    #[link_name = "hline"]
    fn extern_hline(x: i32, y: i32, len: u32);

    #[link_name = "vline"]
    fn extern_vline(x: i32, y: i32, len: u32);

    #[link_name = "oval"]
    fn extern_oval(x: i32, y: i32, width: u32, height: u32);

    #[link_name = "rect"]
    fn extern_rect(x: i32, y: i32, width: u32, height: u32);

    #[link_name = "text"]
    fn extern_text(text: *const u8, x: i32, y: i32);

    #[link_name = "textUtf8"]
    fn extern_text_utf8(text: *const u8, length: usize, x: i32, y: i32);

    #[link_name = "tone"]
    fn extern_tone(frequency: u32, duration: u32, volume: u32, flags: u32);

    #[link_name = "diskr"]
    fn extern_diskr(dest: *mut u8, size: u32) -> u32;

    #[link_name = "diskw"]
    fn extern_diskw(src: *const u8, size: u32) -> u32;

    #[link_name = "trace"]
    fn extern_trace(text: *const u8);

    #[link_name = "traceUtf8"]
    fn extern_trace_utf8(text: *const u8, length: usize);

    // FC Palette functions
    #[link_name = "setPaletteFC"]
    fn extern_set_palette_fc(fc0: u8, fc1: u8, fc2: u8, fc3: u8);

    #[link_name = "setPaletteRGB"]
    fn extern_set_palette_rgb();

    // 3D Drawing functions
    #[link_name = "draw3d"]
    fn extern_draw3d(
        model_data: *const f32,
        polygon_count: u32,
        color_data: *const u8,
        x: f32, y: f32, z: f32,
        angle_x: u32, angle_y: u32, angle_z: u32,
        scale: f32,
        color: u32,
    );

    #[link_name = "draw3dCube"]
    fn extern_draw3d_cube(
        x: f32, y: f32, z: f32,
        angle_x: u32, angle_y: u32, angle_z: u32,
        scale: f32,
        color: u32,
    );

    #[link_name = "draw3dPoint"]
    fn extern_draw3d_point(x: f32, y: f32, z: f32, color: u32);

    #[link_name = "flush3d"]
    fn extern_flush3d();

    #[link_name = "draw3dSetPerspective"]
    fn extern_draw3d_set_perspective(fov: f32, near_plane: f32, far_plane: f32);

    #[link_name = "draw3dSetCamera"]
    fn extern_draw3d_set_camera(
        eye_x: f32, eye_y: f32, eye_z: f32,
        center_x: f32, center_y: f32, center_z: f32,
        up_x: f32, up_y: f32, up_z: f32,
    );

    #[link_name = "draw3dSetLight"]
    fn extern_draw3d_set_light(x: f32, y: f32, z: f32);

    #[link_name = "draw3dSprite16"]
    fn extern_draw3d_sprite16(
        chr_no: u32,
        spr_data: *const u8,
        x: f32, y: f32, z: f32,
        color: u32,
    );

    #[link_name = "draw3dSprite8"]
    fn extern_draw3d_sprite8(
        chr_no: u32,
        spr_data: *const u8,
        x: f32, y: f32, z: f32,
        color: u32,
    );

    #[link_name = "draw3dSetDither"]
    fn extern_draw3d_set_dither(dither_add: i32);

    // NSF API
    #[link_name = "nsfLoad"]
    fn extern_nsf_load(data: *const u8, size: u32) -> u32;

    #[link_name = "nsfPlay"]
    fn extern_nsf_play(track: u32);

    #[link_name = "nsfStop"]
    fn extern_nsf_stop();

    #[link_name = "nsfPause"]
    fn extern_nsf_pause();

    #[link_name = "nsfResume"]
    fn extern_nsf_resume();

    #[link_name = "nsfUpdate"]
    fn extern_nsf_update();

    #[link_name = "nsfIsPlaying"]
    fn extern_nsf_is_playing() -> u32;

    #[link_name = "nsfTrackCount"]
    fn extern_nsf_track_count() -> u32;

    #[link_name = "nsfCurrentTrack"]
    fn extern_nsf_current_track() -> u32;

    #[link_name = "nsfGetApuReg"]
    fn extern_nsf_get_apu_reg(reg: u32) -> u32;
}

// ============================================================================
// 2D Drawing Functions
// ============================================================================

/// Copies pixels to the framebuffer.
pub fn blit(sprite: &[u8], x: i32, y: i32, width: u32, height: u32, flags: u32) {
    unsafe { extern_blit(sprite.as_ptr(), x, y, width, height, flags) }
}

/// Copies a subregion within a larger sprite atlas to the framebuffer.
#[allow(dead_code)]
pub fn blit_sub(
    sprite: &[u8],
    x: i32,
    y: i32,
    width: u32,
    height: u32,
    src_x: u32,
    src_y: u32,
    stride: u32,
    flags: u32,
) {
    unsafe {
        extern_blit_sub(
            sprite.as_ptr(),
            x, y,
            width, height,
            src_x, src_y,
            stride,
            flags,
        )
    }
}

/// Draws a line between two points.
#[allow(dead_code)]
pub fn line(x1: i32, y1: i32, x2: i32, y2: i32) {
    unsafe { extern_line(x1, y1, x2, y2) }
}

/// Draws a horizontal line.
#[allow(dead_code)]
pub fn hline(x: i32, y: i32, len: u32) {
    unsafe { extern_hline(x, y, len) }
}

/// Draws a vertical line.
#[allow(dead_code)]
pub fn vline(x: i32, y: i32, len: u32) {
    unsafe { extern_vline(x, y, len) }
}

/// Draws an oval (or circle).
#[allow(dead_code)]
pub fn oval(x: i32, y: i32, width: u32, height: u32) {
    unsafe { extern_oval(x, y, width, height) }
}

/// Draws a rectangle.
pub fn rect(x: i32, y: i32, width: u32, height: u32) {
    unsafe { extern_rect(x, y, width, height) }
}

/// Draws text using the built-in system font.
pub fn text<T: AsRef<[u8]>>(text: T, x: i32, y: i32) {
    let text_ref = text.as_ref();
    unsafe { extern_text_utf8(text_ref.as_ptr(), text_ref.len(), x, y) }
}

/// Draws null-terminated text using the built-in system font.
#[allow(dead_code)]
pub fn text_cstr(text: &[u8], x: i32, y: i32) {
    unsafe { extern_text(text.as_ptr(), x, y) }
}

// ============================================================================
// Sound Functions
// ============================================================================

/// Plays a sound tone.
pub fn tone(frequency: u32, duration: u32, volume: u32, flags: u32) {
    unsafe { extern_tone(frequency, duration, volume, flags) }
}

/// Build frequency parameter for tone().
#[allow(dead_code)]
pub fn tone_frequency(freq1: u32, freq2: u32) -> u32 {
    freq1 | (freq2 << 16)
}

/// Build duration parameter for tone() using ADSR envelope.
#[allow(dead_code)]
pub fn tone_duration(attack: u32, decay: u32, sustain: u32, release: u32) -> u32 {
    (attack << 24) | (decay << 16) | sustain | (release << 8)
}

/// Build volume parameter for tone().
#[allow(dead_code)]
pub fn tone_volume(volume: u32, peak: u32) -> u32 {
    volume | (peak << 8)
}

/// Build flags parameter for tone().
#[allow(dead_code)]
pub fn tone_flags(channel: u32, mode: u32, pan: u32) -> u32 {
    channel | mode | pan
}

// ============================================================================
// Storage Functions
// ============================================================================

/// Reads up to `size` bytes from persistent storage.
#[allow(dead_code)]
pub fn diskr(dest: &mut [u8]) -> u32 {
    unsafe { extern_diskr(dest.as_mut_ptr(), dest.len() as u32) }
}

/// Writes up to `size` bytes to persistent storage.
#[allow(dead_code)]
pub fn diskw(src: &[u8]) -> u32 {
    unsafe { extern_diskw(src.as_ptr(), src.len() as u32) }
}

// ============================================================================
// Debug Functions
// ============================================================================

/// Prints a message to the debug console.
#[allow(dead_code)]
pub fn trace<T: AsRef<[u8]>>(text: T) {
    let text_ref = text.as_ref();
    unsafe { extern_trace_utf8(text_ref.as_ptr(), text_ref.len()) }
}

/// Prints null-terminated text to the debug console.
#[allow(dead_code)]
pub fn trace_cstr(text: &[u8]) {
    unsafe { extern_trace(text.as_ptr()) }
}

// ============================================================================
// Palette and Draw Color Functions
// ============================================================================

/// Set palette colors using RGB values.
#[allow(dead_code)]
pub fn set_palette(palette: [u32; 4]) {
    unsafe {
        *PALETTE = palette;
    }
}

/// Set palette using FC palette indices directly.
pub fn set_palette_fc(fc0: u8, fc1: u8, fc2: u8, fc3: u8) {
    unsafe { extern_set_palette_fc(fc0, fc1, fc2, fc3) }
}

/// Reset to standard RGB palette mode.
#[allow(dead_code)]
pub fn set_palette_rgb() {
    unsafe { extern_set_palette_rgb() }
}

/// Set draw color (raw value).
pub fn set_draw_color(idx: u16) {
    unsafe { *DRAW_COLORS = idx }
}

/// Set all 4 draw colors at once.
#[allow(dead_code)]
pub fn set_colors(c1: u8, c2: u8, c3: u8, c4: u8) {
    unsafe {
        *DRAW_COLORS = (c1 as u16)
            | ((c2 as u16) << 4)
            | ((c3 as u16) << 8)
            | ((c4 as u16) << 12);
    }
}

/// Set fill color only (no stroke).
#[allow(dead_code)]
pub fn set_fill_color(fill: u8) {
    unsafe {
        *DRAW_COLORS = fill as u16;
    }
}

/// Set fill and stroke colors.
#[allow(dead_code)]
pub fn set_fill_stroke(fill: u8, stroke: u8) {
    unsafe {
        *DRAW_COLORS = (fill as u16) | ((stroke as u16) << 4);
    }
}

// ============================================================================
// 3D Drawing Functions (FC PICO Extended - ArduinoGL)
// ============================================================================

/// Draw a 3D model from vertex data.
#[allow(dead_code)]
pub fn draw3d(
    model_data: &[f32],
    polygon_count: u32,
    color_data: Option<&[u8]>,
    x: f32, y: f32, z: f32,
    angle_x: u32, angle_y: u32, angle_z: u32,
    scale: f32,
    color: u32,
) {
    let color_ptr = match color_data {
        Some(data) => data.as_ptr(),
        None => core::ptr::null(),
    };
    unsafe {
        extern_draw3d(
            model_data.as_ptr(),
            polygon_count,
            color_ptr,
            x, y, z,
            angle_x, angle_y, angle_z,
            scale,
            color,
        )
    }
}

/// Draw a 3D cube.
#[allow(dead_code)]
pub fn draw3d_cube(
    x: f32, y: f32, z: f32,
    angle_x: u32, angle_y: u32, angle_z: u32,
    scale: f32,
    color: u32,
) {
    unsafe {
        extern_draw3d_cube(x, y, z, angle_x, angle_y, angle_z, scale, color)
    }
}

/// Draw a 3D point (for stars, particles).
#[allow(dead_code)]
pub fn draw3d_point(x: f32, y: f32, z: f32, color: u32) {
    unsafe { extern_draw3d_point(x, y, z, color) }
}

/// Flush 3D rendering to framebuffer.
#[allow(dead_code)]
pub fn flush3d() {
    unsafe { extern_flush3d() }
}

/// Set perspective projection.
#[allow(dead_code)]
pub fn draw3d_set_perspective(fov: f32, near_plane: f32, far_plane: f32) {
    unsafe { extern_draw3d_set_perspective(fov, near_plane, far_plane) }
}

/// Set camera position and orientation.
#[allow(dead_code)]
pub fn draw3d_set_camera(
    eye_x: f32, eye_y: f32, eye_z: f32,
    center_x: f32, center_y: f32, center_z: f32,
    up_x: f32, up_y: f32, up_z: f32,
) {
    unsafe {
        extern_draw3d_set_camera(
            eye_x, eye_y, eye_z,
            center_x, center_y, center_z,
            up_x, up_y, up_z,
        )
    }
}

/// Set light direction.
#[allow(dead_code)]
pub fn draw3d_set_light(x: f32, y: f32, z: f32) {
    unsafe { extern_draw3d_set_light(x, y, z) }
}

/// Draw a 16x16 sprite in 3D space.
#[allow(dead_code)]
pub fn draw3d_sprite16(
    chr_no: u32,
    spr_data: &[u8],
    x: f32, y: f32, z: f32,
    color: u32,
) {
    unsafe {
        extern_draw3d_sprite16(chr_no, spr_data.as_ptr(), x, y, z, color)
    }
}

/// Draw an 8x8 sprite in 3D space.
#[allow(dead_code)]
pub fn draw3d_sprite8(
    chr_no: u32,
    spr_data: &[u8],
    x: f32, y: f32, z: f32,
    color: u32,
) {
    unsafe {
        extern_draw3d_sprite8(chr_no, spr_data.as_ptr(), x, y, z, color)
    }
}

/// Set dithering offset for 3D shading control.
#[allow(dead_code)]
pub fn draw3d_set_dither(dither_add: i32) {
    unsafe { extern_draw3d_set_dither(dither_add) }
}

// ============================================================================
// Coordinate Conversion Helpers
// ============================================================================

/// Convert game X coordinate to world X coordinate.
#[allow(dead_code)]
pub fn game_to_world_x(game_x: i32) -> f32 {
    0.08 * (128 - game_x) as f32
}

/// Convert game Y coordinate to world Z coordinate.
#[allow(dead_code)]
pub fn game_to_world_z(game_y: i32) -> f32 {
    0.1 * (128 - game_y) as f32
}

// ============================================================================
// NSF API (FC PICO Extension)
// ============================================================================

/// Load an NSF file from memory. Returns 1 on success, 0 on failure.
#[allow(dead_code)]
pub fn nsf_load(data: &[u8]) -> u32 {
    unsafe { extern_nsf_load(data.as_ptr(), data.len() as u32) }
}

/// Start playing a track (0-based index).
#[allow(dead_code)]
pub fn nsf_play(track: u32) {
    unsafe { extern_nsf_play(track) }
}

/// Stop playback.
#[allow(dead_code)]
pub fn nsf_stop() {
    unsafe { extern_nsf_stop() }
}

/// Pause playback.
#[allow(dead_code)]
pub fn nsf_pause() {
    unsafe { extern_nsf_pause() }
}

/// Resume playback.
#[allow(dead_code)]
pub fn nsf_resume() {
    unsafe { extern_nsf_resume() }
}

/// Update NSF playback (call once per frame).
#[allow(dead_code)]
pub fn nsf_update() {
    unsafe { extern_nsf_update() }
}

/// Check if NSF is currently playing. Returns 1 if playing.
#[allow(dead_code)]
pub fn nsf_is_playing() -> u32 {
    unsafe { extern_nsf_is_playing() }
}

/// Get the number of tracks in the loaded NSF.
#[allow(dead_code)]
pub fn nsf_track_count() -> u32 {
    unsafe { extern_nsf_track_count() }
}

/// Get the current track number (0-based).
#[allow(dead_code)]
pub fn nsf_current_track() -> u32 {
    unsafe { extern_nsf_current_track() }
}

/// Get APU register value (for visualizer).
/// reg: 0-23 corresponding to $4000-$4017.
#[allow(dead_code)]
pub fn nsf_get_apu_reg(reg: u32) -> u32 {
    unsafe { extern_nsf_get_apu_reg(reg) }
}

// ============================================================================
// Integer Display Helpers
// ============================================================================
// NOTE: Rust forces --stack-first for wasm32, causing stack buffers to overlap
// the framebuffer. These helpers use static buffers internally to avoid this.

/// Static buffer for integer formatting (internal use)
static mut INT_BUF: [u8; 16] = [0u8; 16];

/// Draw an integer value at the specified position.
/// Uses internal static buffer to avoid stack/framebuffer collision.
#[allow(dead_code)]
pub fn text_i32(value: i32, x: i32, y: i32) {
    unsafe {
        let s = format_i32(&mut *core::ptr::addr_of_mut!(INT_BUF), value);
        text(s, x, y);
    }
}

/// Format i32 to string in the provided buffer, returns slice.
fn format_i32(buf: &mut [u8; 16], value: i32) -> &[u8] {
    let mut v = if value < 0 { (-value) as u32 } else { value as u32 };
    let mut i = buf.len();

    i -= 1;
    buf[i] = 0; // null terminator

    if v == 0 {
        i -= 1;
        buf[i] = b'0';
    } else {
        while v > 0 && i > 0 {
            i -= 1;
            buf[i] = b'0' + (v % 10) as u8;
            v /= 10;
        }
        if value < 0 && i > 0 {
            i -= 1;
            buf[i] = b'-';
        }
    }

    &buf[i..]
}
