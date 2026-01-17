/*
 * wasm4_nsf.cpp - NSF (NES Sound Format) Driver for FC PICO
 *
 * Includes a lightweight 6502 CPU emulator for running NSF code.
 * APU register writes ($4000-$4017) are captured and sent to the real Famicom APU.
 */

#include "wasm4_nsf.h"
#include "rp_system.h"
#include "Arduino.h"
#include <string.h>

extern rp_system sys;

// ============================================================================
// NSF Header Structure
// ============================================================================

struct NsfHeader {
    char magic[5];          // "NESM\x1A"
    uint8_t version;        // Version number (usually 1)
    uint8_t totalSongs;     // Total number of songs
    uint8_t startSong;      // Starting song (1-based)
    uint16_t loadAddr;      // Load address ($8000-$FFFF)
    uint16_t initAddr;      // Init address
    uint16_t playAddr;      // Play address
    char title[32];         // Title (null-terminated)
    char artist[32];        // Artist (null-terminated)
    char copyright[32];     // Copyright (null-terminated)
    uint16_t ntscSpeed;     // NTSC speed (in 1/1000000 sec)
    uint8_t bankswitch[8];  // Bankswitch values
    uint16_t palSpeed;      // PAL speed
    uint8_t palNtsc;        // PAL/NTSC flags
    uint8_t extraChip;      // Extra sound chip support
    uint8_t expansion[4];   // Reserved for expansion
};

// ============================================================================
// 6502 CPU State
// ============================================================================

static struct {
    uint8_t A;              // Accumulator
    uint8_t X;              // X register
    uint8_t Y;              // Y register
    uint8_t SP;             // Stack pointer
    uint8_t P;              // Status register
    uint16_t PC;            // Program counter
    bool running;           // CPU running flag
} cpu;

// Status register flags
#define FLAG_C  0x01    // Carry
#define FLAG_Z  0x02    // Zero
#define FLAG_I  0x04    // Interrupt disable
#define FLAG_D  0x08    // Decimal mode (not used in NES)
#define FLAG_B  0x10    // Break
#define FLAG_U  0x20    // Unused (always 1)
#define FLAG_V  0x40    // Overflow
#define FLAG_N  0x80    // Negative

// ============================================================================
// Memory
// ============================================================================

#define NSF_MEM_SIZE        0x10000
#define RAM_SIZE        0x0800
#define NSF_DATA_SIZE   0x8000  // $8000-$FFFF

static uint8_t ram[RAM_SIZE];           // $0000-$07FF (mirrored to $1FFF)
static uint8_t nsfData[NSF_DATA_SIZE];  // $8000-$FFFF
static uint16_t nsfLoadAddr;
static uint16_t nsfInitAddr;
static uint16_t nsfPlayAddr;

// ============================================================================
// NSF Player State
// ============================================================================

static struct {
    bool loaded;
    bool playing;
    bool paused;
    uint8_t currentTrack;
    uint8_t totalTracks;
    uint8_t silenceFrames;  // Frames to send silence before playing
    char title[32];
    char artist[32];
    char copyright[32];
} nsf;

// ============================================================================
// APU Register Buffer (for visualizer)
// ============================================================================

// APU registers $4000-$4017 (24 registers)
// These are captured when the 6502 writes to APU and can be read by games
static uint8_t apuRegs[24];

// ============================================================================
// Software Sweep Emulation
// ============================================================================
// NES APU sweep: 120Hz で更新 (60fps では2フレームに1回)
// $4001/$4005: EPPP NSSS
//   E = Enable, P = Period (divider), N = Negate, S = Shift
// new_period = period + (period >> shift) * (negate ? -1 : 1)
// Pulse1: negate uses one's complement (period - (period >> shift) - 1)
// Pulse2: negate uses two's complement (period - (period >> shift))

struct SweepState {
    bool enabled;
    uint8_t period;      // Divider period (0-7)
    bool negate;
    uint8_t shift;       // Shift amount (0-7)
    uint8_t divider;     // Current divider counter
    uint16_t targetPeriod;  // Calculated target period (for muting check)
    bool reload;         // Reload flag
};

static SweepState sweep[2];  // [0] = Pulse1, [1] = Pulse2
static uint8_t sweepFrameCounter = 0;  // For 120Hz timing (toggle every frame)

// Calculate target period for sweep
static uint16_t calcSweepTarget(int ch, uint16_t currentPeriod) {
    uint16_t delta = currentPeriod >> sweep[ch].shift;
    if (sweep[ch].negate) {
        if (ch == 0) {
            // Pulse1: one's complement (subtract delta + 1)
            return (delta > currentPeriod) ? 0 : currentPeriod - delta - 1;
        } else {
            // Pulse2: two's complement (subtract delta)
            return (delta > currentPeriod) ? 0 : currentPeriod - delta;
        }
    } else {
        return currentPeriod + delta;
    }
}

// Check if channel should be muted by sweep
static bool isSweepMuting(int ch, uint16_t currentPeriod) {
    // Mute if period < 8 or target period > 0x7FF
    if (currentPeriod < 8) return true;
    uint16_t target = calcSweepTarget(ch, currentPeriod);
    return target > 0x7FF;
}

