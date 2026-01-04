/**
 * NSF (NES Sound Format) Player for Web Runtime
 *
 * Contains a lightweight 6502 CPU emulator for running NSF code.
 * APU register writes ($4000-$4017) are captured and sent to the APU AudioWorklet.
 */

// =============================================================================
// NSF Header Constants
// =============================================================================

const NSF_HEADER_SIZE = 128;
const NSF_MAGIC = [0x4E, 0x45, 0x53, 0x4D, 0x1A]; // "NESM\x1A"
const NSF_MAX_SIZE = 128 * 1024; // 128KB max NSF data

// =============================================================================
// 6502 CPU Status Flags
// =============================================================================

const FLAG_C = 0x01;  // Carry
const FLAG_Z = 0x02;  // Zero
const FLAG_I = 0x04;  // Interrupt disable
const FLAG_D = 0x08;  // Decimal mode (not used in NES)
const FLAG_B = 0x10;  // Break
const FLAG_U = 0x20;  // Unused (always 1)
const FLAG_V = 0x40;  // Overflow
const FLAG_N = 0x80;  // Negative

// =============================================================================
// NSF Player Class
// =============================================================================

class NsfPlayer {
    constructor(apuNode) {
        this.apuNode = apuNode;

        // NSF metadata
        this.loaded = false;
        this.playing = false;
        this.paused = false;
        this.currentTrack = 0;
        this.totalTracks = 0;
        this.title = '';
        this.artist = '';
        this.copyright = '';

        // NSF addresses
        this.loadAddr = 0;
        this.initAddr = 0;
        this.playAddr = 0;

        // Memory
        this.ram = new Uint8Array(0x800);      // $0000-$07FF (mirrored to $1FFF)
        this.nsfData = new Uint8Array(0x8000); // $8000-$FFFF

        // 6502 CPU state
        this.cpu = {
            A: 0,    // Accumulator
            X: 0,    // X register
            Y: 0,    // Y register
            SP: 0,   // Stack pointer
            P: 0,    // Status register
            PC: 0,   // Program counter
            running: false
        };

        // APU write queue (batched for performance)
        this.apuWriteQueue = [];

        // APU register buffer for visualizer (24 registers: $4000-$4017)
        this.apuRegs = new Uint8Array(24);

        // Frame timing
        this.frameInterval = null;
    }

    // =========================================================================
    // Memory Access
    // =========================================================================

    memRead(addr) {
        addr &= 0xFFFF;

        if (addr < 0x2000) {
            // RAM (mirrored)
            return this.ram[addr & 0x07FF];
        } else if (addr >= 0x8000) {
            // NSF ROM data
            return this.nsfData[addr - 0x8000];
        } else if (addr >= 0x4000 && addr < 0x4020) {
            // APU/IO registers - return 0 for reads
            return 0;
        }
        return 0;
    }

    memWrite(addr, value) {
        addr &= 0xFFFF;
        value &= 0xFF;

        if (addr < 0x2000) {
            // RAM (mirrored)
            this.ram[addr & 0x07FF] = value;
        } else if (addr >= 0x4000 && addr < 0x4018) {
            // APU registers - queue for sending to AudioWorklet
            const reg = addr - 0x4000;
            this.apuWriteQueue.push({ register: reg, value: value });
            // Store for visualizer
            this.apuRegs[reg] = value;
        }
        // Other addresses are ignored
    }

    read16(addr) {
        return this.memRead(addr) | (this.memRead(addr + 1) << 8);
    }

    // Stack operations
    push8(value) {
        this.memWrite(0x0100 + this.cpu.SP, value);
        this.cpu.SP = (this.cpu.SP - 1) & 0xFF;
    }

    push16(value) {
        this.push8((value >> 8) & 0xFF);
        this.push8(value & 0xFF);
    }

    pop8() {
        this.cpu.SP = (this.cpu.SP + 1) & 0xFF;
        return this.memRead(0x0100 + this.cpu.SP);
    }

    pop16() {
        const lo = this.pop8();
        const hi = this.pop8();
        return (hi << 8) | lo;
    }

    // =========================================================================
    // 6502 CPU Helper Functions
    // =========================================================================

    setNZ(value) {
        this.cpu.P &= ~(FLAG_N | FLAG_Z);
        if ((value & 0xFF) === 0) this.cpu.P |= FLAG_Z;
        if (value & 0x80) this.cpu.P |= FLAG_N;
    }

    // Addressing modes
    addrZeroPage() {
        return this.memRead(this.cpu.PC++);
    }

    addrZeroPageX() {
        return (this.memRead(this.cpu.PC++) + this.cpu.X) & 0xFF;
    }

    addrZeroPageY() {
        return (this.memRead(this.cpu.PC++) + this.cpu.Y) & 0xFF;
    }

    addrAbsolute() {
        const addr = this.read16(this.cpu.PC);
        this.cpu.PC += 2;
        return addr;
    }

