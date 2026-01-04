const fs = require("fs");
const path = require("path");
const { spawn } = require("child_process");
const watch = require("node-watch");

const server = require("./server");
const wasm2c = require("./utils/wasm2c");

async function start(opts) {
    const chalk = (await import('chalk')).default;

    let buildCommand, buildParams, buildOutput;

    // Detect project type
    // Makefile takes priority - all FC PICO templates output to build/cart.wasm
    if (fs.existsSync("Makefile")) {
        buildCommand = "make";
        buildParams = ["--silent"];
        buildOutput = "build/cart.wasm";

    } else if (fs.existsSync("package.json")) {
        buildCommand = "npm";
        buildParams = ["--silent", "run", "build"];
        buildOutput = "build/cart.wasm";

    } else if (fs.existsSync("Cargo.toml")) {
        buildCommand = "cargo";
        buildParams = ["build", "--quiet"];
        buildOutput = "target/wasm32-unknown-unknown/debug/cart.wasm";

    } else if (fs.existsSync("build.zig")) {
        buildCommand = "zig";
        buildParams = ["build"];
        buildOutput = "zig-out/bin/cart.wasm";

    } else if (fs.existsSync("cart.nimble")) {
        buildCommand = "nimble";
        buildParams = ["dbg"];
        buildOutput = "build/cart.wasm";

    } else {
        console.error(chalk.red("This directory doesn't look like a WASM-4 project."));
        console.error(chalk.gray("Expected one of: Cargo.toml, package.json, build.zig, cart.nimble, Makefile"));
        process.exit(1);
    }

    const convertToPico = opts.pico || false;
    const outputDir = opts.output || "../fc_pico_wasm4";

    let currentlyBuilding = false;
    let rebuildAfterBuild = false;
    let serverStarted = false;
    let serverInfo = null;

    async function build() {
        currentlyBuilding = true;

        const now = new Date();
        const time_string = `${String(now.getHours()).padStart(2, '0')}:${String(now.getMinutes()).padStart(2, '0')}`;
        console.log(chalk.gray(`${time_string} Building...`));

        const child = spawn(buildCommand, buildParams, { stdio: "inherit", shell: true });

        child.on("exit", async (code) => {
            if (code === 0) {
                // Build successful
                console.log(chalk.green(`${time_string} Build successful`));

                if (convertToPico && fs.existsSync(buildOutput)) {
                    // Convert to cart.c for FC PICO
                    try {
                        const result = await wasm2c.convert(buildOutput, outputDir, {
                            name: path.basename(process.cwd()),
                            validate: true,
                            silent: true
                        });
                        console.log(chalk.cyan(`${time_string} cart.c updated (${formatSize(result.cSize)})`));
                    } catch (error) {
                        console.error(chalk.red(`wasm2c error: ${error.message}`));
                    }
                }

                // Start or reload server
                if (!serverStarted && fs.existsSync(buildOutput)) {
                    serverStarted = true;
                    serverInfo = await server.start(buildOutput, {
                        ...opts,
                        hot: opts.hot || false
                    });
                }
                // Note: server.js watches the cart file and sends reload signals automatically

            } else {
                console.log(chalk.red(`${time_string} Build failed (exit code ${code})`));
            }

            currentlyBuilding = false;

            if (rebuildAfterBuild) {
                rebuildAfterBuild = false;
                build();
            }
        });
    }

    console.log(chalk.bold(`\nFC PICO Watch Mode\n`));
    console.log(`Build:  ${chalk.cyan(buildCommand + " " + buildParams.join(" "))}`);
    console.log(`Output: ${chalk.cyan(buildOutput)}`);

    if (convertToPico) {
        console.log(`Pico:   ${chalk.cyan(outputDir + "/cart.c")}`);
    }

    console.log();
    console.log(chalk.gray("Watching for file changes...\n"));

    // Initial build
    build();

    let buildTimeoutId = 0;

    function watchFilter(file, skip) {
        const directories = path.dirname(file).split(path.sep);

        // Don't descend into certain directories
        if (['.git', '.zig-cache', 'node_modules', 'build', 'target', 'zig-out', 'fc_pico_wasm4'].some(dir => directories.includes(dir))) {
            return skip;
        }

        // Only trigger on source file changes
        return /\.(c|cpp|d|go|gr|h|nelua|nim|odin|pn|porth|rol|rs|ts|wat|zig)$/.test(file);
    }

    watch("./", { recursive: true, filter: watchFilter }, (event, file) => {
        if (!currentlyBuilding) {
            console.log(chalk.gray(`Changed: ${file}`));
            clearTimeout(buildTimeoutId);
            buildTimeoutId = setTimeout(build, 50);
        } else {
            rebuildAfterBuild = true;
        }
    });
}

function formatSize(bytes) {
    if (bytes < 1024) return `${bytes} B`;
    if (bytes < 1024 * 1024) return `${(bytes / 1024).toFixed(1)} KB`;
    return `${(bytes / (1024 * 1024)).toFixed(1)} MB`;
}

module.exports = { start };
