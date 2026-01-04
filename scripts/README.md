# FC PICO WASM-4 開発スクリプト

## セットアップ

```bash
# 依存関係インストール（初回のみ）
uv sync
```

## スクリプト一覧

### serial_monitor.py - シリアルモニタ

TUI ベースのシリアルモニタ。自動再接続対応。

```bash
uv run python scripts/serial_monitor.py
```

**画面構成:**
```
┌─────────────────────────────────┐
│ [出力エリア]                     │
│ Hello from Pico!                 │
│ > test command    ← 送信済み(黄) │
├─────────────────────────────────┤
│ Connected: /dev/tty.usbmodem*    │ ← ステータス(緑)
│ > _                              │ ← 入力欄(シアン)
└─────────────────────────────────┘
```

**操作方法:**
| キー | 動作 |
|------|------|
| Enter | コマンド送信 |
| ↑/↓ | ログをスクロール |
| PageUp/PageDown | 高速スクロール |
| ←/→ | カーソル移動 |
| Home/End | 行頭/行末に移動 |
| Backspace | 文字削除 |
| ESC / Ctrl+C | 終了 |

**特徴:**
- 自動再接続（アップロード後に自動で再接続）
- `upload.py` と連携（SIGUSR1 で一時切断）
- Windows / Mac / Linux 対応
- 最大 1000 行のログ保持

---

### upload.py - アップロード

シリアルモニタを自動切断してコンパイル＆アップロード。

```bash
uv run python scripts/upload.py
```

**設定:**
- CPU Speed: 276 MHz (Overclock)
- Optimize: -O2

---

### switch_game.py - ゲーム切り替え

事前変換済み C ファイルから cart.c を更新。WASM から変換も可能。

```bash
uv run python scripts/switch_game.py snake      # snake に切り替え
uv run python scripts/switch_game.py 2048       # 2048 に切り替え
uv run python scripts/switch_game.py --list     # ゲーム一覧表示
uv run python scripts/switch_game.py --wasm snake  # WASM から変換（wasm2c 必要）
```

---

### game_selector.py - GUI ゲーム選択

事前変換済みの C ファイルから GUI でゲームを選択。

```bash
uv run python scripts/game_selector.py
```

---

## 推奨ワークフロー

```bash
# ターミナル1: シリアルモニタ（起動しっぱなし）
uv run python scripts/serial_monitor.py

# ターミナル2: 開発作業
uv run python scripts/switch_game.py snake   # ゲーム切り替え
uv run python scripts/upload.py              # アップロード
```

シリアルモニタは自動再接続するので、アップロードのたびに再起動する必要はありません。
