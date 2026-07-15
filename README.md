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

### 複数回サンプリングして RAW を平均したい場合

```cpp
int raw_x, raw_y, raw_z;
accel.averageReadRaw(64, raw_x, raw_y, raw_z);  // 64回平均
```

- `count <= 0` は自動で 1 回扱い
- 返り値は四捨五入した整数平均

### キャリブレーション

理論値だけでは合わない場合は、各軸の 0g センター値と +1g の実測値から補正できます。

```cpp
accel.setCalibration(
    230, 270,  // X: center, +1g
    228, 268,  // Y: center, +1g
    232, 272   // Z: center, +1g
);
```

各軸の変換式は次の通りです。

```text
g = (raw - center) / (one_g - center)
```

未接続軸は `begin(..., -1)` のままにしておけば、`readG()` / `readRaw()` で自動的に無効扱いになります。
実測値を対話的に取得したい場合は `examples/Calibration/Calibration.ino` を使ってください。
このサンプルは取得したキャリブ値を Spresense の flash ファイルに保存し、次回起動時に自動ロードできます。

### 衝撃検知

```cpp
ADXL335 accel;

void setup() {
    accel.begin(A0, A1, A2);
    accel.setShockThreshold(2.5f);  // 2.5g 以上を衝撃と判定
}

void loop() {
    float magnitude;
    float ax, ay, az;

    if (accel.detectShock(magnitude, ax, ay, az)) {
        Serial.print("SHOCK! |g| = ");
        Serial.println(magnitude, 3);
    }
    delay(5);
}
```

---

## サンプルスケッチ

`examples/` フォルダに以下の 3 つのサンプルが含まれています。

---

### BasicRead

**ファイル:** `examples/BasicRead/BasicRead.ino`

起動時にキャリブ値を表示し、その後 RAW ADC 値と g 値を約 100Hz（10ms 間隔）で
シリアルに出力するサンプルです。

**シリアル出力例（115200 baud）:**

```
=== ADXL335 Basic Read ===
Calibration: center=(230, 230, 230) one_g=(270, 270, 270)
---
 RAW_X  RAW_Y  RAW_Z |  aX(g)  aY(g)  aZ(g)
1348    1355    1623 | -0.011   0.015   1.007
1347    1354    1624 | -0.015   0.011   1.011
```

**ポイント:**
- `readRaw()` で生ADC値（0〜4095）を取得
- `readG()` でg単位の加速度を取得
- 起動時に使用中の `center` / `one_g` キャリブ値を確認できる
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
- ノーディレイでできるだけ早くポーリング（数百〜千 Hz 程度）
- `SHOCK_THRESHOLD_G`（デフォルト 2.0g）を超えると検知
- 検知後 200ms の**再アーム待機**があり、連続検知を抑制
- 検知時刻（ms）・合成大きさ・各軸の値を出力

**閾値の変更:**

```cpp
// スケッチ冒頭の定数を変更する
static constexpr float SHOCK_THRESHOLD_G = 2.5f;  // 2.5g に変更
```

---

### Calibration

**ファイル:** `examples/Calibration/Calibration.ino`

キャリブレーション専用サンプルです。実装は「保存済みキャリブがあればロード、なければ対話式で取得」の流れです。

**事前準備:**

- センサーと基板を接続し、揺れの少ない平らな場所に置く
- シリアルモニタを 115200 baud で開く
- 改行コードは CR / LF / CRLF のいずれでも Enter で進行可能

**実行時の流れ（setup）:**

1. `loadCalibration(center, one_g)` を実行
2. flash ファイルが見つかれば、その値を `accel.setCalibration(...)` に適用
3. flash ファイルが無ければ、対話式の 3 ステップキャリブを実行

**対話式 3 ステップの具体手順:**

1. Step 1: `XY=0g, Z=+1g` の姿勢で Enter
2. Step 2: `XZ=0g, Y=+1g` の姿勢で Enter
3. Step 3: `YZ=0g, X=+1g` の姿勢で Enter

各ステップでは次を実行します。

- Enter 後に `SETTLE_MS`（既定 3000ms）待機
- `averageReadRaw(CAPTURE_SAMPLES, ...)` で RAW を平均取得（既定 64 サンプル）
- +1g を向けた軸の値を `one_g[axis]` に記録
- 0g 側になっている他軸の値を `center` 算出用に蓄積

**値の決め方:**

- `one_g[X/Y/Z]`: それぞれの軸を +1g にしたときの平均 RAW
- `center[X/Y/Z]`: その軸が 0g になっている 2 ステップ分の平均
- `counts_per_g = one_g - center`

**保存と次回起動:**

- 取得した `center/one_g` は `adxl335_calib.txt` として flash に保存
- 次回起動以降は、同ファイルがあれば自動ロードして即適用

**未接続軸:**

- `begin()` に `-1` を渡した軸は自動でキャリブ対象外
- 例: `accel.begin(A0, A1, -1);` では Z 軸をスキップ

**再キャリブしたいとき:**

- flash 上の `adxl335_calib.txt` を削除して再起動すると、再び対話式キャリブが走ります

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

### `setCalibration()`

```cpp
void setCalibration(int center_x, int one_g_x,
                    int center_y, int one_g_y,
                    int center_z, int one_g_z)
```

各軸の実測 `0g` 値と `+1g` 値を設定します。変換式は各軸ごとに

```text
g = (raw - center) / (one_g - center)
```

です。HPADC やモジュール個体差などで理論値からずれる場合に使います。

---

### `resetCalibration()`

```cpp
void resetCalibration()
```

`vcc` / `vref` / `adc_bits` から計算される理論値ベースの補正に戻します。

---

### `getMagnitude()`

```cpp
float getMagnitude()
```

加速度のスカラー大きさ $|a| = \sqrt{ax^2 + ay^2 + az^2}$ を返します。
未接続の軸は 0 として計算されるため、2 軸接続時は 2 軸分の合成値になります。

---

### `detectShock()`

```cpp
bool detectShock(float &magnitude)
bool detectShock(float &magnitude, float &ax, float &ay, float &az)
bool detectShock()
```

加速度を1回だけ読み取り、合成値 `magnitude` を返しつつ、現在のショック閾値を
超えたかどうかを返します。各軸値も同時に必要な場合は
`detectShock(float &magnitude, float &ax, float &ay, float &az)` を使います。
合成値が不要な場合は引数なしの `detectShock()` を使えます。`ShockDetect`
サンプルでは4引数版を使います。

---

### `setShockThreshold()` / `getShockThreshold()`

```cpp
void  setShockThreshold(float threshold_g)
float getShockThreshold()
```

`detectShock()` に使用される閾値を設定・取得します（デフォルト: 2.0g）。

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
