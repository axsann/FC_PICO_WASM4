// ============================================================================
// NSF Player Demo for FC PICO (Famicom Mode: 256x240)
// Plays NSF music files using the built-in 6502 emulator
// ============================================================================

const w4 = @import("wasm4.zig");

// ============================================================================
// Famicom Mode (256x240)
// ============================================================================

export fn getFamicomMode() u32 {
    return 1;
}

// ============================================================================
// NSF Data - Multiple songs
// ============================================================================

const Song = struct {
    data: []const u8,
    name: [*:0]const u8,
};

const SONGS = [_]Song{
    .{ .data = @embedFile("nes_07-jazz.nsf"), .name = "JAZZ" },
    .{ .data = @embedFile("nes_19-upbeat.nsf"), .name = "UPBEAT" },
};

// ============================================================================
// Game State
// ============================================================================

var frame_count: u32 = 0;
var prev_gamepad: u8 = 0;
var prev_mouse: u8 = 0;
var current_song: u32 = 0;
var current_track: u32 = 0;
var load_result: u32 = 0;

// ============================================================================
// Visualization - Game Style (256x240)
// ============================================================================

// Smoothed volume levels for each channel
var smooth_vol: [4]u32 = .{ 0, 0, 0, 0 };
// Peak hold for each channel
var peak_vol: [4]u32 = .{ 0, 0, 0, 0 };
var peak_hold: [4]u32 = .{ 0, 0, 0, 0 };

fn getChannelVolume(channel: u32) u32 {
    return switch (channel) {
        0 => w4.nsfGetApuReg(0) & 0x0F, // Pulse 1
        1 => w4.nsfGetApuReg(4) & 0x0F, // Pulse 2
        2 => blk: {
            const lc = w4.nsfGetApuReg(8) & 0x7F;
            break :blk if (lc > 0) @as(u32, 12) else @as(u32, 0);
        },
        3 => w4.nsfGetApuReg(12) & 0x0F, // Noise
        else => 0,
    };
}

fn getChannelPeriod(channel: u32) u32 {
    return switch (channel) {
        0 => w4.nsfGetApuReg(2) | ((w4.nsfGetApuReg(3) & 0x07) << 8), // Pulse 1
        1 => w4.nsfGetApuReg(6) | ((w4.nsfGetApuReg(7) & 0x07) << 8), // Pulse 2
        2 => w4.nsfGetApuReg(10) | ((w4.nsfGetApuReg(11) & 0x07) << 8), // Triangle
        3 => w4.nsfGetApuReg(14) & 0x0F, // Noise
        else => 0,
    };
}

fn getChannelFreqHz(channel: u32) u32 {
    const period = getChannelPeriod(channel);
    if (period == 0) return 0;
    if (channel == 3) {
        // Noise uses different formula (not really Hz, but period index)
        return period;
    }
    // CPU_FREQ / (16 * (period + 1)) for Pulse
    // CPU_FREQ / (32 * (period + 1)) for Triangle
    const divisor: u32 = if (channel == 2) 32 else 16;
    return 1789773 / (divisor * (period + 1));
}

// Frequency indicator smoothing
var smooth_freq: [4]u32 = .{ 0, 0, 0, 0 };

