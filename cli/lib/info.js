const { execSync } = require("child_process");
const fs = require("fs");
const path = require("path");

// Check if a command exists
function commandExists(cmd) {
    try {
        execSync(`which ${cmd}`, { stdio: 'ignore' });
        return true;
    } catch {
        return false;
    }
}

// Get command version
function getVersion(cmd, args = "--version") {
    try {
        const output = execSync(`${cmd} ${args}`, { encoding: 'utf8', stdio: ['pipe', 'pipe', 'ignore'] });
        return output.trim().split('\n')[0];
    } catch {
        return null;
    }
}

// Find FC PICO project root
function findProjectRoot() {
    let dir = process.cwd();
    while (dir !== path.dirname(dir)) {
        if (fs.existsSync(path.join(dir, 'fc_pico_wasm4', 'fc_pico_wasm4.ino'))) {
            return dir;
        }
        dir = path.dirname(dir);
    }
    return null;
}

// Count games in directory
function countGames(dir) {
    if (!fs.existsSync(dir)) return 0;
    try {
        const files = fs.readdirSync(dir);
        // Count .wasm files or directories with .c files
        if (dir.includes('wasm4_carts_c')) {
            return files.filter(f => f.endsWith('.c') && !f.includes('cart')).length;
        }
        return files.filter(f => f.endsWith('.wasm')).length;
    } catch {
        return 0;
    }
}

async function run() {
    const chalk = (await import('chalk')).default;

    console.log(chalk.bold.cyan("\n=== FC PICO WASM-4 CLI Environment ===\n"));

    // Tool availability
    console.log(chalk.bold("Tools:"));

    const tools = [
        { name: 'wasm2c', required: true, install: 'brew install wabt (macOS) / apt install wabt (Ubuntu)' },
        { name: 'node', required: true },
        { name: 'npm', required: true },
    ];

    for (const tool of tools) {
        const exists = commandExists(tool.name);
        const version = exists ? getVersion(tool.name) : null;
        const status = exists
            ? chalk.green(`OK`) + (version ? chalk.gray(` (${version})`) : '')
            : (tool.required ? chalk.red('NOT FOUND') : chalk.yellow('not installed'));

        console.log(`  ${tool.name.padEnd(10)} ${status}`);
        if (!exists && tool.install) {
            console.log(chalk.gray(`             Install: ${tool.install}`));
        }
    }

    // Check wasm2c specifically (critical for FC PICO)
    const wasm2cExists = commandExists('wasm2c');
    if (!wasm2cExists) {
        console.log(chalk.red.bold("\nWARNING: wasm2c is required for FC PICO development!"));
        console.log(chalk.gray("wasm2c converts WASM to C code for the Pico."));
    }

    // Project info
    console.log(chalk.bold("\nProject:"));
    const projectRoot = findProjectRoot();
    if (projectRoot) {
        console.log(`  Root:       ${chalk.green(projectRoot)}`);

        // Check for game libraries
        const wasmCartsDir = path.join(projectRoot, 'wasm4', 'site', 'static', 'carts');
        const convertedCartsDir = path.join(projectRoot, 'wasm4_carts_c');

        const wasmCount = countGames(wasmCartsDir);
        const convertedCount = countGames(convertedCartsDir);

        console.log(`  WASM games: ${wasmCount > 0 ? chalk.green(wasmCount) : chalk.gray('0')}`);
        console.log(`  C games:    ${convertedCount > 0 ? chalk.green(convertedCount) : chalk.gray('0')}`);

        // Check current cart
        const cartC = path.join(projectRoot, 'fc_pico_wasm4', 'cart.c');
        const gameHeader = path.join(projectRoot, 'fc_pico_wasm4', 'wasm4_game.h');

        if (fs.existsSync(cartC)) {
            console.log(`  Cart:       ${chalk.green('cart.c exists')}`);

            // Try to read game name
            if (fs.existsSync(gameHeader)) {
                try {
                    const content = fs.readFileSync(gameHeader, 'utf8');
                    const match = content.match(/WASM4_GAME_NAME\s+"([^"]+)"/);
                    if (match) {
                        console.log(`  Game:       ${chalk.cyan(match[1])}`);
                    }
                } catch {}
            }
        } else {
            console.log(`  Cart:       ${chalk.gray('no cart.c')}`);
        }
    } else {
        console.log(`  ${chalk.gray('Not in FC PICO project directory')}`);
    }

    // Display info
    console.log(chalk.bold("\nResolution:"));
    console.log(`  256x240 (Famicom native, global-base: 16384)`);

    // Quick commands
    console.log(chalk.bold("\nQuick Start:"));
    console.log(chalk.gray("  wfc new myproject --c         # Create C project"));
    console.log(chalk.gray("  wfc new myproject --go        # Create Go project"));
    console.log(chalk.gray("  wfc new myproject --as        # Create AssemblyScript project"));
    console.log(chalk.gray("  wfc games list                # List available games"));
    console.log(chalk.gray("  wfc games select snake        # Select a game"));
    console.log(chalk.gray("  wfc build cart.wasm           # Convert WASM to cart.c"));
    console.log(chalk.gray("  wfc watch --pico              # Watch + auto-convert"));

    console.log("");
}

module.exports = { run };
