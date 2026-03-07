# FC PICO WASM-4

FC PICO 上で動作する WASM-4 ランタイム。ファミコンの PPU を利用して WASM-4 ゲームを表示します。

---

## セットアップ

### macOS

```bash
./scripts/install-deps.sh          # 必要なツールを一括インストール
./scripts/install-deps.sh --check  # インストール済みツールの確認のみ
```

### Windows

```powershell
.\scripts\install-deps.ps1          # 必要なツールを一括インストール
.\scripts\install-deps.ps1 -Check   # インストール済みツールの確認のみ
```

**インストールされるもの**: Node.js, wabt (wasm2c), binaryen (wasm-opt), arduino-cli, LLVM, TinyGo, Zig, uv

---

## クイックスタート

### ゲームを遊ぶ

137本のゲームが収録されています。FC PICO への初回アップロード後は[初回セットアップ](#初回セットアップサウンド有効化)が必要です。

```bash
uv sync                          # 初回のみ: 依存関係インストール
uv run ./scripts/game_selector.py   # サムネイル付き GUI でゲーム選択
```

### 自分でゲームを作る

C / AssemblyScript / Rust / Go / Zig でオリジナルゲームを開発できます。FC PICO がなくても Web ブラウザでプレビュー可能です。

```bash
cd workspace
./wfc new mygame --c    # C で新規プロジェクト作成（--as, --rust, --go, --zig も対応）
cd mygame
make                     # ビルド
make watch               # Web ブラウザでプレビュー（ホットリロード対応）
make upload              # FC PICO に転送
```

`make watch` を実行するとブラウザが開き、コードを変更するたびに自動でリビルド・リロードされます。

FC PICO への初回アップロード後は[初回セットアップ](#初回セットアップサウンド有効化)が必要です。

各言語のサンプルゲーム（Snake、3D キューブ収集など）は [examples/](examples/) を参照してください。

詳細は [cli/README.md](cli/README.md) を参照。

---

## WASM-4 とは

[WASM-4](https://wasm4.org/) は WebAssembly ベースのファンタジーコンソール。160x160 / 4色 / 4チャンネル音源という制約の中でレトロゲームを開発できます。

**対応言語**: AssemblyScript, C/C++, Rust, Go, Zig など

---

## ビルド・アップロード

```bash
# ターミナル1: シリアルモニタ（起動しっぱなしでOK、自動再接続）
uv run scripts/serial_monitor.py

# ターミナル2: コンパイル + アップロード（シリアル自動切断対応）
uv run scripts/upload.py
```

設定は自動適用されます: 276 MHz, -O2, Flash 4MB (3.5MB + 512KB FS)

<details>
<summary>Arduino IDE を使う場合</summary>

1. `fc_pico_wasm4/fc_pico_wasm4.ino` を開く
2. ボード: **Raspberry Pi Pico 2**
3. 推奨設定:
   - **CPU Speed**: 276 MHz (Overclock)
   - **Optimize**: **-O2**（-O3/-Ofast は使用禁止）
   - **Flash Size**: 4MB (Sketch: 3.5MB, FS: 512KB)
4. Upload で書き込み

</details>

### -O3/-Ofast を使用してはいけない理由

strict aliasing 最適化により一部ゲームで色がおかしくなります。-Ofast はさらに浮動小数点演算の問題でカクつきが発生します。

---

## 初回セットアップ（サウンド有効化）

**ファームウェアを書き込んだ後、初回起動時に以下の手順が必要です。**

1. FC PICO をファミコンに挿入して電源を入れる
2. **コントローラの START ボタンを押しながら**、ファミコン本体のリセットボタンを押す
3. APU 対応 ROM が自動的に書き込まれ、サウンドが有効になります

この手順は一度だけ必要です。以降は通常どおり電源を入れるだけで使用できます。

---

## ゲームの切り替え

### Game Selector GUI（推奨）

```bash
uv run game_selector.py
```

サムネイル付き一覧から選択 → `cart.c`/`cart.h` が自動コピーされる → Arduino IDE で再ビルド

### コマンドライン

```bash
uv run scripts/switch_game.py snake    # ゲーム切り替え
uv run scripts/switch_game.py --list   # 一覧表示
uv run scripts/switch_game.py --wasm snake  # WASM から変換（wasm2c 必要）
```

---

## コントローラ

| FC | WASM-4 |
|----|--------|
| A | Button 1 (X) |
| B | Button 2 (Z) |
| 十字キー | 十字キー |
| START | マウスモード切替 |
| SELECT | プレイヤー2モード切替 |

**マウスモード** (START トグル): 十字キーでカーソル移動、A/B でクリック。untangle, minesweeper 等で使用。

**プレイヤー2モード** (SELECT トグル): 入力がプレイヤー2として送信される。2人プレイゲームを1人で遊べる。

---

## セーブデータ

`diskw`/`diskr` によるセーブ機能に対応。ゲームごとに `/saves/[ゲーム名].sav` に自動保存。

**必須設定**: Tools → Flash Size → 4MB (Sketch: 3.5MB, FS: 512KB)

**シリアルコマンド** (115200 baud): `dump`（セーブデータ表示）, `list`（一覧）, `help`

---

## Python 環境構築

### uv のインストール

```bash
# macOS / Linux
curl -LsSf https://astral.sh/uv/install.sh | sh

# Windows (PowerShell)
powershell -ExecutionPolicy ByPass -c "irm https://astral.sh/uv/install.ps1 | iex"
```

### 使用方法

```bash
uv sync                              # 依存関係インストール（初回のみ）
uv run game_selector.py       # スクリプト実行
```

uv を使わない場合: `pip3 install Pillow` → `python3 game_selector.py`

---

## wasm2c

WASM を C に変換するツール。事前変換済みファイルを使う場合は不要。

```bash
# インストール
brew install wabt              # macOS
sudo apt install wabt          # Ubuntu/Debian
scoop install wabt             # Windows (Scoop)

# 使用方法
wasm2c game.wasm -o cart.c --module-name=cart
```

---

### AssemblyScript 開発時の注意

大量のクラスインスタンス生成は GC オーバーヘッドでフリーズの原因になります。

```typescript
// NG: GC 負荷が高い
const stars = new StaticArray<Star>(80);
for (let i = 0; i < 80; i++) stars[i] = new Star();

// OK: @unmanaged + heap.alloc で GC 回避
@unmanaged class Star { x: i32; y: i32; z: i32; }
const starsPtr: usize = heap.alloc(offsetof<Star>() * 80);
function getStar(i: i32): Star {
    return changetype<Star>(starsPtr + <usize>i * offsetof<Star>());
}
```

**目安**: 50個以上のオブジェクト → プリミティブ配列または `@unmanaged` を使用

---

## 非対応ゲーム

| ゲーム | 理由 |
|--------|------|
| rolly-dango | ECS 実装が O(n^2) で Pico 2 では処理が追いつかない |

---

## ライセンス

本プロジェクトは ISC ライセンスです。

| ライブラリ | ライセンス | 用途 |
|-----------|-----------|------|
| [WASM-4](https://github.com/aduros/wasm4) | ISC | ランタイム仕様・API |
| [ArduinoGL](https://github.com/fabio914/arduinogl) | MIT | 3D 描画 |
| [wasm2c (wabt)](https://github.com/WebAssembly/wabt) | Apache 2.0 | WASM → C 変換 |

### wasm4_carts_c（収録ゲーム）について

`wasm4_carts_c/` に収録されている 137 本のゲームは **CC BY-NC-SA 4.0**（Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International）ライセンスです。本プロジェクト本体の ISC ライセンスとは異なります。

- 商用利用は許可されていません
- 再配布時は同じライセンスを適用する必要があります
- 各ゲームの作者情報は同ディレクトリ内の `.md` ファイルを参照してください
