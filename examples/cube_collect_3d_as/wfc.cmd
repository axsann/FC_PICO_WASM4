@echo off
REM ============================================================
REM wfc - FC PICO WASM-4 CLI wrapper
REM ============================================================
REM Project: AssemblyScript 3D (256x240)
REM ============================================================
REM Commands:

REM   npm install       - Install dependencies (first time only)
REM   npm run build     - Build the game
REM   npm run upload    - Build and upload to FC PICO
REM   npm start         - Start dev server with hot reload
REM   ./wfc watch      - Watch for changes and auto-rebuild
REM   wfc --help - Show all wfc commands
REM ============================================================
REM NOTE: If you move this project folder, update the path below!
REM このプロジェクトを移動したら、下のパスを更新してください！
REM ============================================================
set CLI_PATH=../../cli/cli.js
REM ============================================================

node "%~dp0%CLI_PATH%" %*
