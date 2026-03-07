# FC PICO WASM-4 サンプルゲーム

このディレクトリには、FC PICO WASM-4 ランタイム用のサンプルゲームが含まれています。

## サンプル一覧

### Snake（スネークゲーム）

各言語で同じスネークゲームを実装したサンプルです。

| ディレクトリ | 言語 | 説明 |
|-------------|------|------|
| `snake_as` | AssemblyScript | TypeScript 風構文 |
| `snake_c` | C | 純粋な C |
| `snake_cpp` | C++ | C++ |
| `snake_go` | Go (TinyGo) | Go 言語 |
| `snake_rust` | Rust | Rust |
| `snake_zig` | Zig | Zig |

### 3D キューブ収集ゲーム

FC PICO 拡張の 3D 描画 API（ArduinoGL）を使ったサンプルです。

| ディレクトリ | 言語 | 説明 |
|-------------|------|------|
| `cube_collect_3d_as` | AssemblyScript | TypeScript 風構文 |
| `cube_collect_3d_c` | C | 純粋な C |
| `cube_collect_3d_go` | Go (TinyGo) | Go 言語 |
| `cube_collect_3d_rust` | Rust | Rust |
| `cube_collect_3d_zig` | Zig | Zig |

### その他

| ディレクトリ | 言語 | 説明 |
|-------------|------|------|
| `nsf_player_zig` | Zig | NSF（NES Sound Format）プレイヤー |

## ビルド方法

各ディレクトリで `make` を実行すると、`cart.c` と `cart.h` が生成されます：

```bash
cd snake_zig
make                 # ビルド
make watch           # Web ブラウザでプレビュー（ホットリロード対応）
make upload          # FC PICO に転送
```

`make watch` を実行するとブラウザが開き、FC PICO がなくてもゲームを試せます。

## 必要なツール

各言語のビルドには以下のツールが必要です：

| 言語 | 必要なツール |
|------|-------------|
| AssemblyScript | Node.js, npm |
| C/C++ | clang (wasm32対応), wasm-ld |
| Go | TinyGo |
| Rust | Rust + wasm32-unknown-unknown target |
| Zig | Zig |

共通：
- [wasm2c](https://github.com/WebAssembly/wabt) - WASM を C に変換
- [wasm-opt](https://github.com/WebAssembly/binaryen) - サイズ最適化（オプション）
