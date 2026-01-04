#!/usr/bin/env node

const { program, Option } = require("commander");
const pkg = require('./package.json');

// Supported languages for project creation
const LANGS = ["assemblyscript", "c", "cpp", "go", "rust", "zig"];
const langOption = new Option("--lang <lang>", "Use the given language")
    .choices(LANGS);

function requireLang(opts) {
    if (opts.lang) {
        return opts.lang;
    }

    if (opts.assemblyscript || opts.as) {
        return "assemblyscript";
    } else if (opts.c) {
        return "c";
    } else if (opts.cpp) {
        return "cpp";
    } else if (opts.go) {
        return "go";
    } else if (opts.rust) {
        return "rust";
    } else if (opts.zig) {
        return "zig";
    }

    console.error("You must specify a programming language: --as, --c, --cpp, --go, --rust, or --zig");
    process.exit(1);
}

// Helper to add language options to a command
const addLangOptions = (cmd) =>
    cmd
        .option("--as, --assemblyscript", "Create AssemblyScript project")
        .option("--c", "Create C project")
        .option("--cpp", "Create C++ project")
        .option("--go", "Create Go (TinyGo) project")
        .option("--rust", "Create Rust project")
        .option("--zig", "Create Zig project")
        .addOption(langOption);

// ============================================================================
// wfc new <directory> - Create new project
// ============================================================================
addLangOptions(
    program.command("new <directory>")
        .alias("create")
        .description("Create a new FC PICO game project (256x240)")
)
    .action((dir, opts) => {
        const newCmd = require("./lib/new");
        opts.lang = requireLang(opts);
        newCmd.run(dir, opts);
    });

// ============================================================================
// wfc init - Create project in current folder
// ============================================================================
addLangOptions(
    program.command("init")
        .description("Create a new FC PICO game project in current folder")
)
    .action(opts => {
        const newCmd = require("./lib/new");
        opts.lang = requireLang(opts);
        newCmd.run(".", opts);
    });

// ============================================================================
// wfc build <cart> - Convert WASM to cart.c/cart.h
// ============================================================================
program.command("build <cart>")
    .description("Convert WASM cartridge to cart.c/cart.h for FC PICO")
    .option("-o, --output <dir>", "Output directory", "../fc_pico_wasm4")
    .option("-n, --name <name>", "Game name for save file separation")
    .option("--no-validate", "Skip WASM validation")
    .action((cart, opts) => {
        const build = require("./lib/build");
        build.run(cart, opts);
    });

// ============================================================================
// wfc watch - Auto-rebuild on file changes
// ============================================================================
program.command("watch")
    .description("Rebuild and refresh when source code changes")
    .option("--port <port>", "Web server port", "4444")
    .option("--no-open", "Don't open browser")
    .option("--hot", "Enable hot swapping", false)
    .option("--pico", "Also run wasm2c conversion after build", false)
    .option("-o, --output <dir>", "Output directory for cart.c (with --pico)", "../fc_pico_wasm4")
    .action(opts => {
        const watch = require("./lib/watch");
        watch.start(opts);
    });

// ============================================================================
// wfc run <cart> - Open in web runtime
// ============================================================================
program.command("run <cart>")
    .description("Open a cartridge in the web runtime")
    .option("--port <port>", "Web server port", "4444")
    .option("--no-open", "Don't open browser")
    .option("--hot", "Enable hot swapping", false)
    .option("--settle-time <time>", "Reload settle time in ms", "300")
    .action((cart, opts) => {
        const server = require("./lib/server");
        server.start(cart, opts);
    });

// ============================================================================
// wfc png2src <images...> - Convert PNG to source code
// ============================================================================
addLangOptions(
    program.command("png2src <images...>")
        .description("Convert images to source code")
)
    .option("-t, --template <file>", "Template file with custom output format")
    .option("-o, --output <file>", "File to write result to", "-")
    .action((images, opts) => {
        const png2src = require("./lib/png2src");
        if (!opts.template) {
            opts.lang = requireLang(opts);
        }
        try {
            png2src.runAll(images, opts);
        } catch (error) {
            console.error(error.message);
            process.exit(1);
        }
    });

// ============================================================================
// wfc games - Game library management
// ============================================================================
const gamesCmd = program.command("games")
    .description("Manage FC PICO game library");

gamesCmd.command("list")
    .description("List all available games")
    .option("--converted", "Show only pre-converted games")
    .option("--wasm", "Show only WASM games")
    .action(opts => {
        const games = require("./lib/games");
        games.list(opts);
    });

gamesCmd.command("search <query>")
    .description("Search games by name or author")
    .action((query, opts) => {
        const games = require("./lib/games");
        games.search(query, opts);
    });

gamesCmd.command("select <game>")
    .description("Copy game to fc_pico_wasm4 folder")
    .option("-o, --output <dir>", "Output directory", "../fc_pico_wasm4")
    .action((game, opts) => {
        const games = require("./lib/games");
        games.select(game, opts);
    });

gamesCmd.command("convert <game>")
    .description("Convert WASM game to cart.c")
    .option("-o, --output <dir>", "Output directory", "../fc_pico_wasm4")
    .action((game, opts) => {
        const games = require("./lib/games");
        games.convert(game, opts);
    });

// ============================================================================
// wfc info - Show environment info
// ============================================================================
program.command("info")
    .description("Show FC PICO environment information")
    .action(() => {
        const info = require("./lib/info");
        info.run();
    });

// ============================================================================
// Program configuration
// ============================================================================
program
    .name("wfc")
    .description("WASM-4 FC CLI: Build games for Famicom (256x240)\n\nFC PICO runs WASM-4 games on real Famicom hardware using Raspberry Pi Pico 2.")
    .version(pkg.version);

program.parse();

// Handle unhandled rejections
process.on('unhandledRejection', error => {
    console.error(error.message);
    process.exit(1);
});
