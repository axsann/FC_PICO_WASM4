# wfc

WASM-4 on FC PICO ゲーム開発用 CLI ツール。

## インストール

```bash
# 必須ツール (macOS)
brew install llvm wabt arduino-cli

# CLI セットアップ
cd cli && npm install

# arduino-cli 初期設定
arduino-cli config init
arduino-cli config add board_manager.additional_urls \
  https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli core update-index
arduino-cli core install rp2040:rp2040
```

**ボード:** Pico 2 (`rp2040:rp2040:rpipico2`) / Pico 2 W (`rp2040:rp2040:rpipico2w`)

## 使い方

```bash
# プロジェクト作成（workspace ディレクトリ推奨）
cd workspace
./wfc new mygame --c      # C
./wfc new mygame --as     # AssemblyScript

# 開発
cd mygame
npm install                # AssemblyScript のみ
make                       # ビルド
make watch                 # ファイル監視 + 自動リロード

# FC PICO 転送
make pico                  # cart.c 生成 → fc_pico_wasm4 にコピー
make compile               # コンパイルのみ
make upload                # コンパイル + 転送
```

## コマンド一覧

| コマンド | 説明 |
|---------|------|
| `wfc new <dir> [--as\|--c]` | 新規プロジェクト作成 |
| `wfc run <cart.wasm>` | ブラウザでプレビュー |
| `wfc watch` | ファイル監視 + 自動ビルド + プレビュー |
| `wfc build <cart.wasm>` | wasm2c で cart.c に変換 |
| `wfc info` | 環境情報表示 |

## テンプレート構成

```
mygame/
├── src/
│   ├── main.c / main.ts   # ゲームコード
│   └── wasm4.h / wasm4.ts # WASM-4 + 3D API
├── Makefile
└── build/cart.wasm
```

## 3D API

FC PICO 拡張として 3D 描画 API が利用可能です。詳細は [docs/3D-API.md](../docs/3D-API.md) を参照。

## トラブルシューティング

| 症状 | 対処 |
|------|------|
| No USB device found | FC PICO の USB 接続確認、`ls /dev/cu.usbmodem*` |
| Resource busy | **シリアルモニタを閉じる**、`lsof /dev/cu.usbmodem*` で確認 |
| platform is not installed | `arduino-cli core install rp2040:rp2040` |
| ビルドが反映されない | `rm -rf ~/Library/Caches/arduino/{sketches,cores}/` |
