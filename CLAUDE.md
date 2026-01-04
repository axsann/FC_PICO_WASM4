# CLAUDE.md

FC PICO WASM-4 プロジェクトの開発ガイドラインです。

## プロジェクト概要

FC PICO 上で動作する WASM-4 ランタイムです。Raspberry Pi Pico 2 をファミコンのカートリッジスロットに接続し、ファミコンの PPU を利用して WASM-4 ゲームを表示します。

## ビルド・実行

```bash
# Arduino IDE を使用
# 1. fc_pico_wasm4/fc_pico_wasm4.ino を開く
# 2. ボード設定: Raspberry Pi Pico 2
# 3. CPU Speed: 276 MHz, Optimize: -O2 を推奨
# 4. Upload ボタン (→) または Sketch → Upload
# 5. FC PICO をファミコンに挿入して電源 ON
```

**推奨ビルド設定:**
- Flash Size: 4MB (Sketch: 3584KB, FS: 512KB) - セーブデータ用
- CPU Speed: 276 MHz (Overclock)
- Optimize: **-O2** (バランス型)

**-O3/-Ofast は使用しないでください:**
- `-O3`: strict aliasing 最適化により一部ゲームで色がおかしくなる
  - 原因: `uint8_t[]` → `W4Memory*` キャストが未定義動作
  - コンパイラがパレット読み込みをレジスタにキャッシュし、変更が反映されない
- `-Ofast`: 上記 + `-ffast-math` による浮動小数点演算の問題

## セットアップ

```bash
# uv で Python 依存関係をインストール（初回のみ）
uv sync
```

## オリジナルゲーム開発 (wfc)

`workspace/` から `wfc` コマンドでプロジェクトを作成できます。

```bash
cd workspace
./wfc new mygame --c      # C
./wfc new mygame --as     # AssemblyScript
./wfc new mygame --as-3d  # AssemblyScript + 3D API
./wfc new mygame --rust   # Rust
./wfc new mygame --go     # Go (TinyGo)
./wfc new mygame --zig    # Zig

cd mygame
make                       # ビルド
make watch                 # ホットリロード開発
make upload                # FC PICO に転送
```

詳細は [cli/README.md](cli/README.md) を参照。

## ゲーム切り替え

```bash
# switch_game.py スクリプトを使用（事前変換済み C ファイルから選択）
uv run python scripts/switch_game.py snake      # snake に切り替え
uv run python scripts/switch_game.py 2048       # 2048 に切り替え
uv run python scripts/switch_game.py --list     # ゲーム一覧表示
uv run python scripts/switch_game.py --wasm snake  # WASM から変換（wasm2c 必要）

# game_selector.py を使用（GUI で選択）
uv run python scripts/game_selector.py
```

## アップロード・シリアルモニタ

```bash
# ターミナル1: シリアルモニタ（自動再接続対応、起動しっぱなし）
uv run python scripts/serial_monitor.py

# ターミナル2: アップロード（シリアル自動切断 + コンパイル + アップロード）
uv run python scripts/upload.py
```

## ファイル構成

```
fc_pico_wasm4/
├── fc_pico_wasm4.ino        # メインスケッチ
├── ap_wasm4.cpp/h          # WASM-4 画面ハンドラ、パレット変換
├── wasm4_runtime.cpp       # WASM-4 ランタイム初期化
├── wasm4_glue.cpp/h        # wasm2c と WASM-4 API の接続
├── wasm4_framebuffer.cpp   # 描画 API (blit, rect, line, text 等)
├── wasm4_draw3d.cpp/h      # 3D 描画 API
├── wasm4_save.cpp/h        # セーブ機能 (diskr/diskw)
├── wasm4_env.h             # WASM-4 メモリレイアウト (W4Memory 構造体)
├── wasm4_config.h          # 設定フラグ
├── cart.c/h                # wasm2c 生成コード（ゲーム本体）
├── wasm-rt.h               # wasm2c ランタイムヘッダ
├── wasm-rt-impl.c          # wasm2c ランタイム実装
├── rp_system.*             # FC 通信（PIO/DMA）、パレット/属性管理
├── ap_main.*               # アプリケーション状態管理
└── Canvas.*                # 描画キャンバス (256x240)

cli/                        # wfc CLI ツール
workspace/                  # ゲーム開発用ディレクトリ（推奨）
examples/                   # 各言語のサンプルゲーム
wasm4_carts_c/              # 事前変換済み C ファイル (.c/.h/.png) 137本
pyproject.toml              # Python 依存関係 (uv sync で管理)
scripts/
├── switch_game.py          # ゲーム切り替えスクリプト
├── game_selector.py        # GUI ゲーム選択
├── upload.py               # シリアル自動切断 + コンパイル + アップロード
└── serial_monitor.py       # シリアルモニタ (自動再接続)
```

## 画面モード

