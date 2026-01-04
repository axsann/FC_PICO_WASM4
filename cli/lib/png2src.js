const fs = require("fs");
const path = require("path");
const pngjs = require("pngjs");
const mustache = require("mustache");

// Language templates for sprite output
const TEMPLATES = {
    assemblyscript: `{{#sprites}}
// {{name}}
const {{name}}Width = {{width}};
const {{name}}Height = {{height}};
const {{name}}Flags = {{flags}}; // {{flagsHumanReadable}}
const {{name}} = memory.data<u8>([ {{bytes}} ]);

{{/sprites}}`,

    c: `{{#sprites}}
// {{name}}
#define {{name}}Width {{width}}
#define {{name}}Height {{height}}
#define {{name}}Flags {{flagsHumanReadable}}
const uint8_t {{name}}[{{length}}] = { {{bytes}} };

{{/sprites}}`,

    cpp: `{{#sprites}}
// {{name}}
#define {{name}}Width {{width}}
#define {{name}}Height {{height}}
#define {{name}}Flags {{flagsHumanReadable}}
const uint8_t {{name}}[{{length}}] = { {{bytes}} };

{{/sprites}}`,

    go: `{{#sprites}}
// {{name}}
var {{name}}Width uint32 = {{width}}
var {{name}}Height uint32 = {{height}}
var {{name}}Flags uint32 = {{flags}} // {{flagsHumanReadable}}
var {{name}} = [{{length}}]byte{ {{bytes}} }

{{/sprites}}`,

    rust: `{{#sprites}}
// {{name}}
const {{rustName}}_WIDTH: u32 = {{width}};
const {{rustName}}_HEIGHT: u32 = {{height}};
const {{rustName}}_FLAGS: u32 = {{flags}}; // {{flagsHumanReadable}}
const {{rustName}}: [u8; {{length}}] = [ {{bytes}} ];

{{/sprites}}`,

    zig: `{{#sprites}}
// {{name}}
const {{name}}_width = {{width}};
const {{name}}_height = {{height}};
const {{name}}_flags: u32 = {{flags}}; // {{flagsHumanReadable}}
const {{name}} = [_]u8{ {{bytes}} };

{{/sprites}}`
};

function runAll(images, opts) {
    const sprites = images.map(image => run(image, opts));
    const template = opts.template
        ? fs.readFileSync(opts.template, 'utf8')
        : TEMPLATES[opts.lang];

    if (!template) {
        throw new Error(`No template for language: ${opts.lang}`);
    }

    const output = mustache.render(template, { sprites });

    if (opts.output === '-') {
        console.log(output);
    } else {
        fs.writeFileSync(opts.output, output);
        console.log(`Written to ${opts.output}`);
    }
}

function run(imagePath, opts) {
    const png = pngjs.PNG.sync.read(fs.readFileSync(imagePath));
    const { width, height, data } = png;

    // Determine bit depth based on unique colors
    const colors = new Set();
    for (let i = 0; i < data.length; i += 4) {
        const r = data[i];
        const g = data[i + 1];
        const b = data[i + 2];
        const a = data[i + 3];
        colors.add(`${r},${g},${b},${a}`);
    }

    const is2bpp = colors.size > 2;
    const bpp = is2bpp ? 2 : 1;

    // Convert to palette indices
    const palette = Array.from(colors).sort((a, b) => {
        // Sort by brightness (darker first)
        const [ar, ag, ab] = a.split(',').map(Number);
        const [br, bg, bb] = b.split(',').map(Number);
        return (ar + ag + ab) - (br + bg + bb);
    });

    // Build byte array
    const bytes = [];
    let currentByte = 0;
    let bitPos = 0;

    for (let y = 0; y < height; y++) {
        for (let x = 0; x < width; x++) {
            const idx = (y * width + x) * 4;
            const r = data[idx];
            const g = data[idx + 1];
            const b = data[idx + 2];
            const a = data[idx + 3];

            const colorKey = `${r},${g},${b},${a}`;
            let paletteIdx = palette.indexOf(colorKey);
            if (paletteIdx === -1) paletteIdx = 0;

            if (is2bpp) {
                // 2BPP: 4 pixels per byte
                currentByte |= (paletteIdx & 0x3) << (6 - bitPos);
                bitPos += 2;
            } else {
                // 1BPP: 8 pixels per byte
                currentByte |= (paletteIdx & 0x1) << (7 - bitPos);
                bitPos += 1;
            }

            if (bitPos >= 8) {
                bytes.push(currentByte);
                currentByte = 0;
                bitPos = 0;
            }
        }
    }

    if (bitPos > 0) {
        bytes.push(currentByte);
    }

    const name = path.basename(imagePath, path.extname(imagePath))
        .replace(/[^a-zA-Z0-9_]/g, '_');

    const flags = is2bpp ? 1 : 0;
    const flagsHumanReadable = is2bpp ? 'BLIT_2BPP' : 'BLIT_1BPP';

    return {
        name,
        rustName: name.toUpperCase(),
        width,
        height,
        flags,
        flagsHumanReadable,
        length: bytes.length,
        bytes: bytes.map(b => '0x' + b.toString(16).padStart(2, '0')).join(','),
        firstByte: '0x' + bytes[0].toString(16).padStart(2, '0'),
        restBytes: bytes.slice(1).map(b => '0x' + b.toString(16).padStart(2, '0')).join(',')
    };
}

module.exports = { run, runAll };
