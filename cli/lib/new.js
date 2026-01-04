const copy = require("recursive-copy");
const path = require("path");
const fs = require("fs").promises;

// Language configurations for FC PICO (256x240, global-base=16384)
const HELP = {
    assemblyscript: {
        name: "AssemblyScript",
        setup: "npm install",
        build: "npm run build",
        cart: "build/cart.wasm",
    },
    c: {
        name: "C",
        build: "make",
        cart: "build/cart.wasm",
    },
    cpp: {
        name: "C++",
        build: "make",
        cart: "build/cart.wasm",
    },
    go: {
        name: "Go (TinyGo)",
        build: "make",
        cart: "build/cart.wasm",
    },
    rust: {
        name: "Rust",
        build: "make",
        cart: "build/cart.wasm",
    },
    zig: {
        name: "Zig",
        build: "make",
        cart: "build/cart.wasm",
    }
};

async function run(destDir, opts) {
    const chalk = (await import('chalk')).default;

    const lang = opts.lang;

    // Validate language
    if (!HELP[lang]) {
        console.error(chalk.red(`Error: Unsupported language: ${lang}`));
        console.error(chalk.gray(`Supported languages: ${Object.keys(HELP).join(', ')}`));
        process.exit(1);
    }

    // Get template directory
    const templateDir = path.resolve(`${__dirname}/../assets/templates/${lang}`);

    // Check if template exists
    try {
        await fs.access(templateDir);
    } catch {
        console.error(chalk.red(`Error: Template not found for ${lang}`));
        process.exit(1);
    }

    // Copy template to destination
    try {
        await copy(templateDir, destDir, { dot: true });
    } catch (error) {
        if (error.code === 'EEXIST') {
            console.error(chalk.red(`Error: Directory already exists: ${destDir}`));
        } else {
            console.error(chalk.red(`Error copying template: ${error.message}`));
        }
        process.exit(1);
    }

    // Initialize project
    await init(destDir, lang);

    // Generate README
    await addReadme(destDir, lang);

    // Success message
    const help = HELP[lang];

    console.log(chalk.green(`\nCreated ${help.name} project at ${path.resolve(destDir)}`));
    console.log(chalk.gray("Resolution: 256x240, global-base: 16384"));
    console.log();

    if (help.setup) {
        console.log("First setup the project:");
        console.log(chalk.cyan(`    ${help.setup}`));
        console.log();
    }

    const isMakeBased = ['c', 'cpp', 'go', 'rust', 'zig'].includes(lang);

    console.log("Build:");
    console.log(chalk.cyan(`    ${help.build}`));
    console.log();

    console.log("Watch (auto-rebuild + browser preview):");
    if (isMakeBased) {
        console.log(chalk.cyan(`    make watch`));
    } else {
        console.log(chalk.cyan(`    npm run watch`));
    }
    console.log(chalk.gray("    Opens game in browser, reloads on file changes"));
    console.log();

    console.log("Upload to FC PICO:");
    if (isMakeBased) {
        console.log(chalk.cyan(`    make upload`));
    } else {
        console.log(chalk.cyan(`    npm run upload`));
    }
    console.log();

    console.log("Help:");
    console.log(chalk.cyan(`    ./wfc --help`));
    console.log(chalk.gray("    (If you move this folder, edit the path in wfc/wfc.cmd)"));
    console.log();
}

async function init(destDir, lang) {
    if (lang === "assemblyscript" || lang === "assemblyscript-3d") {
        const projectName = path.basename(path.resolve(destDir));
        const file = path.join(destDir, "package.json");
        try {
            let content = await fs.readFile(file, { encoding: 'utf-8' });
            content = content.replace(/\{\{name\}\}/g, projectName);
            await fs.writeFile(file, content, { encoding: 'utf-8' });
        } catch {
            // Ignore errors
        }
    }

    // Create wfc wrapper scripts
    await createW4fcWrapper(destDir, lang);

    if (lang === "rust") {
        const projectName = path.basename(path.resolve(destDir));
        // Convert to snake_case for Rust crate name
        const projectNameSnake = projectName.replace(/-/g, '_').toLowerCase();

        // Update Cargo.toml
        const cargoPath = path.join(destDir, "Cargo.toml");
        try {
            let content = await fs.readFile(cargoPath, { encoding: 'utf-8' });
            content = content.replace(/\{\{PROJECT_NAME\}\}/g, projectName);
            await fs.writeFile(cargoPath, content, { encoding: 'utf-8' });
        } catch {
            // Ignore errors
        }

        // Update Makefile
        const makefilePath = path.join(destDir, "Makefile");
        try {
            let content = await fs.readFile(makefilePath, { encoding: 'utf-8' });
            content = content.replace(/\{\{PROJECT_NAME_SNAKE\}\}/g, projectNameSnake);
            await fs.writeFile(makefilePath, content, { encoding: 'utf-8' });
        } catch {
            // Ignore errors
        }
    }

    // Calculate relative path to fc_pico_wasm4 and update Makefile/package.json
    await updateFcPicoPath(destDir, lang);
}

