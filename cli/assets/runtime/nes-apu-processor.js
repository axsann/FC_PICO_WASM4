// NES APU AudioWorklet Processor
// Accurate emulation based on NESdev Wiki specifications
// https://www.nesdev.org/wiki/APU
//
// Supports two modes:
// 1. WASM-4 tone() API - High-level frequency/ADSR interface
// 2. NSF register mode - Direct APU register writes ($4000-$4017)

// =============================================================================
// NES APU Constants (NTSC)
// =============================================================================

const NES_CPU_FREQ = 1789773; // NTSC CPU frequency (Hz)

// Duty cycle sequences - output waveforms as actually heard
// Duty 0: 0 1 0 0 0 0 0 0 (12.5%)
// Duty 1: 0 1 1 0 0 0 0 0 (25%)
// Duty 2: 0 1 1 1 1 0 0 0 (50%)
// Duty 3: 1 0 0 1 1 1 1 1 (25% negated)
const DUTY_WAVEFORMS = [
    [0, 1, 0, 0, 0, 0, 0, 0],  // 12.5%
    [0, 1, 1, 0, 0, 0, 0, 0],  // 25%
    [0, 1, 1, 1, 1, 0, 0, 0],  // 50%
    [1, 0, 0, 1, 1, 1, 1, 1],  // 25% negated (75% duty but inverted phase)
];

// Triangle channel 32-step sequence (4-bit output: 0-15)
const TRIANGLE_SEQUENCE = [
    15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0,
     0,  1,  2,  3,  4,  5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
];

// Noise channel period table (NTSC) - CPU cycles between LFSR clocks
const NOISE_PERIOD_TABLE = [
    4, 8, 16, 32, 64, 96, 128, 160,
    202, 254, 380, 508, 762, 1016, 2034, 4068
];

// Length counter lookup table (used for NSF mode)
const LENGTH_TABLE = [
    10, 254, 20, 2, 40, 4, 80, 6, 160, 8, 60, 10, 14, 12, 26, 14,
    12, 16, 24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30
];

// =============================================================================
// NES APU Processor
// =============================================================================

class NesApuProcessor extends AudioWorkletProcessor {
    constructor() {
        super();

        // Operating mode: 'wasm4' (tone API) or 'nsf' (register writes)
        this.mode = 'wasm4';

        // APU registers ($4000-$4017) for NSF mode
        this.registers = new Uint8Array(0x18);

        // Channel enable flags ($4015)
        this.channelEnabled = [true, true, true, true];

        // 4 channels: pulse1, pulse2, triangle, noise
        this.channels = [
            this.createPulseChannel(0),
            this.createPulseChannel(1),
            this.createTriangleChannel(),
            this.createNoiseChannel()
        ];

        // Frame timing (60 fps for WASM-4)
        this.frameCounter = 0;
        this.framesPerSecond = 60;
        this.samplesPerFrame = sampleRate / this.framesPerSecond;
        this.sampleCounter = 0;

        // APU Frame Counter for NSF mode (240Hz, quarter-frame at 60Hz)
        this.apuFrameCounter = 0;
        this.samplesPerApuFrame = sampleRate / 240; // 240Hz
        this.apuSampleCounter = 0;
        this.apuFrameMode = 0; // 0 = 4-step, 1 = 5-step

        // CPU cycle tracking for accurate timing
        this.cpuCyclesPerSample = NES_CPU_FREQ / sampleRate;

        this.port.onmessage = (e) => this.handleMessage(e.data);
    }

    createPulseChannel(index) {
        return {
            type: 'pulse',
            index: index,
            active: false,
            // Timer (11-bit)
            timerPeriod: 0,
            timerCounter: 0,
            // Sequencer (8-step)
            sequencerStep: 0,
            duty: 0,
            // Volume / Envelope
            volume: 0,
            constantVolume: true,
            envelopeVolume: 15,
            envelopeCounter: 0,
            envelopePeriod: 0,
            envelopeStart: false,
            envelopeLoop: false,
            // Length counter (NSF mode)
            lengthCounter: 0,
            lengthHalt: false,
            // Sweep unit (hardware sweep for NSF mode)
            sweepEnabled: false,
            sweepPeriod: 0,
            sweepNegate: false,
            sweepShift: 0,
            sweepCounter: 0,
            sweepReload: false,
            sweepTargetPeriod: 0,
            // WASM-4 ADSR
            startFrame: 0,
            attackFrames: 0,
            decayFrames: 0,
            sustainFrames: 0,
            releaseFrames: 0,
            peakVolume: 100,
            sustainVolume: 0,
            freq1: 0,
            freq2: 0,
            // Phase accumulator
            phaseAccumulator: 0,
        };
    }

