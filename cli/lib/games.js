const fs = require("fs/promises");
const fsSync = require("fs");
const path = require("path");
const wasm2c = require("./utils/wasm2c");

// Find FC PICO project root
function findProjectRoot() {
    let dir = process.cwd();
    while (dir !== path.dirname(dir)) {
        if (fsSync.existsSync(path.join(dir, 'fc_pico_wasm4', 'fc_pico_wasm4.ino'))) {
            return dir;
        }
        if (fsSync.existsSync(path.join(dir, 'wasm4_carts_c'))) {
            return dir;
        }
        dir = path.dirname(dir);
    }
    return null;
}

// Get game directories
function getGameDirs(projectRoot) {
    return {
        wasmCarts: path.join(projectRoot, 'wasm4', 'site', 'static', 'carts'),
        convertedCarts: path.join(projectRoot, 'wasm4_carts_c'),
        fcPico: path.join(projectRoot, 'fc_pico_wasm4')
    };
}

// Find all available games
async function findAllGames(projectRoot) {
    const dirs = getGameDirs(projectRoot);
    const games = new Map();

    // Scan pre-converted C games
    if (fsSync.existsSync(dirs.convertedCarts)) {
        const files = await fs.readdir(dirs.convertedCarts);
        const cFiles = files.filter(f => f.endsWith('.c') && !f.startsWith('cart'));

        for (const cFile of cFiles) {
            const name = path.basename(cFile, '.c');
            const mdFile = path.join(dirs.convertedCarts, `${name}.md`);
            const pngFile = path.join(dirs.convertedCarts, `${name}.png`);

            let metadata = { title: name, author: '' };

            // Try to parse metadata from .md file
            if (fsSync.existsSync(mdFile)) {
                try {
                    const content = await fs.readFile(mdFile, 'utf8');
                    const titleMatch = content.match(/title:\s*["']?([^"'\n]+)/);
                    const authorMatch = content.match(/author:\s*["']?([^"'\n]+)/);
                    if (titleMatch) metadata.title = titleMatch[1].trim();
                    if (authorMatch) metadata.author = authorMatch[1].trim();
                } catch {}
            }

            games.set(name, {
                name,
                title: metadata.title,
                author: metadata.author,
                hasC: true,
                hasWasm: false,
                hasPng: fsSync.existsSync(pngFile),
                cPath: path.join(dirs.convertedCarts, cFile),
                hPath: path.join(dirs.convertedCarts, `${name}.h`),
            });
        }
    }

    // Scan WASM games
    if (fsSync.existsSync(dirs.wasmCarts)) {
        const files = await fs.readdir(dirs.wasmCarts);
        const wasmFiles = files.filter(f => f.endsWith('.wasm'));

        for (const wasmFile of wasmFiles) {
            const name = path.basename(wasmFile, '.wasm');

            if (games.has(name)) {
                // Already exists from C, mark as having WASM too
                games.get(name).hasWasm = true;
                games.get(name).wasmPath = path.join(dirs.wasmCarts, wasmFile);
            } else {
                games.set(name, {
                    name,
                    title: name,
                    author: '',
                    hasC: false,
                    hasWasm: true,
                    hasPng: false,
                    wasmPath: path.join(dirs.wasmCarts, wasmFile),
                });
            }
        }
    }

    return Array.from(games.values()).sort((a, b) => a.name.localeCompare(b.name));
}

// List all games
async function list(opts) {
    const chalk = (await import('chalk')).default;

    const projectRoot = findProjectRoot();
    if (!projectRoot) {
        console.error(chalk.red("Error: Not in FC PICO project directory"));
        process.exit(1);
    }

    const games = await findAllGames(projectRoot);

    // Filter based on options
    let filtered = games;
    if (opts.converted) {
        filtered = games.filter(g => g.hasC);
    } else if (opts.wasm) {
        filtered = games.filter(g => g.hasWasm && !g.hasC);
    }

    console.log(chalk.bold(`\nFC PICO Game Library (${filtered.length} games)\n`));

    // Header
    console.log(chalk.gray('  Type  Name                           Author'));
    console.log(chalk.gray('  ----  ------------------------------  --------------------'));

    for (const game of filtered) {
        const typeTag = game.hasC
            ? chalk.green('[C]')
            : chalk.yellow('[W]');

        const name = game.name.padEnd(30);
        const author = (game.author || '').substring(0, 20);

        console.log(`  ${typeTag}  ${name}  ${chalk.gray(author)}`);
    }

    console.log("");
    console.log(chalk.gray("  [C] = Pre-converted to C (instant selection)"));
    console.log(chalk.gray("  [W] = WASM only (requires wasm2c conversion)"));
    console.log("");
}

// Search games
async function search(query, opts) {
    const chalk = (await import('chalk')).default;

    const projectRoot = findProjectRoot();
    if (!projectRoot) {
        console.error(chalk.red("Error: Not in FC PICO project directory"));
        process.exit(1);
    }

    const games = await findAllGames(projectRoot);
    const queryLower = query.toLowerCase();

    const matches = games.filter(g =>
        g.name.toLowerCase().includes(queryLower) ||
        g.title.toLowerCase().includes(queryLower) ||
        g.author.toLowerCase().includes(queryLower)
    );

    console.log(chalk.bold(`\nSearch results for "${query}" (${matches.length} matches)\n`));

    if (matches.length === 0) {
        console.log(chalk.gray("  No games found."));
        console.log("");
        return;
    }

    for (const game of matches) {
        const typeTag = game.hasC
            ? chalk.green('[C]')
            : chalk.yellow('[W]');

        console.log(`  ${typeTag} ${chalk.bold(game.name)}`);
        if (game.title !== game.name) {
            console.log(`       Title: ${game.title}`);
        }
        if (game.author) {
            console.log(`       Author: ${game.author}`);
        }
        console.log("");
    }
}

// Select and copy a pre-converted game
async function select(gameName, opts) {
    const chalk = (await import('chalk')).default;

    const projectRoot = findProjectRoot();
    if (!projectRoot) {
        console.error(chalk.red("Error: Not in FC PICO project directory"));
        process.exit(1);
    }

    const games = await findAllGames(projectRoot);
    const game = games.find(g => g.name.toLowerCase() === gameName.toLowerCase());

    if (!game) {
        console.error(chalk.red(`Error: Game "${gameName}" not found`));
        console.log(chalk.gray(`Use 'wfc games list' to see available games`));
        process.exit(1);
    }

    if (!game.hasC) {
        console.error(chalk.red(`Error: "${gameName}" is not pre-converted`));
        console.log(chalk.gray(`Use 'wfc games convert ${gameName}' to convert from WASM`));
        process.exit(1);
    }

    const outputDir = path.resolve(opts.output);

    console.log(chalk.bold(`\nSelecting game: ${game.name}\n`));

    try {
        // Copy C file
        const destC = path.join(outputDir, 'cart.c');
        let cContent = await fs.readFile(game.cPath, 'utf8');

        // Add game marker if not present
        if (!cContent.includes('WASM4_GAME:')) {
            cContent = `/* WASM4_GAME: ${game.name} */\n` + cContent;
        }

        await fs.writeFile(destC, cContent);
        console.log(`  Copied: ${chalk.cyan('cart.c')}`);

        // Copy H file
        if (fsSync.existsSync(game.hPath)) {
            const destH = path.join(outputDir, 'cart.h');
            let hContent = await fs.readFile(game.hPath, 'utf8');

            // Fix header guard
            hContent = hContent.replace(/([A-Z0-9_]+)_H_GENERATED_/g, 'CART_H_GENERATED_');

            await fs.writeFile(destH, hContent);
            console.log(`  Copied: ${chalk.cyan('cart.h')}`);
        }

        // Create wasm4_game.h
        const gameHeader = path.join(outputDir, 'wasm4_game.h');
        const gameHeaderContent = `// Auto-generated by wfc - do not edit manually
#ifndef WASM4_GAME_H
#define WASM4_GAME_H

#define WASM4_GAME_NAME "${game.name}"

#endif // WASM4_GAME_H
`;
        await fs.writeFile(gameHeader, gameHeaderContent);
        console.log(`  Created: ${chalk.cyan('wasm4_game.h')}`);

        console.log(chalk.green(`\nGame "${game.name}" selected successfully!`));

        // Show game info
        if (game.title !== game.name || game.author) {
            console.log("");
            if (game.title !== game.name) {
                console.log(`  Title: ${game.title}`);
            }
            if (game.author) {
                console.log(`  Author: ${game.author}`);
            }
        }

        console.log(chalk.gray("\nNext: Open Arduino IDE and upload to FC PICO"));
        console.log("");

    } catch (error) {
        console.error(chalk.red(`Error: ${error.message}`));
        process.exit(1);
    }
}

// Convert a WASM game to C
async function convert(gameName, opts) {
    const chalk = (await import('chalk')).default;

    const projectRoot = findProjectRoot();
    if (!projectRoot) {
        console.error(chalk.red("Error: Not in FC PICO project directory"));
        process.exit(1);
    }

    const games = await findAllGames(projectRoot);
    const game = games.find(g => g.name.toLowerCase() === gameName.toLowerCase());

    if (!game) {
        console.error(chalk.red(`Error: Game "${gameName}" not found`));
        console.log(chalk.gray(`Use 'wfc games list' to see available games`));
        process.exit(1);
    }

    if (!game.hasWasm) {
        if (game.hasC) {
            console.log(chalk.yellow(`Game "${gameName}" is already pre-converted.`));
            console.log(chalk.gray(`Use 'wfc games select ${gameName}' to use it.`));
            process.exit(0);
        }
        console.error(chalk.red(`Error: No WASM file found for "${gameName}"`));
        process.exit(1);
    }

    const outputDir = path.resolve(opts.output);

    console.log(chalk.bold(`\nConverting game: ${game.name}\n`));

    try {
        const result = await wasm2c.convert(game.wasmPath, outputDir, {
            name: game.name,
            validate: true
        });

        console.log(chalk.green("\nConversion successful!"));
        console.log(`  ${chalk.cyan('cart.c')} (${formatSize(result.cSize)})`);
        console.log(`  ${chalk.cyan('cart.h')} (${formatSize(result.hSize)})`);
        console.log(`  ${chalk.cyan('wasm4_game.h')}`);

        console.log(chalk.gray("\nNext: Open Arduino IDE and upload to FC PICO"));
        console.log("");

    } catch (error) {
        console.error(chalk.red(`Error: ${error.message}`));
        process.exit(1);
    }
}

function formatSize(bytes) {
    if (bytes < 1024) return `${bytes} B`;
    if (bytes < 1024 * 1024) return `${(bytes / 1024).toFixed(1)} KB`;
    return `${(bytes / (1024 * 1024)).toFixed(1)} MB`;
}

module.exports = { list, search, select, convert };
