# GL3D - ArduinoGL WebAssembly Module

FC PICO の ArduinoGL 3D レンダラーを WebAssembly にコンパイルしたモジュールです。
Web プレビューで FC PICO と同一の 3D 描画を実現します。

## ビルド要件

- [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html)

### macOS (Homebrew)

```bash
brew install emscripten
```

### その他の環境

```bash
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install latest
./emsdk activate latest
source ./emsdk_env.sh
```

## ビルド方法

```bash
cd cli/assets/runtime/gl3d
./build.sh
```

ビルド成功時、親ディレクトリに以下のファイルが生成されます：

- `../gl3d.js` - Emscripten JavaScript ローダー
- `../gl3d.wasm` - WebAssembly バイナリ

## ファイル構成

| ファイル | 説明 |
|---------|------|
| `Arduino.h` | Arduino 互換スタブヘッダ |
| `Canvas.cpp/h` | 3D キャンバス（Z バッファ、ディザリング） |
| `ArduinoGL.cpp/h` | OpenGL ライクな行列演算 |
| `Obj3d.cpp/h` | 3D オブジェクト描画（キューブ、ポイント、モデル） |
| `gl3d_api.cpp` | WASM エクスポート関数 |
| `build.sh` | Emscripten ビルドスクリプト |

## エクスポート関数

```c
// 初期化
void gl3d_init(void);

// 設定
void gl3d_set_perspective(float fov, float nearPlane, float farPlane);
void gl3d_set_camera(float eyeX, float eyeY, float eyeZ,
                     float centerX, float centerY, float centerZ,
                     float upX, float upY, float upZ);
void gl3d_set_light(float x, float y, float z);

// フレーム管理
void gl3d_begin_frame(void);
uint8_t* gl3d_get_framebuffer(void);
uint8_t* gl3d_get_zbuffer(void);
int gl3d_get_width(void);
int gl3d_get_height(void);

// 描画
void gl3d_draw_cube(float x, float y, float z,
                    int angleX, int angleY, int angleZ,
                    float scale, uint8_t color);
void gl3d_draw_point(float x, float y, float z, uint8_t color);
void gl3d_draw_model(const float* modelData, int polygonCount,
                     const uint8_t* colorData,
                     float x, float y, float z,
                     int angleX, int angleY, int angleZ,
                     float scale, uint8_t color);

// 座標変換
float gl3d_game_to_world_x(int gameX);
float gl3d_game_to_world_z(int gameY);

// フレームバッファ同期
void gl3d_copy_to_framebuffer(const uint8_t* src, int width, int height,
                              int offsetX, int offsetY);
void gl3d_copy_from_framebuffer(uint8_t* dst, int width, int height,
                                int offsetX, int offsetY);
```

## ソースの由来

C++ ソースは `fc_pico_wasm4/` 内の ArduinoGL 実装を WASM 向けに移植したものです：

- `Canvas.cpp` ← `fc_pico_wasm4/Canvas.cpp`
- `ArduinoGL.cpp` ← `fc_pico_wasm4/ArduinoGL.cpp`
- `Obj3d.cpp` ← `fc_pico_wasm4/Obj3d.cpp`

Arduino 依存部分（`PROGMEM`、`pgm_read_*` など）は `Arduino.h` スタブで吸収しています。