    createTriangleChannel() {
        return {
            type: 'triangle',
            active: false,
            // Timer (11-bit)
            timerPeriod: 0,
            timerCounter: 0,
            // Sequencer (32-step)
            sequencerStep: 0,
            // Linear counter (NSF mode)
            linearCounter: 0,
            linearCounterReload: 0,
            linearReloadFlag: false,
            controlFlag: false,
            // Length counter (NSF mode)
            lengthCounter: 0,
            // WASM-4 ADSR
            startFrame: 0,
            attackFrames: 0,
            decayFrames: 0,
            sustainFrames: 0,
            releaseFrames: 0,
            freq1: 0,
            freq2: 0,
            // Phase accumulator
            phaseAccumulator: 0,
        };
    }

    createNoiseChannel() {
        return {
            type: 'noise',
            active: false,
            // Timer
            periodIndex: 0,
            timerCounter: 0,
            // LFSR
            lfsr: 1,
            mode: 0,
            // Volume / Envelope
            volume: 0,
            constantVolume: true,
            envelopeVolume: 15,
            envelopeCounter: 0,
            envelopePeriod: 0,
            envelopeStart: false,
            envelopeLoop: false,
            // Length counter (NSF mode)
            lengthCounter: 0,
            lengthHalt: false,
            // WASM-4 ADSR
            startFrame: 0,
            attackFrames: 0,
            decayFrames: 0,
            sustainFrames: 0,
            releaseFrames: 0,
            peakVolume: 100,
            sustainVolume: 0,
            freq1: 0,
            freq2: 0,
            // Cycle accumulator
            cycleAccumulator: 0,
        };
    }

    handleMessage(data) {
        if (data.type === 'tone') {
            // WASM-4 tone API
            this.mode = 'wasm4';
            this.handleTone(data);
        } else if (data.type === 'stop') {
            this.channels[data.channel].active = false;
        } else if (data.type === 'nsfMode') {
            // Switch to NSF register mode
            this.mode = 'nsf';
            this.resetForNsf();
        } else if (data.type === 'wasm4Mode') {
            // Switch back to WASM-4 mode
            this.mode = 'wasm4';
        } else if (data.type === 'apuWrite') {
            // Direct APU register write (NSF mode)
            this.writeRegister(data.register, data.value);
        } else if (data.type === 'apuWriteBatch') {
            // Batch of APU register writes
            for (const write of data.writes) {
                this.writeRegister(write.register, write.value);
            }
        } else if (data.type === 'silence') {
            // Silence all channels
            this.silenceAll();
        }
    }

    resetForNsf() {
        // Reset all channels for NSF playback
        this.registers.fill(0);
        this.channelEnabled = [false, false, false, false];

        for (const ch of this.channels) {
            ch.active = false;
            ch.timerPeriod = 0;
            ch.volume = 0;
            ch.lengthCounter = 0;
            if (ch.type === 'pulse') {
                ch.sweepEnabled = false;
                ch.sweepReload = false;
                ch.envelopeStart = false;
            }
            if (ch.type === 'triangle') {
                ch.linearCounter = 0;
            }
            if (ch.type === 'noise') {
                ch.lfsr = 1;
            }
        }
    }

    silenceAll() {
        for (let i = 0; i < 4; i++) {
            this.channels[i].active = false;
            this.channels[i].volume = 0;
            this.channels[i].lengthCounter = 0;
        }
        this.channelEnabled = [false, false, false, false];
    }

    // ==========================================================================
    // APU Register Writes (NSF mode)
    // ==========================================================================

