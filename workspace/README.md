# FC PICO Workspace

このディレクトリで FC PICO 用のゲームを開発できます。

## 使い方

### 新規プロジェクト作成

```bash
./wfc new myproject --c              # C プロジェクト
./wfc new myproject --as             # AssemblyScript プロジェクト
```

### ビルドとアップロード

```bash
cd myproject
make                                # ビルド
make watch                          # Web ブラウザでプレビュー（ホットリロード対応）
make upload                         # コンパイル + FC PICO に転送
```

`make watch` を実行するとブラウザが開き、FC PICO がなくてもゲームを試せます。

### ゲームライブラリから選択

```bash
./wfc games list                     # 利用可能なゲーム一覧
./wfc games select snake             # ゲームを fc_pico_wasm4 にコピー
```

### その他のコマンド

```bash
./wfc info                           # 環境情報
./wfc png2src sprite.png --c         # PNG をソースコードに変換
./wfc --help                         # ヘルプ
```

## 注意

- 解像度: 256x240 (Famicom ネイティブ)
- global-base: 16384
- このディレクトリの内容は `.gitignore` で無視されます
