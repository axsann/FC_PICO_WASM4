# FC PICO WASM-4 サンプルゲーム

このディレクトリには、FC PICO WASM-4 ランタイム用のサンプルゲームが含まれています。

## サンプル一覧

| ディレクトリ | 言語 | 説明 |
|-------------|------|------|
| `snake_as` | AssemblyScript | スネークゲーム (TypeScript風構文) |
| `snake_c` | C | スネークゲーム (純粋なC) |
| `snake_cpp` | C++ | スネークゲーム (C++) |
| `snake_go` | Go (TinyGo) | スネークゲーム (Go言語) |
| `snake_rust` | Rust | スネークゲーム (Rust) |
| `snake_zig` | Zig | スネークゲーム (Zig) |
| `cube_collect_3d_as` | AssemblyScript | 3Dキューブ収集ゲーム |
| `cube_collect_3d_c` | C | 3Dキューブ収集ゲーム |
| `cube_collect_3d_cpp` | C++ | 3Dキューブ収集ゲーム |
| `cube_collect_3d_go` | Go (TinyGo) | 3Dキューブ収集ゲーム |
| `cube_collect_3d_rust` | Rust | 3Dキューブ収集ゲーム |
| `cube_collect_3d_zig` | Zig | 3Dキューブ収集ゲーム |

## ビルド方法

各ディレクトリで `make` を実行すると、`cart.c` と `cart.h` が生成されます：

```bash
cd snake_zig
make
make upload  # FC PICO に転送
```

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