    writeRegister(reg, value) {
        this.registers[reg] = value;

        if (reg >= 0x00 && reg <= 0x03) {
            // Pulse 1 ($4000-$4003)
            this.writePulseRegister(0, reg - 0x00, value);
        } else if (reg >= 0x04 && reg <= 0x07) {
            // Pulse 2 ($4004-$4007)
            this.writePulseRegister(1, reg - 0x04, value);
        } else if (reg >= 0x08 && reg <= 0x0B) {
            // Triangle ($4008-$400B)
            this.writeTriangleRegister(reg - 0x08, value);
        } else if (reg >= 0x0C && reg <= 0x0F) {
            // Noise ($400C-$400F)
            this.writeNoiseRegister(reg - 0x0C, value);
        } else if (reg === 0x15) {
            // Status ($4015) - Channel enable
            this.channelEnabled[0] = (value & 0x01) !== 0;
            this.channelEnabled[1] = (value & 0x02) !== 0;
            this.channelEnabled[2] = (value & 0x04) !== 0;
            this.channelEnabled[3] = (value & 0x08) !== 0;

            // Disabling a channel zeroes its length counter
            if (!this.channelEnabled[0]) this.channels[0].lengthCounter = 0;
            if (!this.channelEnabled[1]) this.channels[1].lengthCounter = 0;
            if (!this.channelEnabled[2]) this.channels[2].lengthCounter = 0;
            if (!this.channelEnabled[3]) this.channels[3].lengthCounter = 0;
        } else if (reg === 0x17) {
            // Frame counter ($4017)
            this.apuFrameMode = (value & 0x80) ? 1 : 0;
        }
    }

    writePulseRegister(chIdx, reg, value) {
        const ch = this.channels[chIdx];

        switch (reg) {
            case 0: // $4000/$4004 - Duty, envelope
                ch.duty = (value >> 6) & 0x03;
                ch.lengthHalt = (value & 0x20) !== 0;
                ch.constantVolume = (value & 0x10) !== 0;
                ch.envelopePeriod = value & 0x0F;
                if (ch.constantVolume) {
                    ch.volume = ch.envelopePeriod;
                }
                ch.envelopeLoop = ch.lengthHalt;
                break;

            case 1: // $4001/$4005 - Sweep
                ch.sweepEnabled = (value & 0x80) !== 0;
                ch.sweepPeriod = (value >> 4) & 0x07;
                ch.sweepNegate = (value & 0x08) !== 0;
                ch.sweepShift = value & 0x07;
                ch.sweepReload = true;
                break;

            case 2: // $4002/$4006 - Timer low
                ch.timerPeriod = (ch.timerPeriod & 0x700) | value;
                break;

            case 3: // $4003/$4007 - Timer high, length counter load
                ch.timerPeriod = (ch.timerPeriod & 0x0FF) | ((value & 0x07) << 8);
                if (this.channelEnabled[chIdx]) {
                    ch.lengthCounter = LENGTH_TABLE[(value >> 3) & 0x1F];
                }
                ch.sequencerStep = 0; // Reset sequencer
                ch.envelopeStart = true; // Restart envelope
                ch.active = true;
                break;
        }

        // Update sweep target period
        this.updateSweepTarget(ch);
    }

    writeTriangleRegister(reg, value) {
        const ch = this.channels[2];

        switch (reg) {
            case 0: // $4008 - Linear counter
                ch.controlFlag = (value & 0x80) !== 0;
                ch.linearCounterReload = value & 0x7F;
                // $4008 が変わり、かつ linearCounterReload > 0 なら
                // 次の $400B 書き込みで prev400B をリセットするようにフラグを立てる
                const prev4008 = ch.prev4008 !== undefined ? ch.prev4008 : 0xFF;
                if (value !== prev4008 && ch.linearCounterReload > 0) {
                    ch.shouldResetPrev400B = true;
                }
                ch.prev4008 = value;
                break;

            case 1: // $4009 - Unused
                break;

            case 2: // $400A - Timer low
                ch.timerPeriod = (ch.timerPeriod & 0x700) | value;
                break;

            case 3: // $400B - Timer high, length counter load
                // prev400B をリセットする条件:
                // 1. $4008 が変わった場合（shouldResetPrev400B フラグ）
                // 2. リニアカウンタが 0 になった直後（linearCounterJustZero フラグ）
                if (ch.shouldResetPrev400B || ch.linearCounterJustZero) {
                    ch.prev400B = undefined;
                    ch.shouldResetPrev400B = false;
                    ch.linearCounterJustZero = false;
                }

                // 条件付き書き込み: 値が変わった場合のみ linearReloadFlag を設定
                // これによりスタッカートが正しく動作する
                const newPeriodHigh = (value & 0x07) << 8;
                const newLengthIndex = (value >> 3) & 0x1F;
                const oldValue = ch.prev400B !== undefined ? ch.prev400B : 0xFF;

                ch.timerPeriod = (ch.timerPeriod & 0x0FF) | newPeriodHigh;

                if (value !== oldValue) {
                    if (this.channelEnabled[2]) {
                        ch.lengthCounter = LENGTH_TABLE[newLengthIndex];
                    }
                    ch.linearReloadFlag = true;
                    ch.prev400B = value;
                }
                ch.active = true;
                break;
        }
    }

