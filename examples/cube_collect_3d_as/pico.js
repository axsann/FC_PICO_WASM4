#!/usr/bin/env node
// FC PICO build/upload script
// All FC PICO paths are defined here

const { execSync } = require('child_process');
const fs = require('fs');
const path = require('path');

// ============================================================
// FC PICO Configuration - Edit this path if you move the project
// ============================================================
const FC_PICO_DIR = '../../fc_pico_wasm4';
const BOARD = 'rp2040:rp2040:rpipico2:flash=4194304_524288,freq=276,opt=Optimize2';
// ============================================================

const fcPicoPath = path.resolve(process.cwd(), FC_PICO_DIR);
const gameName = path.basename(process.cwd());

function run(cmd) {
  console.log(`> ${cmd}`);
  execSync(cmd, { stdio: 'inherit' });
}

function generateHeader() {
  const content = `// Auto-generated - do not edit manually
#ifndef WASM4_GAME_H
#define WASM4_GAME_H
#define WASM4_GAME_NAME "${gameName}"
#endif // WASM4_GAME_H
`;

  // Write locally
  fs.writeFileSync('wasm4_game.h', content);

  // Copy to fc_pico_wasm4 if exists
  if (fs.existsSync(fcPicoPath)) {
    fs.writeFileSync(path.join(fcPicoPath, 'wasm4_game.h'), content);
    console.log(`Generated ${fcPicoPath}/wasm4_game.h`);
  } else {
    console.log(`Generated wasm4_game.h (${FC_PICO_DIR} not found)`);
  }
}

function getPort() {
  try {
    const files = fs.readdirSync('/dev').filter(f => f.startsWith('cu.usbmodem'));
    return files.length > 0 ? `/dev/${files[0]}` : null;
  } catch {
    return null;
  }
}

const command = process.argv[2] || 'pico';

switch (command) {
  case 'pico':
    run('npm run build');
    run('wasm2c build/cart.wasm -o cart.c --module-name=cart');
    generateHeader();
    if (fs.existsSync(fcPicoPath)) {
      fs.copyFileSync('cart.c', path.join(fcPicoPath, 'cart.c'));
      fs.copyFileSync('cart.h', path.join(fcPicoPath, 'cart.h'));
      console.log(`Copied cart.c, cart.h to ${fcPicoPath}`);
    }
    break;

  case 'compile':
    run('node pico.js pico');
    if (fs.existsSync(fcPicoPath)) {
      run(`arduino-cli compile -b ${BOARD} ${fcPicoPath}`);
    } else {
      console.error(`Error: ${FC_PICO_DIR} not found`);
      process.exit(1);
    }
    break;

  case 'upload':
    run('node pico.js pico');
    const port = getPort();
    if (!port) {
      console.error('Error: No USB device found. Connect FC PICO and try again.');
      process.exit(1);
    }
    if (fs.existsSync(fcPicoPath)) {
      run(`arduino-cli compile -b ${BOARD} ${fcPicoPath}`);
      run(`arduino-cli upload -b ${BOARD} -p ${port} ${fcPicoPath}`);
      console.log('Upload complete!');
    } else {
      console.error(`Error: ${FC_PICO_DIR} not found`);
      process.exit(1);
    }
    break;

  default:
    console.log('Usage: node pico.js [pico|compile|upload]');
    console.log('  pico    - Build and convert to cart.c');
    console.log('  compile - Build and compile FC PICO firmware');
    console.log('  upload  - Build, compile, and upload to FC PICO');
}