fn drawVisualizer() void {
    const base_y: i32 = 185;
    const bar_width: u32 = 40;
    const freq_bar_width: u32 = 6;
    const block_height: u32 = 8;
    const block_gap: u32 = 2;
    const max_blocks: u32 = 12;
    const spacing: u32 = 16;
    const start_x: i32 = 18;
    const freq_bar_height: u32 = max_blocks * (block_height + block_gap);

    // Update volumes and frequencies
    for (0..4) |i| {
        const current_vol = getChannelVolume(@intCast(i));

        // Smooth volume (fast attack, slow decay)
        if (current_vol > smooth_vol[i]) {
            smooth_vol[i] = current_vol;
        } else if (smooth_vol[i] > 0) {
            smooth_vol[i] -= 1;
        }

        // Peak hold
        if (smooth_vol[i] >= peak_vol[i]) {
            peak_vol[i] = smooth_vol[i];
            peak_hold[i] = 30;
        } else if (peak_hold[i] > 0) {
            peak_hold[i] -= 1;
        } else if (peak_vol[i] > 0) {
            peak_vol[i] -= 1;
        }

        // Smooth frequency for visual display
        const current_freq = getChannelFreqHz(@intCast(i));
        if (smooth_vol[i] > 0) {
            if (current_freq > smooth_freq[i]) {
                smooth_freq[i] = @min(smooth_freq[i] + 100, current_freq);
            } else if (current_freq < smooth_freq[i]) {
                smooth_freq[i] = if (smooth_freq[i] > 100) smooth_freq[i] - 100 else current_freq;
            }
        } else {
            smooth_freq[i] = 0;
        }
    }

    // Draw for each channel
    for (0..4) |i| {
        const x: i32 = start_x + @as(i32, @intCast(i)) * @as(i32, @intCast(bar_width + freq_bar_width + spacing));
        const vol = smooth_vol[i];
        const peak = peak_vol[i];

        // Number of blocks to draw
        const num_blocks: u32 = @min((vol * max_blocks + 7) / 15, max_blocks);
        const peak_block: u32 = @min((peak * max_blocks + 7) / 15, max_blocks);

        // Draw volume blocks
        var b: u32 = 0;
        while (b < max_blocks) : (b += 1) {
            const block_y: i32 = base_y - @as(i32, @intCast((b + 1) * (block_height + block_gap)));

            if (b < num_blocks) {
                // Filled block - color gradient
                if (b >= 10) {
                    w4.setFillColor(4);
                } else if (b >= 6) {
                    w4.setFillColor(3);
                } else {
                    w4.setFillColor(2);
                }
                w4.rect(x, block_y, bar_width, block_height);
            } else if (b < peak_block) {
                if (b == peak_block - 1) {
                    w4.setFillColor(4);
                    w4.rect(x, block_y, bar_width, block_height);
                }
            }
        }

        // Draw frequency indicator bar (right side of volume bar)
        const freq_x: i32 = x + @as(i32, @intCast(bar_width)) + 2;
        const freq_bar_top: i32 = base_y - @as(i32, @intCast(freq_bar_height));

        // Background track for frequency
        w4.setFillColor(2);
        w4.rect(freq_x, freq_bar_top, freq_bar_width, freq_bar_height);

        // Frequency indicator position (higher freq = higher position)
        if (smooth_vol[i] > 0 and i < 3) {
            // Map frequency to position: 100Hz-4000Hz range
            const freq = smooth_freq[i];
            const freq_clamped = @min(@max(freq, 100), 4000);
            // Log scale would be better, but linear is simpler
            const freq_pos: u32 = ((freq_clamped - 100) * (freq_bar_height - 6)) / 3900;
            const indicator_y: i32 = base_y - @as(i32, @intCast(freq_pos)) - 6;

            w4.setFillColor(4);
            w4.rect(freq_x, indicator_y, freq_bar_width, 6);
        } else if (i == 3 and smooth_vol[i] > 0) {
            // Noise: use period directly (0-15 range)
            const period = getChannelPeriod(3);
            const noise_pos: u32 = ((15 - period) * (freq_bar_height - 6)) / 15;
            const indicator_y: i32 = base_y - @as(i32, @intCast(noise_pos)) - 6;

            w4.setFillColor(4);
            w4.rect(freq_x, indicator_y, freq_bar_width, 6);
        }

        // Draw base line
        w4.setFillColor(2);
        w4.rect(x - 2, base_y, bar_width + freq_bar_width + 6, 2);
    }

    // Channel labels and icons
    const labels = [4][*:0]const u8{ "PULSE1", "PULSE2", "TRIANGLE", "NOISE" };
    const label_y: i32 = base_y + 8;
    const icon_y: i32 = base_y + 22;

    for (0..4) |i| {
        const x: i32 = start_x + @as(i32, @intCast(i)) * @as(i32, @intCast(bar_width + freq_bar_width + spacing));
        const active = smooth_vol[i] > 0;

        // Channel name
        w4.setFillColor(if (active) 4 else 2);
        const label_offset: i32 = switch (i) {
            0, 1 => 0,
            2 => -4,
            3 => 4,
            else => 0,
        };
        w4.text(labels[i], x + label_offset, label_y);

        // Wave icon
        w4.setFillColor(if (active) 3 else 2);
        switch (i) {
            0, 1 => {
                // Pulse: square wave
                w4.rect(x + 6, icon_y, 6, 8);
                w4.rect(x + 12, icon_y + 4, 6, 8);
                w4.rect(x + 18, icon_y, 6, 8);
                w4.rect(x + 24, icon_y + 4, 6, 8);
            },
            2 => {
                // Triangle wave
                w4.rect(x + 16, icon_y, 3, 3);
                w4.rect(x + 13, icon_y + 3, 9, 3);
                w4.rect(x + 10, icon_y + 6, 15, 3);
                w4.rect(x + 7, icon_y + 9, 21, 3);
            },
            3 => {
                // Noise: scattered dots
                w4.rect(x + 6, icon_y + 2, 3, 3);
                w4.rect(x + 16, icon_y, 3, 3);
                w4.rect(x + 12, icon_y + 5, 3, 3);
                w4.rect(x + 22, icon_y + 3, 3, 3);
                w4.rect(x + 8, icon_y + 9, 3, 3);
                w4.rect(x + 18, icon_y + 8, 3, 3);
                w4.rect(x + 28, icon_y + 6, 3, 3);
            },
            else => {},
        }
    }

    // Draw frequency scale on the right
    const scale_x: i32 = 248;
    const scale_top: i32 = base_y - @as(i32, @intCast(freq_bar_height));
    w4.setFillColor(2);
    w4.text("Hi", scale_x, scale_top);
    w4.text("Lo", scale_x, base_y - 10);
}