| モード | 解像度 | フレームバッファ | 配置 |
|--------|--------|-----------------|------|
| 標準 WASM-4 | 160x160 | 6400 bytes (2bpp) | 中央 (X=48, Y=40) |
| Famicom | 256x240 | 15360 bytes (2bpp) | 全画面 |

**Famicom モードの有効化:**
ゲームが `getFamicomMode()` を export して `true` を返すと自動的に 256x240 モードになります。

## コントローラマッピング

```cpp
// FC → WASM-4
KEY_A      → W4_BUTTON_1      (X)
KEY_B      → W4_BUTTON_2      (Z)
KEY_START  → W4_BUTTON_START  (FC PICO 拡張)
KEY_SELECT → W4_BUTTON_SELECT (FC PICO 拡張)
KEY_UP     → W4_BUTTON_UP
KEY_DOWN   → W4_BUTTON_DOWN
KEY_LEFT   → W4_BUTTON_LEFT
KEY_RIGHT  → W4_BUTTON_RIGHT
```

**ボタンビット割り当て:**
| ビット | 値 | ボタン |
|--------|-----|--------|
| 0 | 1 | BUTTON_1 (A) |
| 1 | 2 | BUTTON_2 (B) |
| 2 | 4 | BUTTON_START (FC PICO 拡張) |
| 3 | 8 | BUTTON_SELECT (FC PICO 拡張) |
| 4 | 16 | BUTTON_LEFT |
| 5 | 32 | BUTTON_RIGHT |
| 6 | 64 | BUTTON_UP |
| 7 | 128 | BUTTON_DOWN |

## wasm2c API 実装

`wasm4_glue.cpp` で以下の env.* 関数を実装：

| 関数 | 状態 |
|------|------|
| blit, blitSub | 実装済み |
| line, hline, vline | 実装済み |
| rect, oval | 実装済み |
| text, textUtf8, textUtf16 | 実装済み |
| tone | 実装済み (4チャンネル、ADSR対応) |
| diskr, diskw | 実装済み (LittleFS) |
| trace, tracef, traceUtf8, traceUtf16 | 実装済み |

## 3D 描画 API

FC PICO 拡張として ArduinoGL を WASM-4 から呼び出せます。
詳細は [docs/3D-API.md](docs/3D-API.md) を参照。

## デバッグ

```cpp
Serial.begin(115200);
Serial.printf("Debug: %d\n", value);

// パレットデバッグモード（FC パレット全色表示）
// ap_wasm4.cpp で有効化:
#define PALETTE_DEBUG_MODE 1
```

## Arduino IDE キャッシュクリア

ビルドが正しく反映されない場合、キャッシュを削除：

```bash
# macOS
rm -rf ~/Library/Caches/arduino/sketches/
rm -rf ~/Library/Caches/arduino/cores/

# その後 Arduino IDE を再起動
```

## 特殊操作

| 操作 | 機能 |
|------|------|
| SELECT+A | マウスモード ON/OFF |
| SELECT+B | 2コンモード ON/OFF |

**コンボ操作時:** コンボが発動したフレームでは、関連するボタン（SELECT と A/B）はゲームに渡されません。

## マウスエミュレーション

SELECT+A でマウスモードをトグルします。

```
マウスモード ON 時:
  D-pad  → カーソル移動
  A      → 左クリック (MOUSE_LEFT)
  B      → 右クリック (MOUSE_RIGHT)
  START  → そのままゲームパッドに渡される
  SELECT → そのままゲームパッドに渡される
```

マウスモード中は D-pad と A/B ボタンの入力はゲームパッドに渡されません。

## 2コンモード

SELECT+B で2コンモードをトグルします。2コンモード中は、すべての入力が `gamepad[1]` に渡されます。

## ⚠️ Famicom モード用 global-base 設定（重要）

**Famicom モード（256x240）でゲームを作成する場合、`global-base` を正しく設定しないとゲームが正常に動作しません。**

| モード | 解像度 | 終端アドレス | 必要な global-base |
|--------|--------|--------------|-------------------|
| 標準 WASM-4 | 160x160 | 6560 | **6561 以上** (推奨: 8192) |
| Famicom | 256x240 | 15520 | **15521 以上** (推奨: 16384) |

### 各言語での設定方法

**Zig (build.zig):**
```zig
lib.global_base = 16384;
```

**TinyGo (target.json):**
```json
"ldflags": ["--global-base=16384"]
```

**Rust (.cargo/config.toml):**
```toml
[build]
rustflags = ["-C", "link-arg=--global-base=16384"]
```

**C/C++ (Makefile):**
```makefile
LDFLAGS = --global-base=16384
```

**AssemblyScript (asconfig.json):**
```json
"options": { "--lowMemoryLimit": "16384" }
```

## AssemblyScript 開発時の注意

大量のクラスインスタンスを生成すると GC オーバーヘッドでフリーズする場合があります。
50個以上のオブジェクトを扱う場合は `@unmanaged` + `heap.alloc()` を検討してください。