// Update sweep for one channel (called at 120Hz)
static void updateSweepChannel(int ch) {
    uint8_t periodReg = (ch == 0) ? 2 : 6;  // $4002 or $4006
    uint8_t periodHiReg = (ch == 0) ? 3 : 7;  // $4003 or $4007

    uint16_t currentPeriod = apuRegs[periodReg] | ((apuRegs[periodHiReg] & 0x07) << 8);

    // Reload divider if flag set
    if (sweep[ch].reload) {
        if (sweep[ch].divider == 0 && sweep[ch].enabled && sweep[ch].shift > 0) {
            // Clock sweep
            if (!isSweepMuting(ch, currentPeriod)) {
                uint16_t newPeriod = calcSweepTarget(ch, currentPeriod);
                if (newPeriod <= 0x7FF) {
                    // Update period registers
                    apuRegs[periodReg] = newPeriod & 0xFF;
                    apuRegs[periodHiReg] = (apuRegs[periodHiReg] & 0xF8) | ((newPeriod >> 8) & 0x07);
                    // Queue the write to FC
                    sys.queueApuWrite(periodReg, apuRegs[periodReg]);
                    // Note: Don't write periodHiReg to avoid phase reset
                }
            }
        }
        sweep[ch].divider = sweep[ch].period;
        sweep[ch].reload = false;
    } else if (sweep[ch].divider > 0) {
        sweep[ch].divider--;
    } else {
        // Divider clocked to 0
        sweep[ch].divider = sweep[ch].period;
        if (sweep[ch].enabled && sweep[ch].shift > 0 && !isSweepMuting(ch, currentPeriod)) {
            uint16_t newPeriod = calcSweepTarget(ch, currentPeriod);
            if (newPeriod <= 0x7FF) {
                apuRegs[periodReg] = newPeriod & 0xFF;
                apuRegs[periodHiReg] = (apuRegs[periodHiReg] & 0xF8) | ((newPeriod >> 8) & 0x07);
                sys.queueApuWrite(periodReg, apuRegs[periodReg]);
            }
        }
    }
}

// Update sweep for both channels (called every frame at 60Hz)
static void updateSweep() {
    // NES sweep runs at 120Hz, so we update every other frame
    sweepFrameCounter++;
    if (sweepFrameCounter & 1) {
        updateSweepChannel(0);  // Pulse 1
        updateSweepChannel(1);  // Pulse 2
    }
}

// Debug: Set to 1 to enable APU register logging
#define NSF_DEBUG_APU 1
static uint32_t debugFrameCount = 0;

// Diagnostic: Frame rate monitoring
static uint32_t nsf_update_count = 0;
static uint32_t nsf_last_check_ms = 0;
static uint32_t nsf_frame_total = 0;

// ============================================================================
// Memory Access (with APU hooking)
// ============================================================================

static uint8_t memRead(uint16_t addr) {
    if (addr < 0x2000) {
        // RAM (mirrored)
        return ram[addr & 0x07FF];
    } else if (addr >= 0x8000) {
        // NSF ROM data
        return nsfData[addr - 0x8000];
    } else if (addr >= 0x4000 && addr < 0x4020) {
        // APU/IO registers - return 0 for reads
        return 0;
    }
    return 0;
}


static void memWrite(uint16_t addr, uint8_t value) {
    if (addr < 0x2000) {
        // RAM (mirrored)
        ram[addr & 0x07FF] = value;
    } else if (addr >= 0x4000 && addr < 0x4018) {
        // APU registers - forward to FC PICO APU
        // Phase reset for $4003/$4007/$400B/$400F is now controlled by
        // the write mask (m_apuWriteMask) in rp_system.cpp.
        // The mask is reset at the start of each frame in w4_nsfUpdate(),
        // and set when queueApuWrite() is called with these registers.
        uint8_t reg = addr - 0x4000;

        // Sweep register writes: parse parameters for software emulation
        // $4001 (Pulse1) / $4005 (Pulse2): EPPP NSSS
        if (reg == 0x01 || reg == 0x05) {
            int ch = (reg == 0x01) ? 0 : 1;
            sweep[ch].enabled = (value & 0x80) != 0;
            sweep[ch].period = (value >> 4) & 0x07;
            sweep[ch].negate = (value & 0x08) != 0;
            sweep[ch].shift = value & 0x07;
            sweep[ch].reload = true;  // Side effect: set reload flag
        }

        sys.queueApuWrite(reg, value);
        // Also store in local buffer for visualizer
        apuRegs[reg] = value;
    }
    // Other addresses are ignored
}

// Stack operations
static void push8(uint8_t value) {
    memWrite(0x0100 + cpu.SP, value);
    cpu.SP--;
}

static void push16(uint16_t value) {
    push8((value >> 8) & 0xFF);
    push8(value & 0xFF);
}

static uint8_t pop8() {
    cpu.SP++;
    return memRead(0x0100 + cpu.SP);
}

static uint16_t pop16() {
    uint16_t lo = pop8();
    uint16_t hi = pop8();
    return (hi << 8) | lo;
}

// ============================================================================
// 6502 CPU Helper Functions
// ============================================================================

static inline void setNZ(uint8_t value) {
    cpu.P &= ~(FLAG_N | FLAG_Z);
    if (value == 0) cpu.P |= FLAG_Z;
    if (value & 0x80) cpu.P |= FLAG_N;
}

static inline uint16_t read16(uint16_t addr) {
    return memRead(addr) | (memRead(addr + 1) << 8);
}

// Addressing mode helpers
static inline uint16_t addrZeroPage() {
    return memRead(cpu.PC++);
}

static inline uint16_t addrZeroPageX() {
    return (memRead(cpu.PC++) + cpu.X) & 0xFF;
}

static inline uint16_t addrZeroPageY() {
    return (memRead(cpu.PC++) + cpu.Y) & 0xFF;
}

static inline uint16_t addrAbsolute() {
    uint16_t addr = read16(cpu.PC);
    cpu.PC += 2;
    return addr;
}

static inline uint16_t addrAbsoluteX() {
    uint16_t addr = read16(cpu.PC) + cpu.X;
    cpu.PC += 2;
    return addr;
}