    writeNoiseRegister(reg, value) {
        const ch = this.channels[3];

        switch (reg) {
            case 0: // $400C - Envelope
                ch.lengthHalt = (value & 0x20) !== 0;
                ch.constantVolume = (value & 0x10) !== 0;
                ch.envelopePeriod = value & 0x0F;
                if (ch.constantVolume) {
                    ch.volume = ch.envelopePeriod;
                }
                ch.envelopeLoop = ch.lengthHalt;
                break;

            case 1: // $400D - Unused
                break;

            case 2: // $400E - Mode, period
                ch.mode = (value & 0x80) !== 0 ? 1 : 0;
                ch.periodIndex = value & 0x0F;
                break;

            case 3: // $400F - Length counter load
                if (this.channelEnabled[3]) {
                    ch.lengthCounter = LENGTH_TABLE[(value >> 3) & 0x1F];
                }
                ch.envelopeStart = true;
                ch.active = true;
                break;
        }
    }

    // ==========================================================================
    // Sweep Unit (Hardware Sweep for Pulse channels)
    // ==========================================================================

    updateSweepTarget(ch) {
        const changeAmount = ch.timerPeriod >> ch.sweepShift;
        if (ch.sweepNegate) {
            ch.sweepTargetPeriod = ch.timerPeriod - changeAmount;
            // Pulse 1 uses one's complement (subtracts changeAmount + 1)
            if (ch.index === 0) {
                ch.sweepTargetPeriod--;
            }
        } else {
            ch.sweepTargetPeriod = ch.timerPeriod + changeAmount;
        }
    }

    clockSweep(ch) {
        // Called at 120Hz (half-frame)
        this.updateSweepTarget(ch);

        if (ch.sweepCounter === 0 && ch.sweepEnabled && ch.sweepShift > 0) {
            // Check if sweep would silence the channel
            if (ch.timerPeriod >= 8 && ch.sweepTargetPeriod <= 0x7FF) {
                ch.timerPeriod = ch.sweepTargetPeriod;
                this.updateSweepTarget(ch);
            }
        }

        if (ch.sweepCounter === 0 || ch.sweepReload) {
            ch.sweepCounter = ch.sweepPeriod;
            ch.sweepReload = false;
        } else {
            ch.sweepCounter--;
        }
    }

    isSweepMuting(ch) {
        return ch.timerPeriod < 8 || ch.sweepTargetPeriod > 0x7FF;
    }

    // ==========================================================================
    // Envelope Unit
    // ==========================================================================

    clockEnvelope(ch) {
        if (ch.envelopeStart) {
            ch.envelopeStart = false;
            ch.envelopeVolume = 15;
            ch.envelopeCounter = ch.envelopePeriod;
        } else {
            if (ch.envelopeCounter > 0) {
                ch.envelopeCounter--;
            } else {
                ch.envelopeCounter = ch.envelopePeriod;
                if (ch.envelopeVolume > 0) {
                    ch.envelopeVolume--;
                } else if (ch.envelopeLoop) {
                    ch.envelopeVolume = 15;
                }
            }
        }

        if (!ch.constantVolume) {
            ch.volume = ch.envelopeVolume;
        }
    }

    // ==========================================================================
    // Length Counter
    // ==========================================================================

    clockLengthCounter(ch) {
        if (!ch.lengthHalt && ch.lengthCounter > 0) {
            ch.lengthCounter--;
        }
    }

    // ==========================================================================
    // Linear Counter (Triangle)
    // ==========================================================================

    clockLinearCounter() {
        const ch = this.channels[2];
        if (ch.linearReloadFlag) {
            ch.linearCounter = ch.linearCounterReload;
        } else if (ch.linearCounter > 0) {
            ch.linearCounter--;
            // リニアカウンタが 0 になった瞬間を検出
            if (ch.linearCounter === 0) {
                ch.linearCounterJustZero = true;
            }
        }
        if (!ch.controlFlag) {
            ch.linearReloadFlag = false;
        }
    }