    addrAbsoluteX() {
        const addr = (this.read16(this.cpu.PC) + this.cpu.X) & 0xFFFF;
        this.cpu.PC += 2;
        return addr;
    }

    addrAbsoluteY() {
        const addr = (this.read16(this.cpu.PC) + this.cpu.Y) & 0xFFFF;
        this.cpu.PC += 2;
        return addr;
    }

    addrIndirectX() {
        const zp = (this.memRead(this.cpu.PC++) + this.cpu.X) & 0xFF;
        return this.memRead(zp) | (this.memRead((zp + 1) & 0xFF) << 8);
    }

    addrIndirectY() {
        const zp = this.memRead(this.cpu.PC++);
        return ((this.memRead(zp) | (this.memRead((zp + 1) & 0xFF) << 8)) + this.cpu.Y) & 0xFFFF;
    }

    // =========================================================================
    // 6502 CPU Instructions
    // =========================================================================

    cpuReset() {
        this.cpu.A = 0;
        this.cpu.X = 0;
        this.cpu.Y = 0;
        this.cpu.SP = 0xFD;
        this.cpu.P = FLAG_U | FLAG_I;
        this.cpu.PC = 0;
        this.cpu.running = false;
    }

    cpuStep() {
        const opcode = this.memRead(this.cpu.PC++);
        let addr, val, tmp, result;

        switch (opcode) {
            // ===== Load/Store Operations =====
            case 0xA9: this.cpu.A = this.memRead(this.cpu.PC++); this.setNZ(this.cpu.A); break; // LDA #imm
            case 0xA5: this.cpu.A = this.memRead(this.addrZeroPage()); this.setNZ(this.cpu.A); break;
            case 0xB5: this.cpu.A = this.memRead(this.addrZeroPageX()); this.setNZ(this.cpu.A); break;
            case 0xAD: this.cpu.A = this.memRead(this.addrAbsolute()); this.setNZ(this.cpu.A); break;
            case 0xBD: this.cpu.A = this.memRead(this.addrAbsoluteX()); this.setNZ(this.cpu.A); break;
            case 0xB9: this.cpu.A = this.memRead(this.addrAbsoluteY()); this.setNZ(this.cpu.A); break;
            case 0xA1: this.cpu.A = this.memRead(this.addrIndirectX()); this.setNZ(this.cpu.A); break;
            case 0xB1: this.cpu.A = this.memRead(this.addrIndirectY()); this.setNZ(this.cpu.A); break;

            case 0xA2: this.cpu.X = this.memRead(this.cpu.PC++); this.setNZ(this.cpu.X); break; // LDX #imm
            case 0xA6: this.cpu.X = this.memRead(this.addrZeroPage()); this.setNZ(this.cpu.X); break;
            case 0xB6: this.cpu.X = this.memRead(this.addrZeroPageY()); this.setNZ(this.cpu.X); break;
            case 0xAE: this.cpu.X = this.memRead(this.addrAbsolute()); this.setNZ(this.cpu.X); break;
            case 0xBE: this.cpu.X = this.memRead(this.addrAbsoluteY()); this.setNZ(this.cpu.X); break;

            case 0xA0: this.cpu.Y = this.memRead(this.cpu.PC++); this.setNZ(this.cpu.Y); break; // LDY #imm
            case 0xA4: this.cpu.Y = this.memRead(this.addrZeroPage()); this.setNZ(this.cpu.Y); break;
            case 0xB4: this.cpu.Y = this.memRead(this.addrZeroPageX()); this.setNZ(this.cpu.Y); break;
            case 0xAC: this.cpu.Y = this.memRead(this.addrAbsolute()); this.setNZ(this.cpu.Y); break;
            case 0xBC: this.cpu.Y = this.memRead(this.addrAbsoluteX()); this.setNZ(this.cpu.Y); break;

            case 0x85: this.memWrite(this.addrZeroPage(), this.cpu.A); break; // STA
            case 0x95: this.memWrite(this.addrZeroPageX(), this.cpu.A); break;
            case 0x8D: this.memWrite(this.addrAbsolute(), this.cpu.A); break;
            case 0x9D: this.memWrite(this.addrAbsoluteX(), this.cpu.A); break;
            case 0x99: this.memWrite(this.addrAbsoluteY(), this.cpu.A); break;
            case 0x81: this.memWrite(this.addrIndirectX(), this.cpu.A); break;
            case 0x91: this.memWrite(this.addrIndirectY(), this.cpu.A); break;

            case 0x86: this.memWrite(this.addrZeroPage(), this.cpu.X); break; // STX
            case 0x96: this.memWrite(this.addrZeroPageY(), this.cpu.X); break;
            case 0x8E: this.memWrite(this.addrAbsolute(), this.cpu.X); break;

            case 0x84: this.memWrite(this.addrZeroPage(), this.cpu.Y); break; // STY
            case 0x94: this.memWrite(this.addrZeroPageX(), this.cpu.Y); break;
            case 0x8C: this.memWrite(this.addrAbsolute(), this.cpu.Y); break;

            // ===== Register Transfers =====
            case 0xAA: this.cpu.X = this.cpu.A; this.setNZ(this.cpu.X); break; // TAX
            case 0xA8: this.cpu.Y = this.cpu.A; this.setNZ(this.cpu.Y); break; // TAY
            case 0x8A: this.cpu.A = this.cpu.X; this.setNZ(this.cpu.A); break; // TXA
            case 0x98: this.cpu.A = this.cpu.Y; this.setNZ(this.cpu.A); break; // TYA
            case 0xBA: this.cpu.X = this.cpu.SP; this.setNZ(this.cpu.X); break; // TSX
            case 0x9A: this.cpu.SP = this.cpu.X; break; // TXS

            // ===== Stack Operations =====
            case 0x48: this.push8(this.cpu.A); break; // PHA
            case 0x08: this.push8(this.cpu.P | FLAG_B | FLAG_U); break; // PHP
            case 0x68: this.cpu.A = this.pop8(); this.setNZ(this.cpu.A); break; // PLA
            case 0x28: this.cpu.P = (this.pop8() & ~FLAG_B) | FLAG_U; break; // PLP

            // ===== Logical Operations =====
            case 0x29: this.cpu.A &= this.memRead(this.cpu.PC++); this.setNZ(this.cpu.A); break; // AND #imm
            case 0x25: this.cpu.A &= this.memRead(this.addrZeroPage()); this.setNZ(this.cpu.A); break;
            case 0x35: this.cpu.A &= this.memRead(this.addrZeroPageX()); this.setNZ(this.cpu.A); break;
            case 0x2D: this.cpu.A &= this.memRead(this.addrAbsolute()); this.setNZ(this.cpu.A); break;
            case 0x3D: this.cpu.A &= this.memRead(this.addrAbsoluteX()); this.setNZ(this.cpu.A); break;
            case 0x39: this.cpu.A &= this.memRead(this.addrAbsoluteY()); this.setNZ(this.cpu.A); break;
            case 0x21: this.cpu.A &= this.memRead(this.addrIndirectX()); this.setNZ(this.cpu.A); break;
            case 0x31: this.cpu.A &= this.memRead(this.addrIndirectY()); this.setNZ(this.cpu.A); break;

            case 0x49: this.cpu.A ^= this.memRead(this.cpu.PC++); this.setNZ(this.cpu.A); break; // EOR #imm
            case 0x45: this.cpu.A ^= this.memRead(this.addrZeroPage()); this.setNZ(this.cpu.A); break;
            case 0x55: this.cpu.A ^= this.memRead(this.addrZeroPageX()); this.setNZ(this.cpu.A); break;
            case 0x4D: this.cpu.A ^= this.memRead(this.addrAbsolute()); this.setNZ(this.cpu.A); break;
            case 0x5D: this.cpu.A ^= this.memRead(this.addrAbsoluteX()); this.setNZ(this.cpu.A); break;
            case 0x59: this.cpu.A ^= this.memRead(this.addrAbsoluteY()); this.setNZ(this.cpu.A); break;
            case 0x41: this.cpu.A ^= this.memRead(this.addrIndirectX()); this.setNZ(this.cpu.A); break;
            case 0x51: this.cpu.A ^= this.memRead(this.addrIndirectY()); this.setNZ(this.cpu.A); break;

            case 0x09: this.cpu.A |= this.memRead(this.cpu.PC++); this.setNZ(this.cpu.A); break; // ORA #imm
            case 0x05: this.cpu.A |= this.memRead(this.addrZeroPage()); this.setNZ(this.cpu.A); break;
            case 0x15: this.cpu.A |= this.memRead(this.addrZeroPageX()); this.setNZ(this.cpu.A); break;
            case 0x0D: this.cpu.A |= this.memRead(this.addrAbsolute()); this.setNZ(this.cpu.A); break;
            case 0x1D: this.cpu.A |= this.memRead(this.addrAbsoluteX()); this.setNZ(this.cpu.A); break;
            case 0x19: this.cpu.A |= this.memRead(this.addrAbsoluteY()); this.setNZ(this.cpu.A); break;
            case 0x01: this.cpu.A |= this.memRead(this.addrIndirectX()); this.setNZ(this.cpu.A); break;
            case 0x11: this.cpu.A |= this.memRead(this.addrIndirectY()); this.setNZ(this.cpu.A); break;

            case 0x24: // BIT zp
                val = this.memRead(this.addrZeroPage());
                this.cpu.P &= ~(FLAG_N | FLAG_V | FLAG_Z);
                if ((this.cpu.A & val) === 0) this.cpu.P |= FLAG_Z;
                this.cpu.P |= val & (FLAG_N | FLAG_V);
                break;
            case 0x2C: // BIT abs
                val = this.memRead(this.addrAbsolute());
                this.cpu.P &= ~(FLAG_N | FLAG_V | FLAG_Z);
                if ((this.cpu.A & val) === 0) this.cpu.P |= FLAG_Z;
                this.cpu.P |= val & (FLAG_N | FLAG_V);
                break;

            // ===== Arithmetic Operations =====
            case 0x69: // ADC #imm
                val = this.memRead(this.cpu.PC++);
                result = this.cpu.A + val + (this.cpu.P & FLAG_C);
                this.cpu.P &= ~(FLAG_C | FLAG_V | FLAG_N | FLAG_Z);
                if (result > 255) this.cpu.P |= FLAG_C;
                if (~(this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V;
                this.cpu.A = result & 0xFF;
                this.setNZ(this.cpu.A);
                break;
            case 0x65: val = this.memRead(this.addrZeroPage()); result = this.cpu.A + val + (this.cpu.P & FLAG_C); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result > 255) this.cpu.P |= FLAG_C; if (~(this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;
            case 0x75: val = this.memRead(this.addrZeroPageX()); result = this.cpu.A + val + (this.cpu.P & FLAG_C); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result > 255) this.cpu.P |= FLAG_C; if (~(this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;
            case 0x6D: val = this.memRead(this.addrAbsolute()); result = this.cpu.A + val + (this.cpu.P & FLAG_C); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result > 255) this.cpu.P |= FLAG_C; if (~(this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;
            case 0x7D: val = this.memRead(this.addrAbsoluteX()); result = this.cpu.A + val + (this.cpu.P & FLAG_C); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result > 255) this.cpu.P |= FLAG_C; if (~(this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;
            case 0x79: val = this.memRead(this.addrAbsoluteY()); result = this.cpu.A + val + (this.cpu.P & FLAG_C); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result > 255) this.cpu.P |= FLAG_C; if (~(this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;
            case 0x61: val = this.memRead(this.addrIndirectX()); result = this.cpu.A + val + (this.cpu.P & FLAG_C); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result > 255) this.cpu.P |= FLAG_C; if (~(this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;
            case 0x71: val = this.memRead(this.addrIndirectY()); result = this.cpu.A + val + (this.cpu.P & FLAG_C); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result > 255) this.cpu.P |= FLAG_C; if (~(this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;

            case 0xE9: // SBC #imm
                val = this.memRead(this.cpu.PC++);
                result = this.cpu.A - val - (1 - (this.cpu.P & FLAG_C));
                this.cpu.P &= ~(FLAG_C | FLAG_V);
                if (result >= 0) this.cpu.P |= FLAG_C;
                if ((this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V;
                this.cpu.A = result & 0xFF;
                this.setNZ(this.cpu.A);
                break;
            case 0xE5: val = this.memRead(this.addrZeroPage()); result = this.cpu.A - val - (1 - (this.cpu.P & FLAG_C)); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result >= 0) this.cpu.P |= FLAG_C; if ((this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;
            case 0xF5: val = this.memRead(this.addrZeroPageX()); result = this.cpu.A - val - (1 - (this.cpu.P & FLAG_C)); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result >= 0) this.cpu.P |= FLAG_C; if ((this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;
            case 0xED: val = this.memRead(this.addrAbsolute()); result = this.cpu.A - val - (1 - (this.cpu.P & FLAG_C)); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result >= 0) this.cpu.P |= FLAG_C; if ((this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;
            case 0xFD: val = this.memRead(this.addrAbsoluteX()); result = this.cpu.A - val - (1 - (this.cpu.P & FLAG_C)); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result >= 0) this.cpu.P |= FLAG_C; if ((this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;
            case 0xF9: val = this.memRead(this.addrAbsoluteY()); result = this.cpu.A - val - (1 - (this.cpu.P & FLAG_C)); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result >= 0) this.cpu.P |= FLAG_C; if ((this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;
            case 0xE1: val = this.memRead(this.addrIndirectX()); result = this.cpu.A - val - (1 - (this.cpu.P & FLAG_C)); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result >= 0) this.cpu.P |= FLAG_C; if ((this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;
            case 0xF1: val = this.memRead(this.addrIndirectY()); result = this.cpu.A - val - (1 - (this.cpu.P & FLAG_C)); this.cpu.P &= ~(FLAG_C | FLAG_V); if (result >= 0) this.cpu.P |= FLAG_C; if ((this.cpu.A ^ val) & (this.cpu.A ^ result) & 0x80) this.cpu.P |= FLAG_V; this.cpu.A = result & 0xFF; this.setNZ(this.cpu.A); break;

            // ===== Compare Operations =====
            case 0xC9: val = this.memRead(this.cpu.PC++); tmp = (this.cpu.A - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.A >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break; // CMP #imm
            case 0xC5: val = this.memRead(this.addrZeroPage()); tmp = (this.cpu.A - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.A >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break;
            case 0xD5: val = this.memRead(this.addrZeroPageX()); tmp = (this.cpu.A - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.A >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break;
            case 0xCD: val = this.memRead(this.addrAbsolute()); tmp = (this.cpu.A - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.A >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break;
            case 0xDD: val = this.memRead(this.addrAbsoluteX()); tmp = (this.cpu.A - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.A >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break;
            case 0xD9: val = this.memRead(this.addrAbsoluteY()); tmp = (this.cpu.A - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.A >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break;
            case 0xC1: val = this.memRead(this.addrIndirectX()); tmp = (this.cpu.A - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.A >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break;
            case 0xD1: val = this.memRead(this.addrIndirectY()); tmp = (this.cpu.A - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.A >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break;

            case 0xE0: val = this.memRead(this.cpu.PC++); tmp = (this.cpu.X - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.X >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break; // CPX #imm
            case 0xE4: val = this.memRead(this.addrZeroPage()); tmp = (this.cpu.X - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.X >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break;
            case 0xEC: val = this.memRead(this.addrAbsolute()); tmp = (this.cpu.X - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.X >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break;

            case 0xC0: val = this.memRead(this.cpu.PC++); tmp = (this.cpu.Y - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.Y >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break; // CPY #imm
            case 0xC4: val = this.memRead(this.addrZeroPage()); tmp = (this.cpu.Y - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.Y >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break;
            case 0xCC: val = this.memRead(this.addrAbsolute()); tmp = (this.cpu.Y - val) & 0xFF; this.cpu.P &= ~(FLAG_C|FLAG_Z|FLAG_N); if (this.cpu.Y >= val) this.cpu.P |= FLAG_C; if (tmp === 0) this.cpu.P |= FLAG_Z; if (tmp & 0x80) this.cpu.P |= FLAG_N; break;

            // ===== Increment/Decrement =====
            case 0xE6: addr = this.addrZeroPage(); val = (this.memRead(addr) + 1) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break; // INC zp
            case 0xF6: addr = this.addrZeroPageX(); val = (this.memRead(addr) + 1) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;
            case 0xEE: addr = this.addrAbsolute(); val = (this.memRead(addr) + 1) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;
            case 0xFE: addr = this.addrAbsoluteX(); val = (this.memRead(addr) + 1) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;

            case 0xC6: addr = this.addrZeroPage(); val = (this.memRead(addr) - 1) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break; // DEC zp
            case 0xD6: addr = this.addrZeroPageX(); val = (this.memRead(addr) - 1) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;
            case 0xCE: addr = this.addrAbsolute(); val = (this.memRead(addr) - 1) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;
            case 0xDE: addr = this.addrAbsoluteX(); val = (this.memRead(addr) - 1) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;

            case 0xE8: this.cpu.X = (this.cpu.X + 1) & 0xFF; this.setNZ(this.cpu.X); break; // INX
            case 0xC8: this.cpu.Y = (this.cpu.Y + 1) & 0xFF; this.setNZ(this.cpu.Y); break; // INY
            case 0xCA: this.cpu.X = (this.cpu.X - 1) & 0xFF; this.setNZ(this.cpu.X); break; // DEX
            case 0x88: this.cpu.Y = (this.cpu.Y - 1) & 0xFF; this.setNZ(this.cpu.Y); break; // DEY

            // ===== Shifts =====
            case 0x0A: this.cpu.P = (this.cpu.P & ~FLAG_C) | (this.cpu.A >> 7); this.cpu.A = (this.cpu.A << 1) & 0xFF; this.setNZ(this.cpu.A); break; // ASL A
            case 0x06: addr = this.addrZeroPage(); val = this.memRead(addr); this.cpu.P = (this.cpu.P & ~FLAG_C) | (val >> 7); val = (val << 1) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;
            case 0x16: addr = this.addrZeroPageX(); val = this.memRead(addr); this.cpu.P = (this.cpu.P & ~FLAG_C) | (val >> 7); val = (val << 1) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;
            case 0x0E: addr = this.addrAbsolute(); val = this.memRead(addr); this.cpu.P = (this.cpu.P & ~FLAG_C) | (val >> 7); val = (val << 1) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;
            case 0x1E: addr = this.addrAbsoluteX(); val = this.memRead(addr); this.cpu.P = (this.cpu.P & ~FLAG_C) | (val >> 7); val = (val << 1) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;

            case 0x4A: this.cpu.P = (this.cpu.P & ~FLAG_C) | (this.cpu.A & 1); this.cpu.A >>= 1; this.setNZ(this.cpu.A); break; // LSR A
            case 0x46: addr = this.addrZeroPage(); val = this.memRead(addr); this.cpu.P = (this.cpu.P & ~FLAG_C) | (val & 1); val >>= 1; this.memWrite(addr, val); this.setNZ(val); break;
            case 0x56: addr = this.addrZeroPageX(); val = this.memRead(addr); this.cpu.P = (this.cpu.P & ~FLAG_C) | (val & 1); val >>= 1; this.memWrite(addr, val); this.setNZ(val); break;
            case 0x4E: addr = this.addrAbsolute(); val = this.memRead(addr); this.cpu.P = (this.cpu.P & ~FLAG_C) | (val & 1); val >>= 1; this.memWrite(addr, val); this.setNZ(val); break;
            case 0x5E: addr = this.addrAbsoluteX(); val = this.memRead(addr); this.cpu.P = (this.cpu.P & ~FLAG_C) | (val & 1); val >>= 1; this.memWrite(addr, val); this.setNZ(val); break;

            case 0x2A: tmp = this.cpu.P & FLAG_C; this.cpu.P = (this.cpu.P & ~FLAG_C) | (this.cpu.A >> 7); this.cpu.A = ((this.cpu.A << 1) | tmp) & 0xFF; this.setNZ(this.cpu.A); break; // ROL A
            case 0x26: addr = this.addrZeroPage(); val = this.memRead(addr); tmp = this.cpu.P & FLAG_C; this.cpu.P = (this.cpu.P & ~FLAG_C) | (val >> 7); val = ((val << 1) | tmp) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;
            case 0x36: addr = this.addrZeroPageX(); val = this.memRead(addr); tmp = this.cpu.P & FLAG_C; this.cpu.P = (this.cpu.P & ~FLAG_C) | (val >> 7); val = ((val << 1) | tmp) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;
            case 0x2E: addr = this.addrAbsolute(); val = this.memRead(addr); tmp = this.cpu.P & FLAG_C; this.cpu.P = (this.cpu.P & ~FLAG_C) | (val >> 7); val = ((val << 1) | tmp) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;
            case 0x3E: addr = this.addrAbsoluteX(); val = this.memRead(addr); tmp = this.cpu.P & FLAG_C; this.cpu.P = (this.cpu.P & ~FLAG_C) | (val >> 7); val = ((val << 1) | tmp) & 0xFF; this.memWrite(addr, val); this.setNZ(val); break;

            case 0x6A: tmp = this.cpu.P & FLAG_C; this.cpu.P = (this.cpu.P & ~FLAG_C) | (this.cpu.A & 1); this.cpu.A = (this.cpu.A >> 1) | (tmp << 7); this.setNZ(this.cpu.A); break; // ROR A
            case 0x66: addr = this.addrZeroPage(); val = this.memRead(addr); tmp = this.cpu.P & FLAG_C; this.cpu.P = (this.cpu.P & ~FLAG_C) | (val & 1); val = (val >> 1) | (tmp << 7); this.memWrite(addr, val); this.setNZ(val); break;
            case 0x76: addr = this.addrZeroPageX(); val = this.memRead(addr); tmp = this.cpu.P & FLAG_C; this.cpu.P = (this.cpu.P & ~FLAG_C) | (val & 1); val = (val >> 1) | (tmp << 7); this.memWrite(addr, val); this.setNZ(val); break;
            case 0x6E: addr = this.addrAbsolute(); val = this.memRead(addr); tmp = this.cpu.P & FLAG_C; this.cpu.P = (this.cpu.P & ~FLAG_C) | (val & 1); val = (val >> 1) | (tmp << 7); this.memWrite(addr, val); this.setNZ(val); break;
            case 0x7E: addr = this.addrAbsoluteX(); val = this.memRead(addr); tmp = this.cpu.P & FLAG_C; this.cpu.P = (this.cpu.P & ~FLAG_C) | (val & 1); val = (val >> 1) | (tmp << 7); this.memWrite(addr, val); this.setNZ(val); break;

            // ===== Jumps and Calls =====
            case 0x4C: this.cpu.PC = this.addrAbsolute(); break; // JMP abs
            case 0x6C: // JMP (ind)
                addr = this.read16(this.cpu.PC);
                // 6502 bug: if addr is $xxFF, high byte comes from $xx00
                this.cpu.PC = this.memRead(addr) | (this.memRead((addr & 0xFF00) | ((addr + 1) & 0xFF)) << 8);
                break;

            case 0x20: // JSR abs
                addr = this.read16(this.cpu.PC);
                this.cpu.PC += 2;
                this.push16(this.cpu.PC - 1);
                this.cpu.PC = addr;
                break;

            case 0x60: this.cpu.PC = this.pop16() + 1; break; // RTS

            case 0x40: // RTI
                this.cpu.P = (this.pop8() & ~FLAG_B) | FLAG_U;
                this.cpu.PC = this.pop16();
                break;

            // ===== Branches =====
            case 0x90: val = this.memRead(this.cpu.PC++); if (!(this.cpu.P & FLAG_C)) this.cpu.PC = (this.cpu.PC + ((val & 0x80) ? val - 256 : val)) & 0xFFFF; break; // BCC
            case 0xB0: val = this.memRead(this.cpu.PC++); if (this.cpu.P & FLAG_C) this.cpu.PC = (this.cpu.PC + ((val & 0x80) ? val - 256 : val)) & 0xFFFF; break; // BCS
            case 0xF0: val = this.memRead(this.cpu.PC++); if (this.cpu.P & FLAG_Z) this.cpu.PC = (this.cpu.PC + ((val & 0x80) ? val - 256 : val)) & 0xFFFF; break; // BEQ
            case 0xD0: val = this.memRead(this.cpu.PC++); if (!(this.cpu.P & FLAG_Z)) this.cpu.PC = (this.cpu.PC + ((val & 0x80) ? val - 256 : val)) & 0xFFFF; break; // BNE
            case 0x30: val = this.memRead(this.cpu.PC++); if (this.cpu.P & FLAG_N) this.cpu.PC = (this.cpu.PC + ((val & 0x80) ? val - 256 : val)) & 0xFFFF; break; // BMI
            case 0x10: val = this.memRead(this.cpu.PC++); if (!(this.cpu.P & FLAG_N)) this.cpu.PC = (this.cpu.PC + ((val & 0x80) ? val - 256 : val)) & 0xFFFF; break; // BPL
            case 0x50: val = this.memRead(this.cpu.PC++); if (!(this.cpu.P & FLAG_V)) this.cpu.PC = (this.cpu.PC + ((val & 0x80) ? val - 256 : val)) & 0xFFFF; break; // BVC
            case 0x70: val = this.memRead(this.cpu.PC++); if (this.cpu.P & FLAG_V) this.cpu.PC = (this.cpu.PC + ((val & 0x80) ? val - 256 : val)) & 0xFFFF; break; // BVS

            // ===== Status Flag Changes =====
            case 0x18: this.cpu.P &= ~FLAG_C; break; // CLC
            case 0x38: this.cpu.P |= FLAG_C; break;  // SEC
            case 0x58: this.cpu.P &= ~FLAG_I; break; // CLI
            case 0x78: this.cpu.P |= FLAG_I; break;  // SEI
            case 0xD8: this.cpu.P &= ~FLAG_D; break; // CLD
            case 0xF8: this.cpu.P |= FLAG_D; break;  // SED
            case 0xB8: this.cpu.P &= ~FLAG_V; break; // CLV

            // ===== System =====
            case 0x00: // BRK
                this.cpu.PC++;
                this.push16(this.cpu.PC);
                this.push8(this.cpu.P | FLAG_B | FLAG_U);
                this.cpu.P |= FLAG_I;
                this.cpu.PC = this.read16(0xFFFE);
                break;

            case 0xEA: break; // NOP

            // Unofficial NOPs
            case 0x1A: case 0x3A: case 0x5A: case 0x7A: case 0xDA: case 0xFA: break;
            case 0x80: case 0x82: case 0x89: case 0xC2: case 0xE2: this.cpu.PC++; break;
            case 0x04: case 0x44: case 0x64: this.cpu.PC++; break;
            case 0x14: case 0x34: case 0x54: case 0x74: case 0xD4: case 0xF4: this.cpu.PC++; break;
            case 0x0C: this.cpu.PC += 2; break;
            case 0x1C: case 0x3C: case 0x5C: case 0x7C: case 0xDC: case 0xFC: this.cpu.PC += 2; break;

            default:
                // Unknown opcode - stop execution
                this.cpu.running = false;
                break;
        }
    }

    cpuRun(maxCycles) {
        this.cpu.running = true;
        let cycles = 0;
        while (this.cpu.running && cycles < maxCycles) {
            this.cpuStep();
            cycles++;
            // Stop if we returned to sentinel address
            if (this.cpu.PC === 0x0000 || this.cpu.PC === 0xFFFF) {
                break;
            }
        }
    }

    // =========================================================================
    // NSF Public API
    // =========================================================================

    load(data) {
        if (!(data instanceof Uint8Array)) {
            data = new Uint8Array(data);
        }

        if (data.length < NSF_HEADER_SIZE) {
            console.error('NSF: File too small');
            return false;
        }

        // Check magic
        for (let i = 0; i < 5; i++) {
            if (data[i] !== NSF_MAGIC[i]) {
                console.error('NSF: Invalid magic');
                return false;
            }
        }

        // Parse header
        this.totalTracks = data[6];
        this.currentTrack = data[7] - 1; // Convert to 0-based
        this.loadAddr = data[8] | (data[9] << 8);
        this.initAddr = data[10] | (data[11] << 8);
        this.playAddr = data[12] | (data[13] << 8);

        // Extract strings
        this.title = this.extractString(data, 14, 32);
        this.artist = this.extractString(data, 46, 32);
        this.copyright = this.extractString(data, 78, 32);

        // Check for bankswitch (not supported)
        let hasBanks = false;
        for (let i = 0; i < 8; i++) {
            if (data[112 + i] !== 0) {
                hasBanks = true;
                break;
            }
        }
        if (hasBanks) {
            console.error('NSF: Bankswitch not supported');
            return false;
        }

        // Copy NSF data to memory
        const nsfCode = data.subarray(NSF_HEADER_SIZE);
        const codeSize = Math.min(nsfCode.length, 0x8000);

        // Clear NSF memory
        this.nsfData.fill(0);

        // Load at specified address
        const offset = this.loadAddr - 0x8000;
        if (offset >= 0 && offset + codeSize <= 0x8000) {
            this.nsfData.set(nsfCode.subarray(0, codeSize), offset);
        }

        this.loaded = true;
        this.playing = false;
        this.paused = false;

        console.log(`NSF loaded: "${this.title}" by ${this.artist}, ${this.totalTracks} tracks`);
        return true;
    }

    extractString(data, offset, maxLen) {
        let str = '';
        for (let i = 0; i < maxLen; i++) {
            const c = data[offset + i];
            if (c === 0) break;
            str += String.fromCharCode(c);
        }
        return str;
    }

    play(track = 0) {
        if (!this.loaded) return;
        if (track >= this.totalTracks) track = 0;

        // Clear RAM
        this.ram.fill(0);

        // Reset CPU
        this.cpuReset();

        // Switch APU to NSF mode and silence
        if (this.apuNode) {
            this.apuNode.port.postMessage({ type: 'nsfMode' });
            this.apuNode.port.postMessage({ type: 'silence' });

            // Enable all channels
            this.apuNode.port.postMessage({
                type: 'apuWrite',
                register: 0x15,
                value: 0x0F
            });
        }

        // Set up INIT call
        this.cpu.A = track;
        this.cpu.X = 0; // NTSC
        this.cpu.SP = 0xFD;
        this.cpu.P = FLAG_U | FLAG_I;

        // Push fake return address (sentinel)
        this.ram[0x01FD] = 0xFF;
        this.ram[0x01FE] = 0xFF;
        this.cpu.SP = 0xFC;

        // Jump to INIT
        this.cpu.PC = this.initAddr;

        // Run INIT
        this.cpuRun(100000);

        // Flush APU writes
        this.flushApuWrites();

        this.currentTrack = track;
        this.playing = true;
        this.paused = false;

        // Start frame timer
        this.startFrameTimer();
    }

    stop() {
        this.playing = false;
        this.paused = false;

        // Stop frame timer
        this.stopFrameTimer();

        // Silence APU
        if (this.apuNode) {
            this.apuNode.port.postMessage({ type: 'silence' });
        }
    }

    pause() {
        if (this.playing && !this.paused) {
            this.paused = true;
            this.stopFrameTimer();

            // Disable channels
            if (this.apuNode) {
                this.apuNode.port.postMessage({
                    type: 'apuWrite',
                    register: 0x15,
                    value: 0x00
                });
            }
        }
    }

    resume() {
        if (this.loaded && this.paused) {
            this.paused = false;
            this.playing = true;

            // Re-enable channels
            if (this.apuNode) {
                this.apuNode.port.postMessage({
                    type: 'apuWrite',
                    register: 0x15,
                    value: 0x0F
                });
            }

            this.startFrameTimer();
        }
    }

    // Manual frame update - called from game loop at 60Hz
    manualUpdate() {
        if (!this.playing || this.paused) return;
        this.update();
    }

    // Frame update - called at 60Hz
    update() {
        if (!this.playing || this.paused) return;

        // Set up PLAY call
        this.cpu.SP = 0xFD;
        this.ram[0x01FD] = 0xFF;
        this.ram[0x01FE] = 0xFF;
        this.cpu.SP = 0xFC;

        // Jump to PLAY
        this.cpu.PC = this.playAddr;

        // Run PLAY
        this.cpuRun(30000);

        // Flush APU writes
        this.flushApuWrites();
    }

    flushApuWrites() {
        if (this.apuWriteQueue.length > 0 && this.apuNode) {
            this.apuNode.port.postMessage({
                type: 'apuWriteBatch',
                writes: this.apuWriteQueue
            });
            this.apuWriteQueue = [];
        }
    }

    startFrameTimer() {
        // No longer using setInterval - timing is now handled externally
        // by calling manualUpdate() from the game loop
        this.stopFrameTimer();
    }

    stopFrameTimer() {
        if (this.frameInterval) {
            clearInterval(this.frameInterval);
            this.frameInterval = null;
        }
    }

    // Getters
    isPlaying() { return this.playing && !this.paused; }
    getTrackCount() { return this.loaded ? this.totalTracks : 0; }
    getCurrentTrack() { return this.currentTrack; }
    getTitle() { return this.title; }
    getArtist() { return this.artist; }
    getCopyright() { return this.copyright; }
    isLoaded() { return this.loaded; }

    // APU register access for visualizer
    // reg: 0-23 ($4000-$4017)
    getApuReg(reg) {
        if (reg < 24) {
            return this.apuRegs[reg];
        }
        return 0;
    }
}

// Export for use in runtime.js
if (typeof window !== 'undefined') {
    window.NsfPlayer = NsfPlayer;
}
