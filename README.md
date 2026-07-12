# ADXL335 Arduino Library

Analog Devices ADXL335（3軸アナログ加速度センサー）向けの Arduino ライブラリです。  
Spresense（Arduino 環境）をメインターゲットとして設計しています。

---

## センサー仕様

| 項目 | 値 |
|------|-----|
| 測定レンジ | ±3g |
| 動作電圧 (Vcc) | 1.8 V〜3.6 V（典型 3.3 V） |
| 感度 @ 3.3V | 330 mV/g |
| ゼロg出力 | Vcc/2 = 1.65 V |
| 出力形式 | アナログ電圧（X / Y / Z 各1ピン） |

---

## 配線（Spresense）

| ADXL335 ピン | Spresense ピン |
|--------------|---------------|
| VCC | 3.3V |
| GND | GND |
| XOUT | A0 |
| YOUT | A1 |
| ZOUT | A2 |

Spresense のアナログ入力レンジは **0〜5V**、ADC は **12bit（0〜4095）** です。  
センサーは 3.3V 動作のため、VCC と ADC 基準電圧が異なる点に注意してください。

---

## プラットフォーム別の ADC 設定

| プラットフォーム | `analogRead()` 戻り値 | adc_bits | Vref |
|---|---|---|---|
| Arduino Uno（ATmega328P） | 0〜1023（10bit） | 10（デフォルト） | 5.0V |
| Spresense（デフォルト） | 0〜1023（10bit に内部 map） | 10（デフォルト） | 5.0V |
| Spresense + `analogReadMap` raw モード | 0〜4095（12bit raw） | 12 | 5.0V |

デフォルトコンストラクタ（`ADXL335 accel;`）は **Arduino Uno・Spresense どちらでもそのまま使えます**。  
Spresense で 12bit 精度を使いたい場合は `#define ADXL335_USE_RAW_MAP` を使ってください（後述）。

---

## 使い方

### 基本（3軸フル接続）

```cpp
#include <ADXL335.h>

ADXL335 accel;

void setup() {
    Serial.begin(115200);
    accel.begin(A0, A1, A2);  // X=A0, Y=A1, Z=A2
}

void loop() {
    float ax, ay, az;
    accel.readG(ax, ay, az);

    Serial.print(ax); Serial.print("\t");
    Serial.print(ay); Serial.print("\t");
    Serial.println(az);

    delay(100);
}
```

### Spresense で 12bit 精度を使う場合

`#include <ADXL335.h>` の**前に** `#define ADXL335_USE_RAW_MAP` を定義すると、  
Spresense の `analogReadMap()` が `begin()` 内で自動的に呼ばれ、  
`analogRead()` が 12bit raw 値（0〜4095）を返すようになります。  
`adc_bits` もコンストラクタで自動的に 12 になります。

```cpp
#define ADXL335_USE_RAW_MAP  // ← この行を追加するだけ
#include <ADXL335.h>

ADXL335 accel;  // adc_bits が自動で 12 になる

void setup() {
    accel.begin(A0, A1, A2);  // analogReadMap() が自動で呼ばれる
}
```

> 標準の Arduino Uno などで `ADXL335_USE_RAW_MAP` を定義しても `analogReadMap()` は呼ばれず、  
> 通常の 10bit（0〜1023）のまま動作します（`adc_bits` のみ 12 になるので定義しないことを推奨）。

### 一部の軸だけ接続する場合

接続しない軸のピンに `-1` を渡します。  
その軸の `readG()` は `0.0f`、`readRaw()` は `0` を返します。

```cpp
// X と Y のみ接続（Z は未配線）
accel.begin(A0, A1, -1);
```

### 衝撃検知

```cpp
ADXL335 accel;

void setup() {
    accel.begin(A0, A1, A2);
    accel.setShockThreshold(2.5f);  // 2.5g 以上を衝撃と判定
}

void loop() {
    if (accel.isShock()) {
        Serial.print("SHOCK! |g| = ");
        Serial.println(accel.getMagnitude(), 3);
    }
    delay(5);
}
```

---

## サンプルスケッチ

`examples/` フォルダに以下の 2 つのサンプルが含まれています。

---

### BasicRead

**ファイル:** `examples/BasicRead/BasicRead.ino`

RAW ADC 値と g 値を 100ms 間隔でシリアルに出力するサンプルです。

