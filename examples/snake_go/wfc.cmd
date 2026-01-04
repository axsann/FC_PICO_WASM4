@echo off
REM ============================================================
REM wfc - FC PICO WASM-4 CLI wrapper
REM ============================================================
REM Project: Go (TinyGo) (256x240)
REM ============================================================
REM Commands:

REM   make          - Build the game
REM   make upload   - Build and upload to FC PICO
REM   make clean    - Clean build artifacts
REM   ./wfc watch  - Watch for changes and auto-rebuild
REM   wfc --help - Show all wfc commands
REM ============================================================
REM NOTE: If you move this project folder, update the path below!
REM このプロジェクトを移動したら、下のパスを更新してください！
REM ============================================================
set CLI_PATH=../../cli/cli.js
REM ============================================================

node "%~dp0%CLI_PATH%" %*
