#!/usr/bin/env python3
"""
upload.py - Cross-platform compile and upload script for FC PICO WASM-4
"""

import os
import sys
import glob
import signal
import subprocess
import time
from pathlib import Path

# Paths
SCRIPT_DIR = Path(__file__).parent.parent.resolve()
SKETCH_DIR = SCRIPT_DIR / "fc_pico_wasm4"
FQBN = "rp2040:rp2040:rpipico2:flash=4194304_524288,freq=276,opt=Optimize2"


def find_port():
    """Find Pico serial port (cross-platform)"""
    if sys.platform == "win32":
        # Windows: Use arduino-cli to detect
        try:
            result = subprocess.run(
                ["arduino-cli", "board", "list", "--format", "json"],
                capture_output=True,
                text=True,
                check=True
            )
            import json
            boards = json.loads(result.stdout)
            for board in boards:
                port = board.get("port", {}).get("address", "")
                if port.startswith("COM"):
                    return port
        except (subprocess.CalledProcessError, FileNotFoundError, json.JSONDecodeError):
            pass
        # Fallback: check common COM ports
        for i in range(1, 20):
            port = f"COM{i}"
            try:
                import serial
                s = serial.Serial(port)
                s.close()
                return port
            except:
                pass
    else:
        # macOS/Linux
        patterns = [
            "/dev/tty.usbmodem*",  # macOS
            "/dev/ttyACM*",        # Linux
            "/dev/ttyUSB*",        # Linux (some boards)
        ]
        for pattern in patterns:
            ports = glob.glob(pattern)
            if ports:
                return sorted(ports)[0]
    return None


def disconnect_serial_monitor():
    """Disconnect serial_monitor.py temporarily"""
    if sys.platform == "win32":
        # Windows: Use taskkill or signal file
        # serial_monitor.py should check for a disconnect flag file
        flag_file = SCRIPT_DIR / "scripts" / ".serial_disconnect"
        flag_file.write_text("disconnect")
        time.sleep(1)
        return True
    else:
        # macOS/Linux: Send SIGUSR1
        try:
            result = subprocess.run(
                ["pkill", "-USR1", "-f", "serial_monitor.py"],
                capture_output=True
            )
            if result.returncode == 0:
                print("Disconnecting serial monitor...")
                time.sleep(1)
                return True
        except FileNotFoundError:
            pass
    return False


def release_serial_port(port):
    """Release serial port if in use by other processes"""
    if sys.platform == "win32":
        # Windows: Not much we can do, rely on disconnect flag
        return

    # macOS/Linux: Use lsof to find and kill processes
    try:
        result = subprocess.run(
            ["lsof", "-t", port],
            capture_output=True,
            text=True
        )
        pids = result.stdout.strip().split("\n")
        pids = [p for p in pids if p]
        if pids:
            print("Releasing serial port...")
            for pid in pids:
                try:
                    os.kill(int(pid), signal.SIGTERM)
                except (ValueError, ProcessLookupError):
                    pass
            time.sleep(0.5)
    except FileNotFoundError:
        pass


def compile_sketch():
    """Compile the sketch using arduino-cli"""
    print()
    print("=== Compiling (276MHz, -O2) ===")

    result = subprocess.run(
        ["arduino-cli", "compile", "-b", FQBN, str(SKETCH_DIR)],
        cwd=str(SCRIPT_DIR)
    )

    return result.returncode == 0


def upload_sketch(port):
    """Upload the sketch using arduino-cli"""
    print()
    print("=== Uploading ===")

    result = subprocess.run(
        ["arduino-cli", "upload", "-p", port, "-b", FQBN, str(SKETCH_DIR)],
        cwd=str(SCRIPT_DIR)
    )

    return result.returncode == 0


def cleanup_disconnect_flag():
    """Remove disconnect flag file if exists"""
    flag_file = SCRIPT_DIR / "scripts" / ".serial_disconnect"
    if flag_file.exists():
        flag_file.unlink()


def main():
    # Find port
    port = find_port()

    if not port:
        print("Error: Pico not found. Connect the device or hold BOOTSEL and reconnect.")
        return 1

    print(f"Found Pico at: {port}")

    # Compile first (before disconnecting serial)
    if not compile_sketch():
        print("Compile failed!")
        return 1

    # Disconnect serial monitor
    disconnect_serial_monitor()

    # Release port if in use
    release_serial_port(port)

    # Upload
    if not upload_sketch(port):
        print("Upload failed!")
        cleanup_disconnect_flag()
        return 1

    cleanup_disconnect_flag()

    print()
    print("=== Upload complete! ===")
    return 0


if __name__ == "__main__":
    sys.exit(main())