fn loadCurrentSong() void {
    const song = SONGS[current_song];
    load_result = w4.nsfLoad(song.data.ptr, @intCast(song.data.len));
    current_track = 0;
    if (load_result != 0) {
        w4.nsfPlay(0);
    }
}

fn drawUI() void {
    // Title bar background
    w4.setFillColor(2);
    w4.rect(0, 0, 256, 28);

    // Title
    w4.setFillColor(4);
    w4.text("NSF PLAYER", 80, 8);

    // Status icon (in title bar)
    const is_playing = w4.nsfIsPlaying() != 0;
    w4.setFillColor(if (is_playing) 4 else 3);
    if (is_playing) {
        // Play icon (triangle)
        w4.rect(200, 6, 4, 16);
        w4.rect(204, 8, 4, 12);
        w4.rect(208, 10, 4, 8);
        w4.rect(212, 12, 4, 4);
    } else {
        // Stop icon (square)
        w4.rect(200, 6, 16, 16);
    }

    // Song info area
    w4.setFillColor(3);
    w4.text("SONG", 16, 38);
    w4.setFillColor(4);
    w4.text(SONGS[current_song].name, 60, 38);

    // Song navigation arrows (right side, fixed position)
    w4.setFillColor(4);
    if (current_song > 0) {
        // Up arrow
        w4.rect(233, 34, 2, 2);
        w4.rect(231, 36, 6, 2);
        w4.rect(229, 38, 10, 2);
    }
    if (current_song + 1 < SONGS.len) {
        // Down arrow
        w4.rect(229, 42, 10, 2);
        w4.rect(231, 44, 6, 2);
        w4.rect(233, 46, 2, 2);
    }

    // Track info
    w4.setFillColor(3);
    w4.text("TRACK", 16, 52);
    w4.setFillColor(4);
    drawNumberLarge(current_track + 1, 70, 52);
    w4.setFillColor(3);
    w4.text("/", 110, 52);
    drawNumberLarge(w4.nsfTrackCount(), 125, 52);
}

fn drawNumberLarge(n: u32, x: i32, y: i32) void {
    var buf: [3]u8 = undefined;
    var num = n;
    var i: usize = 2;

    while (i > 0) {
        i -= 1;
        buf[i] = '0' + @as(u8, @intCast(num % 10));
        num /= 10;
    }
    buf[2] = 0;
    w4.text(&buf, x, y);
}

// ============================================================================
// Entry Points
// ============================================================================

export fn start() void {
    // Set palette - Cool blue/cyan style
    w4.PALETTE.* = .{
        0x0a1628, // Dark blue - background
        0x1a3a5c, // Medium blue
        0x4a9eb4, // Cyan
        0x8adbd8, // Bright cyan
    };

    // Load first song
    loadCurrentSong();
}

export fn update() void {
    frame_count += 1;

    // Handle input
    const gamepad = w4.GAMEPAD1.*;
    const just_pressed = gamepad & (gamepad ^ prev_gamepad);
    prev_gamepad = gamepad;

    const mouse = w4.MOUSE_BUTTONS.*;
    const mouse_clicked = mouse & (mouse ^ prev_mouse);
    prev_mouse = mouse;

    const track_count = w4.nsfTrackCount();

    // X button: Play
    if (just_pressed & w4.BUTTON_1 != 0) {
        w4.nsfPlay(current_track);
    }

    // Z button: Stop
    if (just_pressed & w4.BUTTON_2 != 0) {
        w4.nsfStop();
    }

    // Mouse click on play/stop button (X=200-216, Y=6-22)
    if (mouse_clicked & w4.MOUSE_LEFT != 0) {
        const mx = w4.MOUSE_X.*;
        const my = w4.MOUSE_Y.*;
        if (mx >= 200 and mx <= 216 and my >= 6 and my <= 22) {
            if (w4.nsfIsPlaying() != 0) {
                w4.nsfStop();
            } else {
                w4.nsfPlay(current_track);
            }
        }
    }

    // Left/Right: Change track
    if (just_pressed & w4.BUTTON_LEFT != 0) {
        if (current_track > 0) {
            current_track -= 1;
            w4.nsfPlay(current_track);
        }
    }
    if (just_pressed & w4.BUTTON_RIGHT != 0) {
        if (current_track + 1 < track_count) {
            current_track += 1;
            w4.nsfPlay(current_track);
        }
    }

    // Up/Down: Change song
    if (just_pressed & w4.BUTTON_UP != 0) {
        if (current_song > 0) {
            current_song -= 1;
            loadCurrentSong();
        }
    }
    if (just_pressed & w4.BUTTON_DOWN != 0) {
        if (current_song + 1 < SONGS.len) {
            current_song += 1;
            loadCurrentSong();
        }
    }

    // Clear screen (256x240)
    w4.setFillColor(1);
    w4.rect(0, 0, 256, 240);

    // Draw UI first (background)
    drawUI();

    // Draw visualizer
    drawVisualizer();
}