async function updateFcPicoPath(destDir, lang) {
    // Find fc_pico_wasm4 directory relative to project
    const projectAbsPath = path.resolve(destDir);
    const cliDir = path.resolve(__dirname, '..');
    const repoRoot = path.resolve(cliDir, '..');
    const fcPicoAbsPath = path.join(repoRoot, 'fc_pico_wasm4');

    // Calculate relative path from project to fc_pico_wasm4
    // Always use forward slashes for cross-platform compatibility
    const fcPicoRelPath = path.relative(projectAbsPath, fcPicoAbsPath).replace(/\\/g, '/');

    if (lang === "c" || lang === "cpp" || lang === "go" || lang === "rust" || lang === "zig") {
        const makefilePath = path.join(destDir, "Makefile");
        try {
            let content = await fs.readFile(makefilePath, { encoding: 'utf-8' });
            content = content.replace(
                /FC_PICO_DIR \?= \.\.\/fc_pico_wasm4/,
                `FC_PICO_DIR ?= ${fcPicoRelPath}`
            );
            await fs.writeFile(makefilePath, content, { encoding: 'utf-8' });
        } catch {
            // Ignore errors
        }
    }

    if (lang === "assemblyscript") {
        // Update pico.js with correct FC_PICO_DIR path
        const picoJsPath = path.join(destDir, "pico.js");
        try {
            let content = await fs.readFile(picoJsPath, { encoding: 'utf-8' });
            content = content.replace(
                /const FC_PICO_DIR = '\.\.\/fc_pico_wasm4';/,
                `const FC_PICO_DIR = '${fcPicoRelPath}';`
            );
            await fs.writeFile(picoJsPath, content, { encoding: 'utf-8' });
        } catch {
            // Ignore errors
        }
    }
}

async function addReadme(destDir, lang) {
    const help = HELP[lang];
    const projectName = path.basename(path.resolve(destDir));

    let uploadInstructions;
    if (lang === 'c' || lang === 'cpp' || lang === 'go' || lang === 'rust' || lang === 'zig') {
        uploadInstructions = 'make upload';
    } else {
        uploadInstructions = 'npm run upload';
    }

    const readme = `# ${projectName}

FC PICO game (256x240)

## Build

${help.setup ? `\`\`\`bash\n${help.setup}\n\`\`\`\n\n` : ''}\`\`\`bash
${help.build}
\`\`\`

## Upload to FC PICO

\`\`\`bash
${uploadInstructions}
\`\`\`

**Note:** Do not use -O3/-Ofast (causes color issues)
`;

    await fs.writeFile(path.join(destDir, 'README.md'), readme, { encoding: 'utf-8' });
}

/**
 * Create wfc wrapper scripts in the project directory
 * Creates both Unix (wfc) and Windows (wfc.cmd) versions
 * Calls cli/cli.js directly
 */
async function createW4fcWrapper(destDir, lang) {
    const projectAbsPath = path.resolve(destDir);
    const cliDir = path.resolve(__dirname, '..');
    // Always use forward slashes for cross-platform compatibility
    const cliJsRelPath = path.relative(projectAbsPath, path.join(cliDir, 'cli.js')).replace(/\\/g, '/');
    const help = HELP[lang];

    // Determine if this is a make-based or npm-based project
    const isMakeBased = ['c', 'cpp', 'go', 'rust', 'zig'].includes(lang);

    // Build command help text
    let commandHelp;
    if (isMakeBased) {
        commandHelp = `
#   make          - Build the game
#   make upload   - Build and upload to FC PICO
#   make clean    - Clean build artifacts
#   ./wfc watch  - Watch for changes and auto-rebuild`;
    } else {
        commandHelp = `
#   npm install       - Install dependencies (first time only)
#   npm run build     - Build the game
#   npm run upload    - Build and upload to FC PICO
#   npm start         - Start dev server with hot reload
#   ./wfc watch      - Watch for changes and auto-rebuild`;
    }

    // Unix shell script (Mac/Linux)
    const unixScript = `#!/usr/bin/env bash
# ============================================================
# wfc - FC PICO WASM-4 CLI wrapper
# ============================================================
# Project: ${help.name} (256x240)
# ============================================================
# Commands:
${commandHelp}
#   ./wfc --help - Show all wfc commands
# ============================================================
# NOTE: If you move this project folder, update the path below!
# このプロジェクトを移動したら、下のパスを更新してください！
# ============================================================
CLI_PATH="${cliJsRelPath}"
# ============================================================

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
node "$SCRIPT_DIR/$CLI_PATH" "$@"
`;

    // Windows batch script
    const winScript = `@echo off
REM ============================================================
REM wfc - FC PICO WASM-4 CLI wrapper
REM ============================================================
REM Project: ${help.name} (256x240)
REM ============================================================
REM Commands:
${commandHelp.replace(/#/g, 'REM')}
REM   wfc --help - Show all wfc commands
REM ============================================================
REM NOTE: If you move this project folder, update the path below!
REM このプロジェクトを移動したら、下のパスを更新してください！
REM ============================================================
set CLI_PATH=${cliJsRelPath}
REM ============================================================

node "%~dp0%CLI_PATH%" %*
`;

    // Node.js script (cross-platform, works on both Windows and Unix)
    const nodeScript = `#!/usr/bin/env node
// wfc.js - Cross-platform FC PICO WASM-4 CLI wrapper
// Works on both Windows and Unix/Mac
// Usage: node wfc.js watch
//        node wfc.js build build/cart.wasm
const path = require('path');
const cliPath = path.resolve(__dirname, '${cliJsRelPath.replace(/\\/g, '/')}');
process.argv = [process.argv[0], cliPath, ...process.argv.slice(2)];
require(cliPath);
`;

    const unixPath = path.join(destDir, 'wfc');
    const winPath = path.join(destDir, 'wfc.cmd');
    const nodePath = path.join(destDir, 'wfc.js');

    await fs.writeFile(unixPath, unixScript, { encoding: 'utf-8', mode: 0o755 });
    await fs.writeFile(winPath, winScript, { encoding: 'utf-8' });
    await fs.writeFile(nodePath, nodeScript, { encoding: 'utf-8' });

    // Make Unix script executable (chmod +x)
    try {
        await fs.chmod(unixPath, 0o755);
    } catch {
        // Ignore chmod errors on Windows
    }
}

module.exports = { run };
