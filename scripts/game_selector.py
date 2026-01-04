#!/usr/bin/env python3
"""
WASM-4 Game Selector for FC PICO
ゲームをクリックして cart.c/cart.h を切り替えるGUIツール
"""

import os
import sys
import shutil
import subprocess
import time
import webbrowser
import tkinter as tk
from tkinter import ttk, messagebox
from pathlib import Path
import threading

try:
    from PIL import Image, ImageTk
except ImportError:
    print("Pillow is required. Install with: pip3 install Pillow")
    sys.exit(1)

# Paths
SCRIPT_DIR = Path(__file__).parent.parent.resolve()
CARTS_DIR = SCRIPT_DIR / "wasm4_carts_c"
FC_PICO_DIR = SCRIPT_DIR / "fc_pico_wasm4"

# Grid settings
COLS = 6
THUMB_SIZE = 160
PADDING = 8

def has_arduino_cli():
    """Check if arduino-cli is available"""
    try:
        subprocess.run(["arduino-cli", "version"], capture_output=True, check=True)
        return True
    except (subprocess.CalledProcessError, FileNotFoundError):
        return False


class GameSelector:
    def __init__(self, root):
        self.root = root
        self.root.title("FC PICO WASM-4 Game Selector")
        self.root.configure(bg="#1a1a2e")

        # Find all games
        self.games = self.find_games()

        # Current game label
        self.current_frame = tk.Frame(root, bg="#1a1a2e")
        self.current_frame.pack(fill=tk.X, padx=10, pady=5)

        self.current_label = tk.Label(
            self.current_frame,
            text=f"Current: {self.get_current_game()}",
            font=("Helvetica", 14, "bold"),
            fg="#00ff88",
            bg="#1a1a2e"
        )
        self.current_label.pack(side=tk.LEFT)

        # Search box
        self.search_var = tk.StringVar()
        self.search_var.trace_add("write", self.filter_games)

        search_frame = tk.Frame(root, bg="#1a1a2e")
        search_frame.pack(fill=tk.X, padx=10, pady=5)

        tk.Label(
            search_frame, text="Search:",
            fg="white", bg="#1a1a2e"
        ).pack(side=tk.LEFT)

        self.search_entry = tk.Entry(
            search_frame,
            textvariable=self.search_var,
            width=30,
            bg="#2d2d44",
            fg="white",
            insertbackground="white"
        )
        self.search_entry.pack(side=tk.LEFT, padx=5)

        tk.Label(
            search_frame,
            text=f"({len(self.games)} games)",
            fg="#888",
            bg="#1a1a2e"
        ).pack(side=tk.LEFT, padx=10)

        # Scrollable canvas for game grid
        self.canvas_frame = tk.Frame(root, bg="#1a1a2e")
        self.canvas_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=5)

        self.canvas = tk.Canvas(
            self.canvas_frame,
            bg="#1a1a2e",
            highlightthickness=0
        )
        self.scrollbar = ttk.Scrollbar(
            self.canvas_frame,
            orient=tk.VERTICAL,
            command=self.canvas.yview
        )

        self.canvas.configure(yscrollcommand=self.scrollbar.set)

        self.scrollbar.pack(side=tk.RIGHT, fill=tk.Y)
        self.canvas.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)

        self.game_frame = tk.Frame(self.canvas, bg="#1a1a2e")
        self.canvas_window = self.canvas.create_window(
            (0, 0),
            window=self.game_frame,
            anchor=tk.NW
        )

        # Load images and create buttons
        self.images = {}
        self.buttons = {}
        self._scroll_update_pending = False
        self._last_scroll_time = 0
        self.load_games(self.games)

        # Bind events
        self.game_frame.bind("<Configure>", self.on_frame_configure)
        self.canvas.bind("<Configure>", self.on_canvas_configure)

        # Bind mousewheel to canvas only (not bind_all)
        self.canvas.bind("<MouseWheel>", self.on_mousewheel)
        self.canvas.bind("<Button-4>", self.on_mousewheel)
        self.canvas.bind("<Button-5>", self.on_mousewheel)
        # Also bind to the frame inside canvas
        self.game_frame.bind("<MouseWheel>", self.on_mousewheel)
        self.game_frame.bind("<Button-4>", self.on_mousewheel)
        self.game_frame.bind("<Button-5>", self.on_mousewheel)

    def find_games(self):
        """Find all games with .c, .h, and .png files"""
        games = []
        if not CARTS_DIR.exists():
            return games

        for c_file in sorted(CARTS_DIR.glob("*.c")):
            name = c_file.stem
            h_file = CARTS_DIR / f"{name}.h"
            png_file = CARTS_DIR / f"{name}.png"
            md_file = CARTS_DIR / f"{name}.md"

            if h_file.exists() and png_file.exists():
                # Parse title and author from md file
                title = ""
                author = ""
                if md_file.exists():
                    try:
                        content = md_file.read_text()
                        for line in content.split("\n"):
                            if line.startswith("author:"):
                                author = line.split(":", 1)[1].strip()
                            elif line.startswith("# ") and not title:
                                title = line[2:].strip()
                    except:
                        pass

                games.append({
                    "name": name,
                    "title": title if title else name,
                    "c_file": c_file,
                    "h_file": h_file,
                    "png_file": png_file,
                    "author": author
                })

        return games

    def get_current_game(self):
        """Get current game title from cart.c"""
        cart_c = FC_PICO_DIR / "cart.c"
        if not cart_c.exists():
            return "(none)"

        # Look for WASM4_GAME marker in cart.c
        try:
            first_line = cart_c.read_text().split('\n')[0]
            if first_line.startswith('/* WASM4_GAME:') and first_line.endswith('*/'):
                game_name = first_line[14:-2].strip()
                # Find title from games list
                for game in self.games:
                    if game["name"] == game_name:
                        return game["title"]
                return game_name
        except:
            pass

        return "(unknown)"

    def load_games(self, games):
        """Load game thumbnails and create buttons"""
        # Clear existing buttons
        for widget in self.game_frame.winfo_children():
            widget.destroy()
        self.buttons.clear()

        for i, game in enumerate(games):
            row = i // COLS
            col = i % COLS

            frame = tk.Frame(
                self.game_frame,
                bg="#2d2d44",
                padx=3,
                pady=3
            )
            frame.grid(row=row, column=col, padx=PADDING, pady=PADDING)

            # Load and resize image
            try:
                img = Image.open(game["png_file"])
                img = img.resize((THUMB_SIZE, THUMB_SIZE), Image.Resampling.LANCZOS)
                photo = ImageTk.PhotoImage(img)
                self.images[game["name"]] = photo
            except Exception as e:
                print(f"Error loading {game['png_file']}: {e}")
                continue

            # Image button
            btn = tk.Button(
                frame,
                image=photo,
                command=lambda g=game: self.select_game(g),
                borderwidth=0,
                highlightthickness=0,
                bg="#2d2d44",
                activebackground="#4a4a6a"
            )
            btn.pack()

            # Game title label
            title_text = game["title"]
            if len(title_text) > 22:
                title_text = title_text[:20] + "..."
            title_label = tk.Label(
                frame,
                text=title_text,
                font=("Helvetica", 11, "bold"),
                fg="white",
                bg="#2d2d44",
                width=22
            )
            title_label.pack()

            # Author and link row
            author_text = game["author"] if game["author"] else ""
            max_author_len = 24
            if len(author_text) > max_author_len:
                author_text = author_text[:max_author_len - 1] + "…"

            info_frame = tk.Frame(frame, bg="#2d2d44")
            info_frame.pack(fill=tk.X)

            author_label = tk.Label(
                info_frame,
                text=author_text if author_text else " ",
                font=("Helvetica", 9),
                fg="#aaaaaa",
                bg="#2d2d44",
                anchor="w"
            )
            author_label.pack(side=tk.LEFT, padx=(4, 0), expand=True, fill=tk.X)

            # WASM4 official page link button (external link icon)
            link_btn = tk.Label(
                info_frame,
                text="🌐",
                font=("Helvetica", 10),
                fg="#6699cc",
                bg="#3d3d54",
                cursor="hand2",
                padx=4,
                pady=0
            )
            link_btn.pack(side=tk.RIGHT, padx=(0, 8))
            link_btn.bind("<Button-1>", lambda e, g=game: self.open_wasm4_page(g))

            self.buttons[game["name"]] = (frame, btn)

            # Bind hover and scroll events
            widgets = [frame, btn, title_label, info_frame, author_label, link_btn]
            for widget in widgets:
                widget.bind("<Enter>", lambda e, g=game: self.on_hover(g, True))
                widget.bind("<Leave>", lambda e, g=game: self.on_hover(g, False))
                widget.bind("<MouseWheel>", self.on_mousewheel)
                widget.bind("<Button-4>", self.on_mousewheel)
                widget.bind("<Button-5>", self.on_mousewheel)

    def on_hover(self, game, entering):
        """Handle hover effect"""
        if game["name"] in self.buttons:
            frame, btn = self.buttons[game["name"]]
            hover_bg = "#4a4a6a" if entering else "#2d2d44"
            link_bg = "#5a5a7a" if entering else "#3d3d54"
            cursor = "pointinghand" if entering else ""

            frame.configure(bg=hover_bg, cursor=cursor)
            btn.configure(bg=hover_bg, cursor=cursor)
            for child in frame.winfo_children():
                if isinstance(child, tk.Label):
                    child.configure(bg=hover_bg, cursor=cursor)
                elif isinstance(child, tk.Frame):
                    child.configure(bg=hover_bg)
                    for subchild in child.winfo_children():
                        if isinstance(subchild, tk.Label):
                            # Link button has different background
                            if subchild.cget("text") == "🌐":
                                subchild.configure(bg=link_bg)
                            else:
                                subchild.configure(bg=hover_bg, cursor=cursor)

    def open_wasm4_page(self, game):
        """Open WASM4 official page in browser"""
        url = f"https://wasm4.org/play/{game['name']}"
        webbrowser.open(url)

    def select_game(self, game):
        """Copy game files using switch_game.py"""
        try:
            # Call switch_game.py to copy files
            switch_script = SCRIPT_DIR / "scripts" / "switch_game.py"
            result = subprocess.run(
                [sys.executable, str(switch_script), game["name"]],
                capture_output=True,
                text=True,
                cwd=str(SCRIPT_DIR)
            )

            if result.returncode != 0:
                raise Exception(result.stderr or result.stdout or "Unknown error")

            self.current_label.config(text=f"Current: {game['title']}")

            # Show dialog with upload option if arduino-cli is available
            if has_arduino_cli():
                self.show_upload_dialog(game)
            else:
                author_info = f"\nby {game['author']}" if game['author'] else ""
                messagebox.showinfo(
                    "Game Selected",
                    f"Selected: {game['title']}{author_info}\n\n"
                    f"Copied to fc_pico_wasm4/cart.c\n"
                    f"Now rebuild and upload in Arduino IDE."
                )
        except Exception as e:
            messagebox.showerror("Error", f"Failed to copy files:\n{e}")

    def show_upload_dialog(self, game):
        """Show dialog with upload option"""
        dialog = tk.Toplevel(self.root)
        dialog.title("Game Selected")
        dialog.configure(bg="#1a1a2e")
        dialog.geometry("400x200")
        dialog.transient(self.root)
        dialog.grab_set()

        # Center dialog
        dialog.update_idletasks()
        x = self.root.winfo_x() + (self.root.winfo_width() - 400) // 2
        y = self.root.winfo_y() + (self.root.winfo_height() - 200) // 2
        dialog.geometry(f"+{x}+{y}")

        author_info = f" by {game['author']}" if game['author'] else ""
        tk.Label(
            dialog,
            text=f"✓ {game['title']}{author_info}",
            font=("Helvetica", 14, "bold"),
            fg="#00ff88",
            bg="#1a1a2e"
        ).pack(pady=(20, 10))

        tk.Label(
            dialog,
            text="Copied to fc_pico_wasm4/cart.c",
            fg="white",
            bg="#1a1a2e"
        ).pack()

        self.upload_status = tk.Label(
            dialog,
            text="",
            fg="#ffaa00",
            bg="#1a1a2e"
        )
        self.upload_status.pack(pady=10)

        btn_frame = tk.Frame(dialog, bg="#1a1a2e")
        btn_frame.pack(pady=20)

        # Compile & Upload button (using Frame+Label for macOS compatibility)
        upload_frame = tk.Frame(btn_frame, bg="#238636", padx=3, pady=3)
        upload_frame.pack(side=tk.LEFT, padx=10)
        self.upload_btn = tk.Label(
            upload_frame,
            text="⬆ Compile & Upload",
            bg="#238636",
            fg="white",
            font=("Helvetica", 13, "bold"),
            padx=18,
            pady=10,
            cursor="hand2"
        )
        self.upload_btn.pack()
        self.upload_btn.bind("<Button-1>", lambda e: self.compile_and_upload(dialog))
        self.upload_btn.bind("<Enter>", lambda e: (self.upload_btn.config(bg="#2ea043"), upload_frame.config(bg="#2ea043")))
        self.upload_btn.bind("<Leave>", lambda e: (self.upload_btn.config(bg="#238636"), upload_frame.config(bg="#238636")))
        self._upload_frame = upload_frame

        # Close button (using Frame+Label for macOS compatibility)
        close_frame = tk.Frame(btn_frame, bg="#6e7681", padx=3, pady=3)
        close_frame.pack(side=tk.LEFT, padx=10)
        close_btn = tk.Label(
            close_frame,
            text="Close",
            bg="#6e7681",
            fg="white",
            font=("Helvetica", 13),
            padx=25,
            pady=10,
            cursor="hand2"
        )
        close_btn.pack()
        close_btn.bind("<Button-1>", lambda e: dialog.destroy())
        close_btn.bind("<Enter>", lambda e: (close_btn.config(bg="#8b949e"), close_frame.config(bg="#8b949e")))
        close_btn.bind("<Leave>", lambda e: (close_btn.config(bg="#6e7681"), close_frame.config(bg="#6e7681")))

    def compile_and_upload(self, dialog):
        """Compile and upload using upload.py"""
        if getattr(self, '_uploading', False):
            return
        self._uploading = True
        self.upload_btn.config(bg="#555555", fg="#999999", cursor="")
        self._upload_frame.config(bg="#555555")
        self.upload_btn.unbind("<Button-1>")
        self.upload_status.config(text="Compiling & Uploading...", fg="#ffaa00")
        dialog.update()

        def do_upload():
            try:
                # Call upload.py (cross-platform)
                upload_script = SCRIPT_DIR / "scripts" / "upload.py"
                result = subprocess.run(
                    [sys.executable, str(upload_script)],
                    capture_output=True,
                    text=True,
                    cwd=str(SCRIPT_DIR)
                )

                if result.returncode != 0:
                    error_output = result.stdout + result.stderr
                    print(f"Upload output:\n{error_output}")
                    if "Compile failed" in error_output:
                        self.root.after(0, lambda: self.upload_status.config(
                            text="Compile failed (see terminal)", fg="#ff4444"
                        ))
                    elif "Upload failed" in error_output or "not found" in error_output.lower():
                        self.root.after(0, lambda: self.upload_status.config(
                            text="Upload failed (see terminal)", fg="#ff4444"
                        ))
                    else:
                        self.root.after(0, lambda: self.upload_status.config(
                            text="Failed (see terminal)", fg="#ff4444"
                        ))
                    self.root.after(0, lambda: self._enable_upload_btn(dialog))
                    return

                self.root.after(0, lambda: self.upload_status.config(
                    text="✓ Upload complete!", fg="#00ff88"
                ))
                self.root.after(0, lambda: self._enable_upload_btn(dialog))

            except Exception as e:
                self.root.after(0, lambda: self.upload_status.config(
                    text=f"Error: {e}", fg="#ff4444"
                ))
                self.root.after(0, lambda: self._enable_upload_btn(dialog))

        threading.Thread(target=do_upload, daemon=True).start()

    def _enable_upload_btn(self, dialog):
        """Re-enable the upload button"""
        self._uploading = False
        self.upload_btn.config(bg="#238636", fg="white", cursor="hand2")
        self._upload_frame.config(bg="#238636")
        self.upload_btn.bind("<Button-1>", lambda e: self.compile_and_upload(dialog))

    def filter_games(self, *args):
        """Filter games by search term (searches title, author, and filename)"""
        term = self.search_var.get().lower()
        filtered = [
            g for g in self.games
            if term in g["name"].lower()
            or term in g["title"].lower()
            or term in g["author"].lower()
        ]
        self.load_games(filtered)

    def on_frame_configure(self, event):
        """Update scroll region with debounce"""
        if not self._scroll_update_pending:
            self._scroll_update_pending = True
            self.root.after(50, self._update_scroll_region)

    def _update_scroll_region(self):
        """Actually update the scroll region"""
        self._scroll_update_pending = False
        self.canvas.configure(scrollregion=self.canvas.bbox("all"))

    def on_canvas_configure(self, event):
        """Update window width"""
        self.canvas.itemconfig(self.canvas_window, width=event.width)

    def on_mousewheel(self, event):
        """Handle mousewheel scrolling"""
        now = time.time()

        # Throttle: ignore events within 30ms of last scroll
        if now - self._last_scroll_time < 0.03:
            return "break"
        self._last_scroll_time = now

        if event.num == 4:
            self.canvas.yview_scroll(-1, "units")
        elif event.num == 5:
            self.canvas.yview_scroll(1, "units")
        elif event.delta:
            self.canvas.yview_scroll(-1 if event.delta > 0 else 1, "units")
        return "break"


def main():
    if not CARTS_DIR.exists():
        print(f"Error: {CARTS_DIR} not found")
        print("Run setup_wasm4_carts.sh first to download and convert games.")
        sys.exit(1)

    root = tk.Tk()
    root.geometry("1280x900")
    root.minsize(800, 600)

    _ = GameSelector(root)

    # Focus window on startup
    root.lift()
    root.attributes("-topmost", True)
    root.after(100, lambda: root.attributes("-topmost", False))
    root.focus_force()

    root.mainloop()


if __name__ == "__main__":
    main()