**シリアル出力例（115200 baud）:**

```
=== ADXL335 Basic Read ===
---
 RAW_X  RAW_Y  RAW_Z |  aX(g)  aY(g)  aZ(g)
1348    1355    1623 | -0.011   0.015   1.007
1347    1354    1624 | -0.015   0.011   1.011
```

**ポイント:**
- `readRaw()` で生ADC値（0〜4095）を取得
- `readG()` でg単位の加速度を取得
- 静止時はX/Yがほぼ0g、Z（上向き）がほぼ1g（重力）になります

---

### ShockDetect

**ファイル:** `examples/ShockDetect/ShockDetect.ino`

加速度の合成値（magnitude）が閾値を超えたときに衝撃を検知して出力するサンプルです。

**シリアル出力例（115200 baud）:**

```
=== ADXL335 Shock Detection ===
Threshold : 2.0 g
--- monitoring started.
[1234 ms] SHOCK DETECTED  |g| = 3.142 g   (X=2.101  Y=1.832  Z=1.204)
[2501 ms] SHOCK DETECTED  |g| = 2.387 g   (X=1.543  Y=1.204  Z=1.001)
```

**ポイント:**
- `~200Hz`（5ms 間隔）でポーリング
- `SHOCK_THRESHOLD_G`（デフォルト 2.0g）を超えると検知
- チャタリング防止機能あり。
- 検知時刻（ms）・合成大きさ・各軸の値を出力

**閾値の変更:**

```cpp
// スケッチ冒頭の定数を変更する
static constexpr float SHOCK_THRESHOLD_G = 2.5f;  // 2.5g に変更
```

---

## API リファレンス

### コンストラクタ

```cpp
ADXL335(float vcc = 3.3f, float vref = 5.0f, int adc_bits = ADXL335_EFFECTIVE_ADC_BITS)
```

| 引数 | 説明 | デフォルト |
|------|------|-----------|
| `vcc` | センサー電源電圧 [V] | 3.3 |
| `vref` | ADC 基準電圧 [V]（Spresense は 5.0） | 5.0 |
| `adc_bits` | ADC 分解能 [bit]。`ADXL335_USE_RAW_MAP` 定義時は 12、未定義時は 10 | 10 or 12 |

---

### `begin()`

```cpp
void begin(int pin_x, int pin_y = -1, int pin_z = -1)
```

ピンを設定して初期化します。`-1` を渡した軸は無効（未接続）扱いになります。  
`ADXL335_USE_RAW_MAP` が定義されている場合は、Spresense 専用の `analogReadMap()` を各軸に対して自動で呼び出します。

---

### `readRaw()`

```cpp
void readRaw(int &raw_x, int &raw_y, int &raw_z)
```

各軸の生 ADC 値（0〜4095）を取得します。無効軸は `0` を返します。

---

### `readG()`

```cpp
void readG(float &ax, float &ay, float &az)
```

各軸の加速度を g 単位で取得します。無効軸は `0.0f` を返します。

---

### `getMagnitude()`

```cpp
float getMagnitude()
```

加速度のスカラー大きさ $|a| = \sqrt{ax^2 + ay^2 + az^2}$ を返します。  
未接続の軸は 0 として計算されるため、2 軸接続時は 2 軸分の合成値になります。

---

### `isShock()`

```cpp
bool isShock(float threshold_g = 2.0f)
```

`getMagnitude()` が `threshold_g` を超えたとき `true` を返します。  
引数省略時は `setShockThreshold()` で設定した値を使います。

---

### `setShockThreshold()` / `getShockThreshold()`

```cpp
void  setShockThreshold(float threshold_g)
float getShockThreshold()
```

`isShock()` の引数省略時に使用される閾値を設定・取得します（デフォルト: 2.0g）。

---

## ADC 計算の詳細

Spresense 固有の Vcc ≠ Vref 環境における計算式：

| 項目 | 計算式 | 値（3.3V/5V/12bit） |
|------|--------|---------------------|
| ゼロg ADC カウント | `4095 × (Vcc/2) / Vref` | 1351 |
| 感度 [counts/g] | `4095 × (0.330 / Vref)` | 270 |
| g 変換 | `(raw - zero_g_count) / sensitivity` | — |

---

## ライセンス

GNU Lesser General Public License v2.1