    // ==========================================================================
    // APU Frame Counter (NSF mode - 240Hz)
    // ==========================================================================

    clockApuFrame() {
        // Quarter frame (240Hz) - clock envelopes and linear counter
        // Per APU spec: "e e e e" means envelope/linear counter clocked at EVERY step
        // clockApuFrame is called at 240Hz (4× per frame at 60fps)
        this.clockEnvelope(this.channels[0]);
        this.clockEnvelope(this.channels[1]);
        this.clockEnvelope(this.channels[3]);
        this.clockLinearCounter();

        // Half frame (120Hz) - clock length counters and sweep
        // Per APU spec: "- l - l" means length counter clocked at every OTHER step
        if (this.apuFrameCounter % 2 === 1) {
            this.clockLengthCounter(this.channels[0]);
            this.clockLengthCounter(this.channels[1]);
            this.clockLengthCounter(this.channels[2]);
            this.clockLengthCounter(this.channels[3]);
            this.clockSweep(this.channels[0]);
            this.clockSweep(this.channels[1]);
        }

        this.apuFrameCounter = (this.apuFrameCounter + 1) % 4;
    }

    // ==========================================================================
    // WASM-4 Tone API
    // ==========================================================================

    handleTone(data) {
        const ch = this.channels[data.channel];

        ch.startFrame = this.frameCounter;
        ch.attackFrames = data.attackFrames;
        ch.decayFrames = data.decayFrames;
        ch.sustainFrames = data.sustainFrames;
        ch.releaseFrames = data.releaseFrames;
        ch.peakVolume = data.peakVolume;
        ch.sustainVolume = data.sustainVolume;
        ch.freq1 = data.freq1;
        ch.freq2 = data.freq2 || data.freq1;
        ch.active = true;

        if (data.channel < 2) {
            // Pulse channels
            ch.duty = data.mode & 0x03;
            ch.timerPeriod = this.freqToPulsePeriod(data.freq1);
            ch.timerCounter = ch.timerPeriod;
            ch.sequencerStep = 0;
            ch.phaseAccumulator = 0;
            // Disable hardware sweep in WASM-4 mode (use frequency slide instead)
            ch.sweepEnabled = false;
        } else if (data.channel === 2) {
            // Triangle channel
            ch.timerPeriod = this.freqToTrianglePeriod(data.freq1);
            ch.timerCounter = ch.timerPeriod;
            ch.sequencerStep = 0;
            ch.phaseAccumulator = 0;
        } else {
            // Noise channel
            ch.periodIndex = this.freqToNoiseIndex(data.freq1);
            ch.timerCounter = NOISE_PERIOD_TABLE[ch.periodIndex];
            ch.mode = data.mode & 0x01;
            ch.lfsr = 1;
            ch.cycleAccumulator = 0;
        }
    }

    // ==========================================================================
    // Frequency Conversion Utilities
    // ==========================================================================

    freqToPulsePeriod(freq) {
        if (freq <= 0) return 0;
        let t = Math.round(NES_CPU_FREQ / (16 * freq)) - 1;
        return Math.max(0, Math.min(2047, t));
    }

    freqToTrianglePeriod(freq) {
        if (freq <= 0) return 0;
        let t = Math.round(NES_CPU_FREQ / (32 * freq)) - 1;
        return Math.max(0, Math.min(2047, t));
    }

    freqToNoiseIndex(freq) {
        if (freq <= 0) return 15;
        const targetPeriod = NES_CPU_FREQ / freq;
        let bestIndex = 0;
        let bestDiff = Math.abs(targetPeriod - NOISE_PERIOD_TABLE[0]);

        for (let i = 1; i < 16; i++) {
            const diff = Math.abs(targetPeriod - NOISE_PERIOD_TABLE[i]);
            if (diff < bestDiff) {
                bestDiff = diff;
                bestIndex = i;
            }
        }
        return bestIndex;
    }

    // ==========================================================================
    // WASM-4 ADSR Envelope
    // ==========================================================================

