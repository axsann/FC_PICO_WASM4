# 3D 描画 API

FC PICO 拡張として、ArduinoGL を WASM-4 から呼び出せるように移植しています。

## カメラ設定

```cpp
// ゲームモード (mode=1) のカメラ設定
gluPerspective(30.0, aspect, 0.1f, 9999.f);
gluLookAt(0, 26, -20, 0, 0, 0, 0, 1, 0);
// カメラ位置: (0, 26, -20) - 原点の上方・後方
// 注視点: (0, 0, 0) - 原点
```

## 座標変換

```typescript
// ゲーム座標 → 3D ワールド座標（オリジナルの conv3Dxy と同じ）
worldX = 0.08 * (128 - gameX);  // X: -10.24 ~ +10.24
worldZ = 0.1 * (128 - gameY);   // Z: -12.8 ~ +12.8
```

## API リファレンス

### 基本描画

```typescript
// 3Dモデル描画（ポリゴン）
draw3d(
    modelPtr: usize,      // 頂点データ (9 floats/三角形)
    polygonCount: u32,    // 三角形数
    colorPtr: usize,      // 色データ (1 byte/三角形)、0でデフォルト
    x, y, z: f32,         // ワールド座標
    angleX, angleY, angleZ: u32,  // 回転 (0-255 = 0-360度)
    scale: f32,           // スケール
    color: u32            // デフォルト色 (1-4)
);

// 3Dキューブ描画
draw3dCube(x, y, z: f32, angleX, angleY, angleZ: u32, scale: f32, color: u32);

// 3D点描画（星など）
draw3dPoint(x, y, z: f32, color: u32);

// 3D描画を確定（その後の2D描画が3Dの上に重なる）
flush3d();

// ゲーム座標 → ワールド座標変換ヘルパー
gameToWorld(gameX: i32, gameY: i32): StaticArray<f32>;
```

### スプライト描画

CHRデータ（ファミコン形式 8x8 タイル、2bpp）を3D空間に配置：

```typescript
// 16x16 スプライト
draw3dSprite16(chrNo: u32, sprDataPtr: usize, x, y, z: f32, color: u32);

// 8x8 スプライト
draw3dSprite8(chrNo: u32, sprDataPtr: usize, x, y, z: f32, color: u32);
```

CHR配置（16x16）:
```
+-------+-------+
| n     | n+1   |
+-------+-------+
| n+16  | n+17  |
+-------+-------+
```

### 設定

```typescript
// ディザリング制御（陰影調整）
draw3dSetDither(ditherAdd: i32);  // -15〜+15（負=明るく、正=暗く）
```

## レイヤー順序

2D と 3D の描画順序はゲーム側で制御できます：

```typescript
export function update(): void {
    // 1. 2D 背景描画 (WASM-4 FB に描画)
    w4.rect(0, 0, 160, 160);

    // 2. 3D オブジェクト描画
    w4.draw3d(...);
    w4.draw3dCube(...);

    // 3. 3D描画を確定
    w4.flush3d();

    // 4. 2D UI 描画 (3D の上に描画される)
    w4.text("SCORE: 100", 10, 10);
}
```

**描画フロー:**
1. 2D 描画 → WASM-4 フレームバッファ (160x160, 2bpp)
2. 3D 描画開始時 → FB を Canvas にコピー + Z バッファクリア
3. 3D 描画 → Canvas に直接描画 (Z バッファで奥行き判定)
4. `flush3d()` → 3D 描画結果を FB に確定
5. 以降の 2D 描画 → FB (3D の上に描画)

## 使用例

```typescript
// 自機描画
const worldX: f32 = 0.08 * (128 - gameX);
const worldZ: f32 = 0.1 * (128 - gameY);
w4.draw3d(
    changetype<usize>(PLAYER_MODEL),
    PLAYER_POLYGON_COUNT,
    changetype<usize>(PLAYER_MODEL_COLORS),
    worldX, 0.0, worldZ,
    64, 0, angleZ,  // angleX=64 で機首上げ
    0.7, 3          // スケール, 色
);

// 背景の星描画
w4.draw3dPoint(starX, starY, starZ, 3);

// スプライト描画（16x16）
w4.draw3dSprite16(0x10, changetype<usize>(SPR_DATA), enemyX, 0.0, enemyZ, 2);
```

### 星の座標系（オリジナル準拠）

```typescript
star.x = -12.0 ~ +12.0   // X方向
star.y = -16.0 ~ -8.0    // Y方向（カメラより下）
star.z = 1.0 ~ 97.0      // Z方向（奥行き）
star.vz = -0.8           // 手前に向かって移動
// z < -0.5 でリスポーン (z = 97.0)
```
