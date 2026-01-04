const path = require("path");
const fs = require("fs/promises");
const wasm2c = require("./utils/wasm2c");

async function run(wasmFile, opts) {
    const chalk = (await import('chalk')).default;

    // Resolve paths
    const wasmPath = path.resolve(wasmFile);
    const outputDir = path.resolve(opts.output);

    // Determine game name
    const gameName = opts.name || path.basename(wasmFile, ".wasm");

    console.log(chalk.bold(`\nFC PICO Build: ${gameName}\n`));

    try {
        // Convert WASM to C
        const result = await wasm2c.convert(wasmPath, outputDir, {
            name: gameName,
            validate: opts.validate !== false
        });

        // Success output
        console.log(chalk.green("\nConversion successful!"));
        console.log("");
        console.log("Generated files:");
        console.log(`  ${chalk.cyan(result.c)} (${formatSize(result.cSize)})`);
        console.log(`  ${chalk.cyan(result.h)} (${formatSize(result.hSize)})`);
        console.log(`  ${chalk.cyan(path.join(outputDir, "wasm4_game.h"))}`);

        // Arduino IDE instructions
        console.log(chalk.bold("\nNext steps:"));
        console.log(chalk.gray("  1. Open fc_pico_wasm4/fc_pico_wasm4.ino in Arduino IDE"));
        console.log(chalk.gray("  2. Select: Tools > Board > Raspberry Pi Pico 2"));
        console.log(chalk.gray("  3. Set: CPU Speed: 276 MHz, Optimize: -O2"));
        console.log(chalk.gray("  4. Click Upload (or Sketch > Upload)"));
        console.log(chalk.gray("  5. Insert FC PICO into Famicom and power on"));

        // Warning about -O3
        console.log("");
        console.log(chalk.yellow("Note: Do not use -O3 or -Ofast optimization."));
        console.log(chalk.gray("      These can cause color issues due to strict aliasing."));

        console.log("");

    } catch (error) {
        console.error(chalk.red(`\nError: ${error.message}`));
        process.exit(1);
    }
}

function formatSize(bytes) {
    if (bytes < 1024) {
        return `${bytes} B`;
    } else if (bytes < 1024 * 1024) {
        return `${(bytes / 1024).toFixed(1)} KB`;
    } else {
        return `${(bytes / (1024 * 1024)).toFixed(1)} MB`;
    }
}

module.exports = { run };