    calculateW4Envelope(ch, elapsed) {
        const attackEnd = ch.attackFrames;
        const decayEnd = attackEnd + ch.decayFrames;
        const sustainEnd = decayEnd + ch.sustainFrames;
        const releaseEnd = sustainEnd + ch.releaseFrames;

        if (elapsed >= releaseEnd) {
            ch.active = false;
            return 0;
        }

        if (elapsed < attackEnd) {
            if (ch.attackFrames === 0) return ch.peakVolume;
            return (elapsed * ch.peakVolume) / ch.attackFrames;
        } else if (elapsed < decayEnd) {
            if (ch.decayFrames === 0) return ch.sustainVolume;
            const decayElapsed = elapsed - attackEnd;
            const diff = ch.peakVolume - ch.sustainVolume;
            return ch.peakVolume - (decayElapsed * diff) / ch.decayFrames;
        } else if (elapsed < sustainEnd) {
            return ch.sustainVolume;
        } else {
            if (ch.releaseFrames === 0) return 0;
            const releaseElapsed = elapsed - sustainEnd;
            return ch.sustainVolume * (1 - releaseElapsed / ch.releaseFrames);
        }
    }

    calculateW4Frequency(ch, elapsed) {
        const totalFrames = ch.attackFrames + ch.decayFrames + ch.sustainFrames + ch.releaseFrames;
        if (ch.freq2 === ch.freq1 || totalFrames === 0) return ch.freq1;
        const t = Math.min(1, elapsed / totalFrames);
        return ch.freq1 + (ch.freq2 - ch.freq1) * t;
    }

    // ==========================================================================
    // Sample Generation
    // ==========================================================================

    generatePulseSample(ch, cpuCycles) {
        if (!ch.active) return 0;

        if (this.mode === 'nsf') {
            // NSF mode: use hardware registers
            if (!this.channelEnabled[ch.index]) return 0;
            if (ch.lengthCounter === 0) return 0;
            if (this.isSweepMuting(ch)) return 0;

            const volume = ch.volume / 15;
            if (volume <= 0) return 0;

            // Update phase
            const waveformPeriodCycles = 16 * (ch.timerPeriod + 1);
            const stepPeriodCycles = waveformPeriodCycles / 8;

            ch.phaseAccumulator += cpuCycles;
            while (ch.phaseAccumulator >= stepPeriodCycles) {
                ch.phaseAccumulator -= stepPeriodCycles;
                ch.sequencerStep = (ch.sequencerStep + 1) & 0x07;
            }

            const waveform = DUTY_WAVEFORMS[ch.duty];
            const output = waveform[ch.sequencerStep];
            return (output * 2 - 1) * volume * 0.5;

        } else {
            // WASM-4 mode: use ADSR envelope and frequency slide
            const elapsed = this.frameCounter - ch.startFrame;
            const volume = this.calculateW4Envelope(ch, elapsed);
            if (volume <= 0) return 0;

            const freq = this.calculateW4Frequency(ch, elapsed);
            ch.timerPeriod = this.freqToPulsePeriod(freq);

            if (ch.timerPeriod < 8) return 0;

            const waveformPeriodCycles = 16 * (ch.timerPeriod + 1);
            const stepPeriodCycles = waveformPeriodCycles / 8;

            ch.phaseAccumulator += cpuCycles;
            while (ch.phaseAccumulator >= stepPeriodCycles) {
                ch.phaseAccumulator -= stepPeriodCycles;
                ch.sequencerStep = (ch.sequencerStep + 1) & 0x07;
            }

            const waveform = DUTY_WAVEFORMS[ch.duty];
            const output = waveform[ch.sequencerStep];
            return (output * 2 - 1) * (volume / 100) * 0.5;
        }
    }

    generateTriangleSample(ch, cpuCycles) {
        if (!ch.active) return 0;

        if (this.mode === 'nsf') {
            // NSF mode
            if (!this.channelEnabled[2]) return 0;
            if (ch.lengthCounter === 0) return 0;
            if (ch.linearCounter === 0) return 0;
            if (ch.timerPeriod < 2) return 0;

            const waveformPeriodCycles = 32 * (ch.timerPeriod + 1);
            const stepPeriodCycles = waveformPeriodCycles / 32;

            ch.phaseAccumulator += cpuCycles;
            while (ch.phaseAccumulator >= stepPeriodCycles) {
                ch.phaseAccumulator -= stepPeriodCycles;
                ch.sequencerStep = (ch.sequencerStep + 1) & 0x1F;
            }

            const output = TRIANGLE_SEQUENCE[ch.sequencerStep];
            return (output - 7.5) / 7.5 * 0.5;

        } else {
            // WASM-4 mode
            const elapsed = this.frameCounter - ch.startFrame;
            const totalFrames = ch.attackFrames + ch.decayFrames + ch.sustainFrames + ch.releaseFrames;

            if (elapsed >= totalFrames) {
                ch.active = false;
                return 0;
            }

            const freq = this.calculateW4Frequency(ch, elapsed);
            ch.timerPeriod = this.freqToTrianglePeriod(freq);

            if (ch.timerPeriod < 2) return 0;

            const waveformPeriodCycles = 32 * (ch.timerPeriod + 1);
            const stepPeriodCycles = waveformPeriodCycles / 32;

            ch.phaseAccumulator += cpuCycles;
            while (ch.phaseAccumulator >= stepPeriodCycles) {
                ch.phaseAccumulator -= stepPeriodCycles;
                ch.sequencerStep = (ch.sequencerStep + 1) & 0x1F;
            }

            const output = TRIANGLE_SEQUENCE[ch.sequencerStep];
            return (output - 7.5) / 7.5 * 0.5;
        }
    }