static inline uint16_t addrAbsoluteY() {
    uint16_t addr = read16(cpu.PC) + cpu.Y;
    cpu.PC += 2;
    return addr;
}

static inline uint16_t addrIndirectX() {
    uint8_t zp = (memRead(cpu.PC++) + cpu.X) & 0xFF;
    return memRead(zp) | (memRead((zp + 1) & 0xFF) << 8);
}

static inline uint16_t addrIndirectY() {
    uint8_t zp = memRead(cpu.PC++);
    return (memRead(zp) | (memRead((zp + 1) & 0xFF) << 8)) + cpu.Y;
}

// ============================================================================
// 6502 CPU Instructions
// ============================================================================

static void cpu_reset() {
    cpu.A = 0;
    cpu.X = 0;
    cpu.Y = 0;
    cpu.SP = 0xFD;
    cpu.P = FLAG_U | FLAG_I;
    cpu.PC = 0;
    cpu.running = false;
}

// Execute a single instruction
static void cpu_step() {
    uint8_t opcode = memRead(cpu.PC++);
    uint16_t addr;
    uint8_t val, tmp;
    int16_t result;

    switch (opcode) {
        // ===== Load/Store Operations =====
        case 0xA9: val = memRead(cpu.PC++); cpu.A = val; setNZ(cpu.A); break; // LDA #imm
        case 0xA5: cpu.A = memRead(addrZeroPage()); setNZ(cpu.A); break;      // LDA zp
        case 0xB5: cpu.A = memRead(addrZeroPageX()); setNZ(cpu.A); break;     // LDA zp,X
        case 0xAD: cpu.A = memRead(addrAbsolute()); setNZ(cpu.A); break;      // LDA abs
        case 0xBD: cpu.A = memRead(addrAbsoluteX()); setNZ(cpu.A); break;     // LDA abs,X
        case 0xB9: cpu.A = memRead(addrAbsoluteY()); setNZ(cpu.A); break;     // LDA abs,Y
        case 0xA1: cpu.A = memRead(addrIndirectX()); setNZ(cpu.A); break;     // LDA (zp,X)
        case 0xB1: cpu.A = memRead(addrIndirectY()); setNZ(cpu.A); break;     // LDA (zp),Y

        case 0xA2: val = memRead(cpu.PC++); cpu.X = val; setNZ(cpu.X); break; // LDX #imm
        case 0xA6: cpu.X = memRead(addrZeroPage()); setNZ(cpu.X); break;      // LDX zp
        case 0xB6: cpu.X = memRead(addrZeroPageY()); setNZ(cpu.X); break;     // LDX zp,Y
        case 0xAE: cpu.X = memRead(addrAbsolute()); setNZ(cpu.X); break;      // LDX abs
        case 0xBE: cpu.X = memRead(addrAbsoluteY()); setNZ(cpu.X); break;     // LDX abs,Y

        case 0xA0: val = memRead(cpu.PC++); cpu.Y = val; setNZ(cpu.Y); break; // LDY #imm
        case 0xA4: cpu.Y = memRead(addrZeroPage()); setNZ(cpu.Y); break;      // LDY zp
        case 0xB4: cpu.Y = memRead(addrZeroPageX()); setNZ(cpu.Y); break;     // LDY zp,X
        case 0xAC: cpu.Y = memRead(addrAbsolute()); setNZ(cpu.Y); break;      // LDY abs
        case 0xBC: cpu.Y = memRead(addrAbsoluteX()); setNZ(cpu.Y); break;     // LDY abs,X

        case 0x85: memWrite(addrZeroPage(), cpu.A); break;                     // STA zp
        case 0x95: memWrite(addrZeroPageX(), cpu.A); break;                    // STA zp,X
        case 0x8D: memWrite(addrAbsolute(), cpu.A); break;                     // STA abs
        case 0x9D: memWrite(addrAbsoluteX(), cpu.A); break;                    // STA abs,X
        case 0x99: memWrite(addrAbsoluteY(), cpu.A); break;                    // STA abs,Y
        case 0x81: memWrite(addrIndirectX(), cpu.A); break;                    // STA (zp,X)
        case 0x91: memWrite(addrIndirectY(), cpu.A); break;                    // STA (zp),Y

        case 0x86: memWrite(addrZeroPage(), cpu.X); break;                     // STX zp
        case 0x96: memWrite(addrZeroPageY(), cpu.X); break;                    // STX zp,Y
        case 0x8E: memWrite(addrAbsolute(), cpu.X); break;                     // STX abs

        case 0x84: memWrite(addrZeroPage(), cpu.Y); break;                     // STY zp
        case 0x94: memWrite(addrZeroPageX(), cpu.Y); break;                    // STY zp,X
        case 0x8C: memWrite(addrAbsolute(), cpu.Y); break;                     // STY abs

        // ===== Register Transfers =====
        case 0xAA: cpu.X = cpu.A; setNZ(cpu.X); break;  // TAX
        case 0xA8: cpu.Y = cpu.A; setNZ(cpu.Y); break;  // TAY
        case 0x8A: cpu.A = cpu.X; setNZ(cpu.A); break;  // TXA
        case 0x98: cpu.A = cpu.Y; setNZ(cpu.A); break;  // TYA
        case 0xBA: cpu.X = cpu.SP; setNZ(cpu.X); break; // TSX
        case 0x9A: cpu.SP = cpu.X; break;               // TXS

        // ===== Stack Operations =====
        case 0x48: push8(cpu.A); break;                                        // PHA
        case 0x08: push8(cpu.P | FLAG_B | FLAG_U); break;                      // PHP
        case 0x68: cpu.A = pop8(); setNZ(cpu.A); break;                        // PLA
        case 0x28: cpu.P = (pop8() & ~FLAG_B) | FLAG_U; break;                 // PLP

        // ===== Logical Operations =====
        case 0x29: cpu.A &= memRead(cpu.PC++); setNZ(cpu.A); break;            // AND #imm
        case 0x25: cpu.A &= memRead(addrZeroPage()); setNZ(cpu.A); break;      // AND zp
        case 0x35: cpu.A &= memRead(addrZeroPageX()); setNZ(cpu.A); break;     // AND zp,X
        case 0x2D: cpu.A &= memRead(addrAbsolute()); setNZ(cpu.A); break;      // AND abs
        case 0x3D: cpu.A &= memRead(addrAbsoluteX()); setNZ(cpu.A); break;     // AND abs,X
        case 0x39: cpu.A &= memRead(addrAbsoluteY()); setNZ(cpu.A); break;     // AND abs,Y
        case 0x21: cpu.A &= memRead(addrIndirectX()); setNZ(cpu.A); break;     // AND (zp,X)
        case 0x31: cpu.A &= memRead(addrIndirectY()); setNZ(cpu.A); break;     // AND (zp),Y

        case 0x49: cpu.A ^= memRead(cpu.PC++); setNZ(cpu.A); break;            // EOR #imm
        case 0x45: cpu.A ^= memRead(addrZeroPage()); setNZ(cpu.A); break;      // EOR zp
        case 0x55: cpu.A ^= memRead(addrZeroPageX()); setNZ(cpu.A); break;     // EOR zp,X
        case 0x4D: cpu.A ^= memRead(addrAbsolute()); setNZ(cpu.A); break;      // EOR abs
        case 0x5D: cpu.A ^= memRead(addrAbsoluteX()); setNZ(cpu.A); break;     // EOR abs,X
        case 0x59: cpu.A ^= memRead(addrAbsoluteY()); setNZ(cpu.A); break;     // EOR abs,Y
        case 0x41: cpu.A ^= memRead(addrIndirectX()); setNZ(cpu.A); break;     // EOR (zp,X)
        case 0x51: cpu.A ^= memRead(addrIndirectY()); setNZ(cpu.A); break;     // EOR (zp),Y

        case 0x09: cpu.A |= memRead(cpu.PC++); setNZ(cpu.A); break;            // ORA #imm
        case 0x05: cpu.A |= memRead(addrZeroPage()); setNZ(cpu.A); break;      // ORA zp
        case 0x15: cpu.A |= memRead(addrZeroPageX()); setNZ(cpu.A); break;     // ORA zp,X
        case 0x0D: cpu.A |= memRead(addrAbsolute()); setNZ(cpu.A); break;      // ORA abs
        case 0x1D: cpu.A |= memRead(addrAbsoluteX()); setNZ(cpu.A); break;     // ORA abs,X
        case 0x19: cpu.A |= memRead(addrAbsoluteY()); setNZ(cpu.A); break;     // ORA abs,Y
        case 0x01: cpu.A |= memRead(addrIndirectX()); setNZ(cpu.A); break;     // ORA (zp,X)
        case 0x11: cpu.A |= memRead(addrIndirectY()); setNZ(cpu.A); break;     // ORA (zp),Y

        case 0x24: // BIT zp
            val = memRead(addrZeroPage());
            cpu.P &= ~(FLAG_N | FLAG_V | FLAG_Z);
            if ((cpu.A & val) == 0) cpu.P |= FLAG_Z;
            cpu.P |= val & (FLAG_N | FLAG_V);
            break;
        case 0x2C: // BIT abs
            val = memRead(addrAbsolute());
            cpu.P &= ~(FLAG_N | FLAG_V | FLAG_Z);
            if ((cpu.A & val) == 0) cpu.P |= FLAG_Z;
            cpu.P |= val & (FLAG_N | FLAG_V);
            break;

        // ===== Arithmetic Operations =====
        case 0x69: // ADC #imm
            val = memRead(cpu.PC++);
            result = cpu.A + val + (cpu.P & FLAG_C);
            cpu.P &= ~(FLAG_C | FLAG_V | FLAG_N | FLAG_Z);
            if (result > 255) cpu.P |= FLAG_C;
            if (~(cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0x65: // ADC zp
            val = memRead(addrZeroPage());
            result = cpu.A + val + (cpu.P & FLAG_C);
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result > 255) cpu.P |= FLAG_C;
            if (~(cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0x75: // ADC zp,X
            val = memRead(addrZeroPageX());
            result = cpu.A + val + (cpu.P & FLAG_C);
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result > 255) cpu.P |= FLAG_C;
            if (~(cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0x6D: // ADC abs
            val = memRead(addrAbsolute());
            result = cpu.A + val + (cpu.P & FLAG_C);
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result > 255) cpu.P |= FLAG_C;
            if (~(cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0x7D: // ADC abs,X
            val = memRead(addrAbsoluteX());
            result = cpu.A + val + (cpu.P & FLAG_C);
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result > 255) cpu.P |= FLAG_C;
            if (~(cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0x79: // ADC abs,Y
            val = memRead(addrAbsoluteY());
            result = cpu.A + val + (cpu.P & FLAG_C);
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result > 255) cpu.P |= FLAG_C;
            if (~(cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0x61: // ADC (zp,X)
            val = memRead(addrIndirectX());
            result = cpu.A + val + (cpu.P & FLAG_C);
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result > 255) cpu.P |= FLAG_C;
            if (~(cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0x71: // ADC (zp),Y
            val = memRead(addrIndirectY());
            result = cpu.A + val + (cpu.P & FLAG_C);
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result > 255) cpu.P |= FLAG_C;
            if (~(cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;

        case 0xE9: // SBC #imm
            val = memRead(cpu.PC++);
            result = cpu.A - val - (1 - (cpu.P & FLAG_C));
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result >= 0) cpu.P |= FLAG_C;
            if ((cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0xE5: // SBC zp
            val = memRead(addrZeroPage());
            result = cpu.A - val - (1 - (cpu.P & FLAG_C));
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result >= 0) cpu.P |= FLAG_C;
            if ((cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0xF5: // SBC zp,X
            val = memRead(addrZeroPageX());
            result = cpu.A - val - (1 - (cpu.P & FLAG_C));
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result >= 0) cpu.P |= FLAG_C;
            if ((cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0xED: // SBC abs
            val = memRead(addrAbsolute());
            result = cpu.A - val - (1 - (cpu.P & FLAG_C));
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result >= 0) cpu.P |= FLAG_C;
            if ((cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0xFD: // SBC abs,X
            val = memRead(addrAbsoluteX());
            result = cpu.A - val - (1 - (cpu.P & FLAG_C));
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result >= 0) cpu.P |= FLAG_C;
            if ((cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0xF9: // SBC abs,Y
            val = memRead(addrAbsoluteY());
            result = cpu.A - val - (1 - (cpu.P & FLAG_C));
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result >= 0) cpu.P |= FLAG_C;
            if ((cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0xE1: // SBC (zp,X)
            val = memRead(addrIndirectX());
            result = cpu.A - val - (1 - (cpu.P & FLAG_C));
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result >= 0) cpu.P |= FLAG_C;
            if ((cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;
        case 0xF1: // SBC (zp),Y
            val = memRead(addrIndirectY());
            result = cpu.A - val - (1 - (cpu.P & FLAG_C));
            cpu.P &= ~(FLAG_C | FLAG_V);
            if (result >= 0) cpu.P |= FLAG_C;
            if ((cpu.A ^ val) & (cpu.A ^ result) & 0x80) cpu.P |= FLAG_V;
            cpu.A = result & 0xFF;
            setNZ(cpu.A);
            break;

        // ===== Compare Operations =====
        case 0xC9: val = memRead(cpu.PC++); tmp = cpu.A - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.A >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break; // CMP #imm
        case 0xC5: val = memRead(addrZeroPage()); tmp = cpu.A - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.A >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break;
        case 0xD5: val = memRead(addrZeroPageX()); tmp = cpu.A - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.A >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break;
        case 0xCD: val = memRead(addrAbsolute()); tmp = cpu.A - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.A >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break;
        case 0xDD: val = memRead(addrAbsoluteX()); tmp = cpu.A - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.A >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break;
        case 0xD9: val = memRead(addrAbsoluteY()); tmp = cpu.A - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.A >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break;
        case 0xC1: val = memRead(addrIndirectX()); tmp = cpu.A - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.A >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break;
        case 0xD1: val = memRead(addrIndirectY()); tmp = cpu.A - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.A >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break;

        case 0xE0: val = memRead(cpu.PC++); tmp = cpu.X - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.X >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break; // CPX #imm
        case 0xE4: val = memRead(addrZeroPage()); tmp = cpu.X - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.X >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break;
        case 0xEC: val = memRead(addrAbsolute()); tmp = cpu.X - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.X >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break;

        case 0xC0: val = memRead(cpu.PC++); tmp = cpu.Y - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.Y >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break; // CPY #imm
        case 0xC4: val = memRead(addrZeroPage()); tmp = cpu.Y - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.Y >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break;
        case 0xCC: val = memRead(addrAbsolute()); tmp = cpu.Y - val; cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (cpu.Y >= val) cpu.P |= FLAG_C; if (tmp == 0) cpu.P |= FLAG_Z; if (tmp & 0x80) cpu.P |= FLAG_N; break;

        // ===== Increment/Decrement =====
        case 0xE6: addr = addrZeroPage(); val = memRead(addr) + 1; memWrite(addr, val); setNZ(val); break; // INC zp
        case 0xF6: addr = addrZeroPageX(); val = memRead(addr) + 1; memWrite(addr, val); setNZ(val); break; // INC zp,X
        case 0xEE: addr = addrAbsolute(); val = memRead(addr) + 1; memWrite(addr, val); setNZ(val); break; // INC abs
        case 0xFE: addr = addrAbsoluteX(); val = memRead(addr) + 1; memWrite(addr, val); setNZ(val); break; // INC abs,X

        case 0xC6: addr = addrZeroPage(); val = memRead(addr) - 1; memWrite(addr, val); setNZ(val); break; // DEC zp
        case 0xD6: addr = addrZeroPageX(); val = memRead(addr) - 1; memWrite(addr, val); setNZ(val); break; // DEC zp,X
        case 0xCE: addr = addrAbsolute(); val = memRead(addr) - 1; memWrite(addr, val); setNZ(val); break; // DEC abs
        case 0xDE: addr = addrAbsoluteX(); val = memRead(addr) - 1; memWrite(addr, val); setNZ(val); break; // DEC abs,X

        case 0xE8: cpu.X++; setNZ(cpu.X); break; // INX
        case 0xC8: cpu.Y++; setNZ(cpu.Y); break; // INY
        case 0xCA: cpu.X--; setNZ(cpu.X); break; // DEX
        case 0x88: cpu.Y--; setNZ(cpu.Y); break; // DEY

        // ===== Shifts =====
        case 0x0A: cpu.P = (cpu.P & ~FLAG_C) | (cpu.A >> 7); cpu.A <<= 1; setNZ(cpu.A); break; // ASL A
        case 0x06: addr = addrZeroPage(); val = memRead(addr); cpu.P = (cpu.P & ~FLAG_C) | (val >> 7); val <<= 1; memWrite(addr, val); setNZ(val); break;
        case 0x16: addr = addrZeroPageX(); val = memRead(addr); cpu.P = (cpu.P & ~FLAG_C) | (val >> 7); val <<= 1; memWrite(addr, val); setNZ(val); break;
        case 0x0E: addr = addrAbsolute(); val = memRead(addr); cpu.P = (cpu.P & ~FLAG_C) | (val >> 7); val <<= 1; memWrite(addr, val); setNZ(val); break;
        case 0x1E: addr = addrAbsoluteX(); val = memRead(addr); cpu.P = (cpu.P & ~FLAG_C) | (val >> 7); val <<= 1; memWrite(addr, val); setNZ(val); break;

        case 0x4A: cpu.P = (cpu.P & ~FLAG_C) | (cpu.A & 1); cpu.A >>= 1; setNZ(cpu.A); break; // LSR A
        case 0x46: addr = addrZeroPage(); val = memRead(addr); cpu.P = (cpu.P & ~FLAG_C) | (val & 1); val >>= 1; memWrite(addr, val); setNZ(val); break;
        case 0x56: addr = addrZeroPageX(); val = memRead(addr); cpu.P = (cpu.P & ~FLAG_C) | (val & 1); val >>= 1; memWrite(addr, val); setNZ(val); break;
        case 0x4E: addr = addrAbsolute(); val = memRead(addr); cpu.P = (cpu.P & ~FLAG_C) | (val & 1); val >>= 1; memWrite(addr, val); setNZ(val); break;
        case 0x5E: addr = addrAbsoluteX(); val = memRead(addr); cpu.P = (cpu.P & ~FLAG_C) | (val & 1); val >>= 1; memWrite(addr, val); setNZ(val); break;

        case 0x2A: tmp = cpu.P & FLAG_C; cpu.P = (cpu.P & ~FLAG_C) | (cpu.A >> 7); cpu.A = (cpu.A << 1) | tmp; setNZ(cpu.A); break; // ROL A
        case 0x26: addr = addrZeroPage(); val = memRead(addr); tmp = cpu.P & FLAG_C; cpu.P = (cpu.P & ~FLAG_C) | (val >> 7); val = (val << 1) | tmp; memWrite(addr, val); setNZ(val); break;
        case 0x36: addr = addrZeroPageX(); val = memRead(addr); tmp = cpu.P & FLAG_C; cpu.P = (cpu.P & ~FLAG_C) | (val >> 7); val = (val << 1) | tmp; memWrite(addr, val); setNZ(val); break;
        case 0x2E: addr = addrAbsolute(); val = memRead(addr); tmp = cpu.P & FLAG_C; cpu.P = (cpu.P & ~FLAG_C) | (val >> 7); val = (val << 1) | tmp; memWrite(addr, val); setNZ(val); break;
        case 0x3E: addr = addrAbsoluteX(); val = memRead(addr); tmp = cpu.P & FLAG_C; cpu.P = (cpu.P & ~FLAG_C) | (val >> 7); val = (val << 1) | tmp; memWrite(addr, val); setNZ(val); break;

        case 0x6A: tmp = cpu.P & FLAG_C; cpu.P = (cpu.P & ~FLAG_C) | (cpu.A & 1); cpu.A = (cpu.A >> 1) | (tmp << 7); setNZ(cpu.A); break; // ROR A
        case 0x66: addr = addrZeroPage(); val = memRead(addr); tmp = cpu.P & FLAG_C; cpu.P = (cpu.P & ~FLAG_C) | (val & 1); val = (val >> 1) | (tmp << 7); memWrite(addr, val); setNZ(val); break;
        case 0x76: addr = addrZeroPageX(); val = memRead(addr); tmp = cpu.P & FLAG_C; cpu.P = (cpu.P & ~FLAG_C) | (val & 1); val = (val >> 1) | (tmp << 7); memWrite(addr, val); setNZ(val); break;
        case 0x6E: addr = addrAbsolute(); val = memRead(addr); tmp = cpu.P & FLAG_C; cpu.P = (cpu.P & ~FLAG_C) | (val & 1); val = (val >> 1) | (tmp << 7); memWrite(addr, val); setNZ(val); break;
        case 0x7E: addr = addrAbsoluteX(); val = memRead(addr); tmp = cpu.P & FLAG_C; cpu.P = (cpu.P & ~FLAG_C) | (val & 1); val = (val >> 1) | (tmp << 7); memWrite(addr, val); setNZ(val); break;

        // ===== Jumps and Calls =====
        case 0x4C: cpu.PC = addrAbsolute(); break; // JMP abs
        case 0x6C: // JMP (ind)
            addr = read16(cpu.PC);
            // 6502 bug: if addr is $xxFF, high byte comes from $xx00, not $xx00+1
            cpu.PC = memRead(addr) | (memRead((addr & 0xFF00) | ((addr + 1) & 0xFF)) << 8);
            break;

        case 0x20: // JSR abs
            addr = read16(cpu.PC);
            cpu.PC += 2;
            push16(cpu.PC - 1);
            cpu.PC = addr;
            break;

        case 0x60: cpu.PC = pop16() + 1; break; // RTS

        case 0x40: // RTI
            cpu.P = (pop8() & ~FLAG_B) | FLAG_U;
            cpu.PC = pop16();
            break;

        // ===== Branches =====
        case 0x90: val = memRead(cpu.PC++); if (!(cpu.P & FLAG_C)) cpu.PC += (int8_t)val; break; // BCC
        case 0xB0: val = memRead(cpu.PC++); if (cpu.P & FLAG_C) cpu.PC += (int8_t)val; break;   // BCS
        case 0xF0: val = memRead(cpu.PC++); if (cpu.P & FLAG_Z) cpu.PC += (int8_t)val; break;   // BEQ
        case 0xD0: val = memRead(cpu.PC++); if (!(cpu.P & FLAG_Z)) cpu.PC += (int8_t)val; break; // BNE
        case 0x30: val = memRead(cpu.PC++); if (cpu.P & FLAG_N) cpu.PC += (int8_t)val; break;   // BMI
        case 0x10: val = memRead(cpu.PC++); if (!(cpu.P & FLAG_N)) cpu.PC += (int8_t)val; break; // BPL
        case 0x50: val = memRead(cpu.PC++); if (!(cpu.P & FLAG_V)) cpu.PC += (int8_t)val; break; // BVC
        case 0x70: val = memRead(cpu.PC++); if (cpu.P & FLAG_V) cpu.PC += (int8_t)val; break;   // BVS

        // ===== Status Flag Changes =====
        case 0x18: cpu.P &= ~FLAG_C; break; // CLC
        case 0x38: cpu.P |= FLAG_C; break;  // SEC
        case 0x58: cpu.P &= ~FLAG_I; break; // CLI
        case 0x78: cpu.P |= FLAG_I; break;  // SEI
        case 0xD8: cpu.P &= ~FLAG_D; break; // CLD
        case 0xF8: cpu.P |= FLAG_D; break;  // SED
        case 0xB8: cpu.P &= ~FLAG_V; break; // CLV

        // ===== System =====
        case 0x00: // BRK
            cpu.PC++;
            push16(cpu.PC);
            push8(cpu.P | FLAG_B | FLAG_U);
            cpu.P |= FLAG_I;
            cpu.PC = read16(0xFFFE);
            break;

        case 0xEA: break; // NOP

        // Unofficial NOPs
        case 0x1A: case 0x3A: case 0x5A: case 0x7A: case 0xDA: case 0xFA: break;
        case 0x80: case 0x82: case 0x89: case 0xC2: case 0xE2: cpu.PC++; break;
        case 0x04: case 0x44: case 0x64: cpu.PC++; break;
        case 0x14: case 0x34: case 0x54: case 0x74: case 0xD4: case 0xF4: cpu.PC++; break;
        case 0x0C: cpu.PC += 2; break;
        case 0x1C: case 0x3C: case 0x5C: case 0x7C: case 0xDC: case 0xFC: cpu.PC += 2; break;

        default:
            // Unknown opcode - log and stop execution
            Serial.printf("NSF: Unknown opcode $%02X at PC=$%04X (Track %d)\n", opcode, cpu.PC - 1, nsf.currentTrack);
            cpu.running = false;
            break;
    }
}

// Run CPU until RTS from play routine
static void cpu_run(uint32_t maxCycles) {
    cpu.running = true;
    uint32_t cycles = 0;
    while (cpu.running && cycles < maxCycles) {
        cpu_step();
        cycles++;
        // Stop if we returned to address 0 (our sentinel)
        if (cpu.PC == 0x0000) {
            break;
        }
    }
}

// ============================================================================
// NSF Public API Implementation
// ============================================================================

void w4_nsfInit(void) {
    memset(&nsf, 0, sizeof(nsf));
    memset(ram, 0, sizeof(ram));
    memset(nsfData, 0, sizeof(nsfData));
    memset(apuRegs, 0, sizeof(apuRegs));
    cpu_reset();
}

uint32_t w4_nsfLoad(const uint8_t* data, uint32_t size) {
    if (size < NSF_HEADER_SIZE) {
        return 0;
    }

    // Check magic
    if (memcmp(data, NSF_MAGIC, 5) != 0) {
        return 0;
    }

    const NsfHeader* hdr = (const NsfHeader*)data;

    // Store metadata
    nsf.totalTracks = hdr->totalSongs;
    nsf.currentTrack = hdr->startSong - 1;  // Convert to 0-based
    memcpy(nsf.title, hdr->title, 32);
    memcpy(nsf.artist, hdr->artist, 32);
    memcpy(nsf.copyright, hdr->copyright, 32);

    // Store addresses
    nsfLoadAddr = hdr->loadAddr;
    nsfInitAddr = hdr->initAddr;
    nsfPlayAddr = hdr->playAddr;

    // Check for bankswitch (not supported yet)
    bool hasBanks = false;
    for (int i = 0; i < 8; i++) {
        if (hdr->bankswitch[i] != 0) {
            hasBanks = true;
            break;
        }
    }
    if (hasBanks) {
        // Bankswitch NSFs not supported
        return 0;
    }

    // Copy NSF data to memory
    const uint8_t* nsfCode = data + NSF_HEADER_SIZE;
    uint32_t codeSize = size - NSF_HEADER_SIZE;
    if (codeSize > NSF_DATA_SIZE) {
        codeSize = NSF_DATA_SIZE;
    }

    // Clear NSF memory area
    memset(nsfData, 0, sizeof(nsfData));

    // Load at the specified address
    uint16_t offset = nsfLoadAddr - 0x8000;
    if (offset + codeSize <= NSF_DATA_SIZE) {
        memcpy(nsfData + offset, nsfCode, codeSize);
    }

    nsf.loaded = true;
    nsf.playing = false;
    nsf.paused = false;

    return 1;
}

void w4_nsfPlay(uint32_t track) {
    if (!nsf.loaded) {
        return;
    }
    if (track >= nsf.totalTracks) track = 0;

    Serial.printf("NSF: Playing track %d (INIT=$%04X, PLAY=$%04X)\n", track, nsfInitAddr, nsfPlayAddr);

    // Stop current playback first
    nsf.playing = false;

    // Reset debug frame counter
    debugFrameCount = 0;

    // Reset APU state for new track (clear previous register values)
    sys.resetApuState();

    // Clear RAM
    memset(ram, 0, sizeof(ram));

    // Reset CPU
    cpu_reset();

    // Clear local APU register buffer
    memset(apuRegs, 0, sizeof(apuRegs));

    // Reset software sweep state
    memset(sweep, 0, sizeof(sweep));
    sweepFrameCounter = 0;

    // Set up INIT call
    // A = track number (0-based), X = PAL/NTSC (0 = NTSC)
    cpu.A = track;
    cpu.X = 0;  // NTSC
    cpu.SP = 0xFD;
    cpu.P = FLAG_U | FLAG_I;

    // Push a fake return address that will stop execution
    // We'll use $FFFF as a sentinel
    ram[0x01FD] = 0xFF;
    ram[0x01FE] = 0xFF;
    cpu.SP = 0xFC;

    // Jump to INIT
    cpu.PC = nsfInitAddr;

    // Run INIT (limit cycles to prevent infinite loop)
    cpu_run(100000);

    nsf.currentTrack = track;
    nsf.playing = true;
    nsf.paused = false;
    nsf.silenceFrames = 2;  // Send silence for 2 frames before playing
}

void w4_nsfStop(void) {
    nsf.playing = false;
    nsf.paused = false;

    // Silence all channels
    for (int i = 0; i < 0x14; i++) {
        sys.queueApuWrite(i, 0);
    }
}

void w4_nsfPause(void) {
    if (nsf.playing && !nsf.paused) {
        nsf.paused = true;
        // Silence channels but keep state
        sys.queueApuWrite(0x15, 0x00);
    }
}

void w4_nsfResume(void) {
    if (nsf.loaded && nsf.paused) {
        nsf.paused = false;
        nsf.playing = true;
        // Re-enable channels
        sys.queueApuWrite(0x15, 0x0F);
    }
}

void w4_nsfUpdate(void) {
    if (!nsf.playing || nsf.paused) return;

    // Diagnostic: Count NSF updates per second
    nsf_update_count++;
    nsf_frame_total++;
    uint32_t now_ms = millis();
    if (now_ms - nsf_last_check_ms >= 1000) {
        if (nsf_update_count != 60) {
            Serial.printf("NSF: %d fps (expected 60) total=%d\n", nsf_update_count, nsf_frame_total);
        }
        nsf_update_count = 0;
        nsf_last_check_ms = now_ms;
    }

    // Send silence for first few frames to clear previous track's sound
    if (nsf.silenceFrames > 0) {
        nsf.silenceFrames--;
        // Send silence commands
        sys.queueApuWrite(0x15, 0x00);  // Disable all channels
        for (int i = 0; i < 0x14; i++) {
            sys.queueApuWrite(i, 0);
        }
        return;
    }

    // Reset APU write flags for this frame
    // Only registers written by NSF this frame will be forwarded to FC
    // This prevents unnecessary phase resets on $4003/$4007
    sys.resetApuWriteFlags();

    // Re-enable all channels (only needed on first real play frame)
    sys.queueApuWrite(0x15, 0x0F);

    // Set up PLAY call
    // Push return address
    cpu.SP = 0xFD;
    ram[0x01FD] = 0xFF;
    ram[0x01FE] = 0xFF;
    cpu.SP = 0xFC;

    // Jump to PLAY
    cpu.PC = nsfPlayAddr;

    // Run PLAY (limit cycles)
    cpu_run(30000);

    // Software sweep emulation (runs at 120Hz, updates every other frame)
    updateSweep();

#if NSF_DEBUG_APU
    // Log APU registers every 60 frames (1 second)
    debugFrameCount++;
    if (debugFrameCount % 60 == 0) {
        // Pulse 1: $4000-$4003
        uint16_t p1_period = apuRegs[2] | ((apuRegs[3] & 0x07) << 8);
        uint32_t p1_freq = (p1_period > 0) ? 1789773 / (16 * (p1_period + 1)) : 0;

        // Pulse 2: $4004-$4007
        uint16_t p2_period = apuRegs[6] | ((apuRegs[7] & 0x07) << 8);
        uint32_t p2_freq = (p2_period > 0) ? 1789773 / (16 * (p2_period + 1)) : 0;

        // Triangle: $4008-$400B
        uint16_t tri_period = apuRegs[10] | ((apuRegs[11] & 0x07) << 8);
        uint32_t tri_freq = (tri_period > 0) ? 1789773 / (32 * (tri_period + 1)) : 0;

        Serial.printf("Track %d | P1: vol=%02X sweep=%02X period=%03X (%dHz) | P2: vol=%02X sweep=%02X period=%03X (%dHz) | Tri: lc=%02X period=%03X (%dHz)\n",
            nsf.currentTrack,
            apuRegs[0] & 0x0F, apuRegs[1], p1_period, p1_freq,
            apuRegs[4] & 0x0F, apuRegs[5], p2_period, p2_freq,
            apuRegs[8] & 0x7F, tri_period, tri_freq);
    }
#endif
}

uint32_t w4_nsfIsPlaying(void) {
    return nsf.playing && !nsf.paused ? 1 : 0;
}

uint32_t w4_nsfTrackCount(void) {
    return nsf.loaded ? nsf.totalTracks : 0;
}

uint32_t w4_nsfCurrentTrack(void) {
    return nsf.currentTrack;
}

void w4_nsfGetInfo(char* title, char* artist, char* copyright) {
    if (title) memcpy(title, nsf.title, 32);
    if (artist) memcpy(artist, nsf.artist, 32);
    if (copyright) memcpy(copyright, nsf.copyright, 32);
}

uint32_t w4_nsfGetApuReg(uint32_t reg) {
    if (reg < 24) {
        return apuRegs[reg];
    }
    return 0;
}
