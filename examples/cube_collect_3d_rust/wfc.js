#!/usr/bin/env node
// wfc.js - Cross-platform FC PICO WASM-4 CLI wrapper
// Works on both Windows and Unix/Mac
// Usage: node wfc.js watch
//        node wfc.js build build/cart.wasm
const path = require('path');
const cliPath = path.resolve(__dirname, '../../cli/cli.js');
process.argv = [process.argv[0], cliPath, ...process.argv.slice(2)];
require(cliPath);