    generateNoiseSample(ch, cpuCycles) {
        if (!ch.active) return 0;

        if (this.mode === 'nsf') {
            // NSF mode
            if (!this.channelEnabled[3]) return 0;
            if (ch.lengthCounter === 0) return 0;

            const volume = ch.volume / 15;
            if (volume <= 0) return 0;

            const period = NOISE_PERIOD_TABLE[ch.periodIndex];
            ch.cycleAccumulator += cpuCycles;
            while (ch.cycleAccumulator >= period) {
                ch.cycleAccumulator -= period;
                const feedbackBit = ch.mode ? 6 : 1;
                const feedback = (ch.lfsr & 1) ^ ((ch.lfsr >> feedbackBit) & 1);
                ch.lfsr = (ch.lfsr >> 1) | (feedback << 14);
            }

            const output = (ch.lfsr & 1) === 0 ? 1 : -1;
            return output * volume * 0.3;

        } else {
            // WASM-4 mode
            const elapsed = this.frameCounter - ch.startFrame;
            const volume = this.calculateW4Envelope(ch, elapsed);
            if (volume <= 0) return 0;

            const freq = this.calculateW4Frequency(ch, elapsed);
            ch.periodIndex = this.freqToNoiseIndex(freq);

            const period = NOISE_PERIOD_TABLE[ch.periodIndex];
            ch.cycleAccumulator += cpuCycles;
            while (ch.cycleAccumulator >= period) {
                ch.cycleAccumulator -= period;
                const feedbackBit = ch.mode ? 6 : 1;
                const feedback = (ch.lfsr & 1) ^ ((ch.lfsr >> feedbackBit) & 1);
                ch.lfsr = (ch.lfsr >> 1) | (feedback << 14);
            }

            const output = (ch.lfsr & 1) === 0 ? 1 : -1;
            return output * (volume / 100) * 0.3;
        }
    }

    // ==========================================================================
    // Main Process Loop
    // ==========================================================================

    process(inputs, outputs, parameters) {
        const output = outputs[0];
        const channel = output[0];

        if (!channel) return true;

        for (let i = 0; i < channel.length; i++) {
            const cpuCycles = this.cpuCyclesPerSample;

            // Update WASM-4 frame counter (60 fps)
            this.sampleCounter++;
            if (this.sampleCounter >= this.samplesPerFrame) {
                this.sampleCounter -= this.samplesPerFrame;
                this.frameCounter++;
            }

            // Update APU frame counter for NSF mode (240Hz)
            if (this.mode === 'nsf') {
                this.apuSampleCounter++;
                if (this.apuSampleCounter >= this.samplesPerApuFrame) {
                    this.apuSampleCounter -= this.samplesPerApuFrame;
                    this.clockApuFrame();
                }
            }

            // Mix all channels
            let sample = 0;
            sample += this.generatePulseSample(this.channels[0], cpuCycles);
            sample += this.generatePulseSample(this.channels[1], cpuCycles);
            sample += this.generateTriangleSample(this.channels[2], cpuCycles);
            sample += this.generateNoiseSample(this.channels[3], cpuCycles);

            // Soft clipping
            if (sample > 1) sample = 1 - 1 / (sample + 1);
            else if (sample < -1) sample = -1 + 1 / (-sample + 1);

            channel[i] = sample;
        }

        // Copy to right channel if stereo
        if (output[1]) {
            output[1].set(channel);
        }

        return true;
    }
}

registerProcessor('nes-apu-processor', NesApuProcessor);
