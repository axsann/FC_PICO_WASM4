#!/usr/bin/env python3
"""
Serial Monitor with Auto-Reconnect (TUI版)
Windows / Mac / Linux 対応
画面分割: 上部=出力、下部=入力

SIGUSR1 を受信するとシリアルポートを一時切断（アップロード用）
"""

import sys
import time
import glob
import threading
import signal
import curses
import subprocess
from collections import deque

try:
    import serial
    import serial.tools.list_ports
except ImportError:
    print("pyserial is required. Install with: uv sync")
    sys.exit(1)

BAUD_RATE = 115200
RECONNECT_INTERVAL = 1.0
MAX_LINES = 1000  # 保持する最大行数

# グローバル参照（シグナルハンドラ用）
_monitor_instance = None

class SerialMonitor:
    def __init__(self):
        self.serial_port = None
        self.running = True
        self.disconnect_requested = False  # 切断リクエストフラグ
        self.lines = deque(maxlen=MAX_LINES)
        self.lines.append("[Serial Monitor - Ctrl+C to exit, Ctrl+L clear, Ctrl+A copy all]")
        self.input_buffer = ""
        self.cursor_pos = 0
        self.scroll_offset = 0
        self.lock = threading.Lock()
        self.status = "Waiting for Pico..."
        self.flash_message = None
        self.flash_time = 0

    def request_disconnect(self):
        """切断をリクエスト（SIGUSR1 ハンドラから呼ばれる）"""
        self.disconnect_requested = True
        self.add_line("[Disconnect requested for upload]")

    def find_pico_port(self):
        """Pico のシリアルポートを検出"""
        ports = serial.tools.list_ports.comports()
        for port in ports:
            if port.vid == 0x2E8A:
                return port.device

        if sys.platform == "darwin":
            matches = glob.glob("/dev/tty.usbmodem*")
            if matches:
                return matches[0]
        elif sys.platform == "linux":
            matches = glob.glob("/dev/ttyACM*")
            if matches:
                return matches[0]
        return None

    def add_line(self, text):
        """出力に行を追加"""
        with self.lock:
            # 改行で分割して追加
            for line in text.split('\n'):
                if line:
                    self.lines.append(line)

    def serial_thread(self):
        """シリアル通信スレッド"""
        buffer = ""
        while self.running:
            try:
                # 切断リクエストをチェック
                if self.disconnect_requested:
                    if self.serial_port and self.serial_port.is_open:
                        self.serial_port.close()
                        self.serial_port = None
                        self.add_line("[Disconnected for upload]")
                        self.status = "Waiting for upload..."
                    self.disconnect_requested = False

                    # ポートが消えるのを待つ（アップロード開始）
                    self.add_line("[Waiting for upload to start...]")
                    for _ in range(30):  # 最大15秒待つ
                        if not self.find_pico_port():
                            break
                        time.sleep(0.5)

                    # ポートが再度現れるのを待つ（アップロード完了）
                    self.status = "Uploading..."
                    self.add_line("[Waiting for upload to complete...]")
                    for _ in range(120):  # 最大60秒待つ
                        if self.find_pico_port():
                            self.add_line("[Upload complete, reconnecting...]")
                            break
                        time.sleep(0.5)
                    continue

                if self.serial_port is None:
                    port = self.find_pico_port()
                    if port:
                        try:
                            self.serial_port = serial.Serial(port, BAUD_RATE, timeout=0.1)
                            self.status = f"Connected: {port}"
                            self.add_line(f"[Connected to {port}]")
                        except serial.SerialException as e:
                            self.status = f"Error: {e}"
                            time.sleep(RECONNECT_INTERVAL)
                    else:
                        self.status = "Waiting for Pico..."
                        time.sleep(RECONNECT_INTERVAL)
                else:
                    try:
                        if self.serial_port.in_waiting:
                            data = self.serial_port.read(self.serial_port.in_waiting)
                            text = data.decode('utf-8', errors='replace')
                            buffer += text
                            # 改行があれば行として追加
                            while '\n' in buffer:
                                line, buffer = buffer.split('\n', 1)
                                line = line.rstrip('\r')
                                if line:
                                    self.add_line(line)
                        else:
                            time.sleep(0.01)
                    except (serial.SerialException, OSError):
                        self.add_line("[Disconnected]")
                        self.status = "Disconnected"
                        self.serial_port.close()
                        self.serial_port = None
            except Exception as e:
                self.add_line(f"[Error: {e}]")
                time.sleep(0.5)

    def send_command(self, cmd):
        """コマンドを送信"""
        if self.serial_port and self.serial_port.is_open:
            try:
                self.serial_port.write((cmd + '\n').encode('utf-8'))
                self.add_line(f"> {cmd}")
                return True
            except Exception as e:
                self.add_line(f"[Send error: {e}]")
                return False
        else:
            self.add_line("[Not connected]")
            return False

    def clear_output(self):
        """出力をクリア"""
        with self.lock:
            self.lines.clear()
            self.lines.append("[Cleared - Ctrl+C to exit, Ctrl+L clear, Ctrl+A copy all]")
            self.scroll_offset = 0
        self.show_flash("Cleared")

    def copy_all_to_clipboard(self):
        """すべての出力をクリップボードにコピー"""
        with self.lock:
            text = '\n'.join(self.lines)

        try:
            if sys.platform == "darwin":
                # macOS
                proc = subprocess.Popen(['pbcopy'], stdin=subprocess.PIPE)
                proc.communicate(text.encode('utf-8'))
                self.show_flash(f"Copied {len(self.lines)} lines")
            elif sys.platform == "win32":
                # Windows
                proc = subprocess.Popen(['clip'], stdin=subprocess.PIPE)
                proc.communicate(text.encode('utf-8'))
                self.show_flash(f"Copied {len(self.lines)} lines")
            else:
                # Linux (xclip or xsel)
                try:
                    proc = subprocess.Popen(['xclip', '-selection', 'clipboard'],
                                          stdin=subprocess.PIPE)
                    proc.communicate(text.encode('utf-8'))
                    self.show_flash(f"Copied {len(self.lines)} lines")
                except FileNotFoundError:
                    try:
                        proc = subprocess.Popen(['xsel', '--clipboard', '--input'],
                                              stdin=subprocess.PIPE)
                        proc.communicate(text.encode('utf-8'))
                        self.show_flash(f"Copied {len(self.lines)} lines")
                    except FileNotFoundError:
                        self.show_flash("No clipboard tool (install xclip)")
        except Exception as e:
            self.show_flash(f"Copy failed: {e}")

    def show_flash(self, message):
        """一時的なフラッシュメッセージを表示"""
        self.flash_message = message
        self.flash_time = time.time()

    def run(self, stdscr):
        """メインループ"""
        curses.curs_set(1)
        stdscr.nodelay(True)
        curses.use_default_colors()

        # カラー設定
        curses.init_pair(1, curses.COLOR_GREEN, -1)   # ステータス
        curses.init_pair(2, curses.COLOR_CYAN, -1)    # 入力プロンプト
        curses.init_pair(3, curses.COLOR_YELLOW, -1)  # 送信済みコマンド

        # シリアルスレッド開始
        serial_th = threading.Thread(target=self.serial_thread, daemon=True)
        serial_th.start()

        while self.running:
            try:
                height, width = stdscr.getmaxyx()
                output_height = height - 3  # ステータス行 + 入力行 + 区切り線

                stdscr.clear()

                # 出力エリア
                with self.lock:
                    lines_list = list(self.lines)

                visible_lines = lines_list[-(output_height + self.scroll_offset):]
                if self.scroll_offset > 0:
                    visible_lines = visible_lines[:output_height]
                else:
                    visible_lines = visible_lines[-output_height:]

                for i, line in enumerate(visible_lines):
                    if i < output_height:
                        try:
                            # 送信済みコマンドは色を変える
                            if line.startswith("> "):
                                stdscr.addnstr(i, 0, line[:width-1], width-1, curses.color_pair(3))
                            else:
                                stdscr.addnstr(i, 0, line[:width-1], width-1)
                        except curses.error:
                            pass

                # 区切り線
                separator_y = height - 3
                try:
                    stdscr.addnstr(separator_y, 0, "─" * (width - 1), width - 1)
                except curses.error:
                    pass

                # ステータス行
                status_y = height - 2
                try:
                    # フラッシュメッセージがあれば表示（2秒間）
                    if self.flash_message and time.time() - self.flash_time < 2.0:
                        status_text = f" [{self.flash_message}] "
                        stdscr.addnstr(status_y, 0, status_text[:width-1], width-1,
                                      curses.color_pair(3) | curses.A_BOLD)
                    else:
                        self.flash_message = None
                        status_text = f" {self.status} "
                        stdscr.addnstr(status_y, 0, status_text[:width-1], width-1, curses.color_pair(1))
                except curses.error:
                    pass

                # 入力行
                input_y = height - 1
                prompt = "> "
                try:
                    stdscr.addstr(input_y, 0, prompt, curses.color_pair(2))
                    visible_input = self.input_buffer[-(width - len(prompt) - 2):]
                    stdscr.addstr(input_y, len(prompt), visible_input)
                    # カーソル位置
                    cursor_x = len(prompt) + min(self.cursor_pos, len(visible_input))
                    stdscr.move(input_y, cursor_x)
                except curses.error:
                    pass

                stdscr.refresh()

                # キー入力処理
                try:
                    key = stdscr.getch()
                    if key == -1:
                        time.sleep(0.01)
                    elif key == 27:  # ESC
                        self.running = False
                    elif key == 12:  # Ctrl+L (clear)
                        self.clear_output()
                    elif key == 1:  # Ctrl+A (copy all)
                        self.copy_all_to_clipboard()
                    elif key == curses.KEY_ENTER or key == 10 or key == 13:
                        if self.input_buffer:
                            self.send_command(self.input_buffer)
                            self.input_buffer = ""
                            self.cursor_pos = 0
                    elif key == curses.KEY_BACKSPACE or key == 127 or key == 8:
                        if self.cursor_pos > 0:
                            self.input_buffer = (
                                self.input_buffer[:self.cursor_pos-1] +
                                self.input_buffer[self.cursor_pos:]
                            )
                            self.cursor_pos -= 1
                    elif key == curses.KEY_DC:  # Delete
                        if self.cursor_pos < len(self.input_buffer):
                            self.input_buffer = (
                                self.input_buffer[:self.cursor_pos] +
                                self.input_buffer[self.cursor_pos+1:]
                            )
                    elif key == curses.KEY_LEFT:
                        if self.cursor_pos > 0:
                            self.cursor_pos -= 1
                    elif key == curses.KEY_RIGHT:
                        if self.cursor_pos < len(self.input_buffer):
                            self.cursor_pos += 1
                    elif key == curses.KEY_HOME:
                        self.cursor_pos = 0
                    elif key == curses.KEY_END:
                        self.cursor_pos = len(self.input_buffer)
                    elif key == curses.KEY_UP:  # スクロールアップ
                        max_scroll = max(0, len(lines_list) - output_height)
                        self.scroll_offset = min(self.scroll_offset + 1, max_scroll)
                    elif key == curses.KEY_DOWN:  # スクロールダウン
                        self.scroll_offset = max(0, self.scroll_offset - 1)
                    elif key == curses.KEY_PPAGE:  # Page Up
                        max_scroll = max(0, len(lines_list) - output_height)
                        self.scroll_offset = min(self.scroll_offset + output_height, max_scroll)
                    elif key == curses.KEY_NPAGE:  # Page Down
                        self.scroll_offset = max(0, self.scroll_offset - output_height)
                    elif 32 <= key <= 126:  # 通常の文字
                        self.input_buffer = (
                            self.input_buffer[:self.cursor_pos] +
                            chr(key) +
                            self.input_buffer[self.cursor_pos:]
                        )
                        self.cursor_pos += 1
                        self.scroll_offset = 0  # 入力時は最新に戻る
                except curses.error:
                    pass

            except KeyboardInterrupt:
                self.running = False

        # クリーンアップ
        if self.serial_port:
            self.serial_port.close()

def main():
    global _monitor_instance

    monitor = SerialMonitor()
    _monitor_instance = monitor

    # SIGUSR1 で一時切断（Unix のみ）
    if sys.platform != "win32":
        def sigusr1_handler(signum, frame):
            if _monitor_instance:
                _monitor_instance.request_disconnect()
        signal.signal(signal.SIGUSR1, sigusr1_handler)

    try:
        curses.wrapper(monitor.run)
    except KeyboardInterrupt:
        pass
    print("Serial monitor closed.")

if __name__ == "__main__":
    main()
