const express = require("express");
const fs = require('node:fs/promises');
const os = require("os");
const path = require("path");
const { Server: WebSocketServer } = require("ws");
const open = require("open");
const process = require("process");

async function start(cartFile, opts) {
    const chalk = (await import('chalk')).default;

    const app = express();

    // Disable caching for development (must be before route handlers)
    app.use((req, res, next) => {
        res.set('Cache-Control', 'no-store, no-cache, must-revalidate, private');
        res.set('Pragma', 'no-cache');
        res.set('Expires', '0');
        next();
    });

    // Serve the cart file
    if (!(await fs.stat(cartFile)).isFile()) {
        console.error(chalk.red(`Error: ${cartFile} is not a file`));
        process.exit(1);
    }

    const cartName = path.basename(cartFile, '.wasm');
    const diskName = `fcpico-${cartName}`;
    const runtimeDir = path.resolve(__dirname, '../assets/runtime');

    // Serve cart.wasm
    app.get("/cart.wasm", (req, res) => {
        res.sendFile(path.resolve(cartFile));
    });

    // Serve source map if available
    app.get("/cart.wasm.map", (req, res) => {
        const mapFile = path.resolve(cartFile + ".map");
        if (require('fs').existsSync(mapFile)) {
            res.sendFile(mapFile);
        } else {
            res.status(404).send("Not found");
        }
    });

    // Serve runtime.js
    app.get("/runtime.js", (req, res) => {
        res.sendFile(path.join(runtimeDir, 'runtime.js'));
    });

    // Serve GL3D WASM module (JavaScript loader)
    app.get("/gl3d.js", (req, res) => {
        res.sendFile(path.join(runtimeDir, 'gl3d.js'));
    });

    // Serve GL3D WASM module (WebAssembly binary)
    app.get("/gl3d.wasm", (req, res) => {
        res.type('application/wasm');
        res.sendFile(path.join(runtimeDir, 'gl3d.wasm'));
    });

    // Serve NES APU AudioWorklet processor
    app.get("/nes-apu-processor.js", (req, res) => {
        res.sendFile(path.join(runtimeDir, 'nes-apu-processor.js'));
    });

    // Serve NSF player (6502 emulator for NSF playback)
    app.get("/nsf-player.js", (req, res) => {
        res.sendFile(path.join(runtimeDir, 'nsf-player.js'));
    });

    // Serve main page with cart name substitution
    app.get("/", async (req, res) => {
        try {
            let html = await fs.readFile(path.join(runtimeDir, 'index.html'), 'utf-8');
            html = html.replace(/\{\{CART_NAME\}\}/g, cartName);
            html = html.replace(/\{\{DISK_NAME\}\}/g, diskName);
            res.send(html);
        } catch (err) {
            res.status(500).send(`Error loading runtime: ${err.message}`);
        }
    });

    const first_port = parseInt(opts.port) || 4444;
    let port = first_port;

    const webServer = app.listen(port, successfulListen);

    async function successfulListen() {
        if (port != first_port) {
            console.log(chalk.yellow(`Unable to bind on port ${first_port}, using ${port} instead.`));
        }
        console.log(`\n${chalk.bold('FC PICO Web Runtime')}`);
        console.log(`Cart: ${chalk.cyan(cartName)}`);
        console.log(`URL:  ${chalk.green(`http://localhost:${port}`)}`);
        console.log(chalk.gray("\nPress Ctrl+C to exit.\n"));

        if (opts.open !== false) {
            open(`http://localhost:${port}`);
        }
    }

    let attempts = 0;
    webServer.on("error", (e) => {
        if (e.code === "EADDRINUSE") {
            if (++attempts <= 100) {
                port++;
                webServer.listen(port, successfulListen);
            } else {
                console.error(chalk.red(`Error: Unable to find an available port between ${first_port}-${port}`));
                process.exit(1);
            }
        } else {
            throw e;
        }
    });

    // WebSocket for hot reload
    const wSocketServer = new WebSocketServer({ noServer: true });
    wSocketServer.on("connection", socket => {
        socket.on("message", message => {
            // Handle trace output from runtime
            console.log(chalk.gray(`[trace] ${message}`));
        });
    });

    webServer.on("upgrade", (request, socket, head) => {
        wSocketServer.handleUpgrade(request, socket, head, socket => {
            wSocketServer.emit("connection", socket, request);
        });
    });

    const hot = opts.hot || false;
    const settleTime = parseInt(opts.settleTime) || 300;

    // Watch for cart file changes
    watchPath(cartFile, settleTime, () => {
        let sentReload = false;
        for (let client of wSocketServer.clients) {
            client.send(hot ? "hotswap" : "reload");
            sentReload = true;
        }
        if (sentReload) {
            const now = new Date();
            const time_string = `${String(now.getHours()).padStart(2, '0')}:${String(now.getMinutes()).padStart(2, '0')}`;
            if (hot) {
                console.log(chalk.yellow(`${time_string} Hot swapped ${cartName}`));
            } else {
                console.log(chalk.green(`${time_string} Reloaded ${cartName}`));
            }
        }
    });

    // Return server info for external use
    return { port, wSocketServer };
}

async function wait(ms) {
    return new Promise((resolve) => setTimeout(resolve, ms));
}

async function watchPath(filePath, pollTime, handleFreshFile) {
    let prev_modified_time = await getModifiedTime(filePath);

    while (true) {
        // File is settled loop
        while (true) {
            await wait(pollTime);
            let curr_modified_time = await getModifiedTime(filePath);
            if (curr_modified_time !== prev_modified_time) {
                prev_modified_time = curr_modified_time;
                break;
            }
            prev_modified_time = curr_modified_time;
        }

        // File is being modified loop
        while (true) {
            await wait(pollTime);
            let curr_modified_time = await getModifiedTime(filePath);
            let file_is_not_missing = curr_modified_time !== null;
            let file_was_not_modified = curr_modified_time === prev_modified_time;

            if (file_is_not_missing && file_was_not_modified) {
                handleFreshFile();
                prev_modified_time = curr_modified_time;
                break;
            }
            prev_modified_time = curr_modified_time;
        }
    }
}

async function getModifiedTime(filePath) {
    try {
        return (await fs.stat(filePath)).mtimeMs;
    } catch (error) {
        if (error.code === "ENOENT") {
            return null;
        }
        throw error;
    }
}

module.exports = { start };
