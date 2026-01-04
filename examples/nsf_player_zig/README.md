# NSF Player Demo (Zig)

FC PICO の NSF (NES Sound Format) プレイヤーのデモです。

## ビルド

```bash
make           # cart.wasm をビルド
make pico      # cart.c に変換
make upload    # FC PICO にアップロード
```

## 操作

- **X ボタン**: 再生
- **Z ボタン**: 停止
- **左右**: トラック切り替え
- **上下**: 曲切り替え

## サンプル曲

デモに含まれる一部の NSF ファイルは [Free NES Music Pack](https://opengameart.org/content/free-nes-music-pack) (OpenGameArt.org) を使用しています。

## 制限事項

- バンク切り替えを使用する NSF は未対応
- 拡張音源（VRC6, VRC7, FDS 等）は未対応

## 既知の問題

- Pulse の Sweep が再現されていない可能性
- 一部の NSF で予期せぬ音が鳴ることがある
- クリックノイズが発生する場合がある
