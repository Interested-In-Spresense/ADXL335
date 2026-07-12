/*
 * ShockDetect.ino - ADXL335 shock / impact detection example for Spresense.
 *
 * Wiring:
 *   ADXL335 XOUT → A0
 *   ADXL335 YOUT → A1
 *   ADXL335 ZOUT → A2
 *   ADXL335 VCC  → 3.3V
 *   ADXL335 GND  → GND
 *
 * Behaviour:
 *   - Calibrates at startup (sensor must be flat and still).
 *   - Monitors acceleration magnitude at ~200 Hz.
 *   - Prints a "SHOCK DETECTED" message with magnitude whenever the
 *     magnitude exceeds SHOCK_THRESHOLD_G.
 *   - Enforces a 200 ms re-arm delay after each detection to avoid
 *     event flooding.
 */

/* To enable Spresense 12-bit raw ADC mode, uncomment the line below
 * before the #include. */
// #define ADXL335_USE_RAW_MAP
#include <ADXL335.h>

/* Analog pin assignments */
static constexpr int PIN_X = A0;
static constexpr int PIN_Y = A1;
static constexpr int PIN_Z = A2;

/* Shock detection threshold [g] */
static constexpr float SHOCK_THRESHOLD_G = 2.0f;

/* Re-arm interval after a shock event [ms] */
static constexpr unsigned long REARM_MS = 200UL;

ADXL335 accel;  /* adc_bits auto-selected by ADXL335_USE_RAW_MAP */

static unsigned long g_last_shock_ms = 0;

void setup()
{
    Serial.begin(115200);
    delay(500); /* Spresense: wait for USB-serial to stabilise */

    accel.begin(PIN_X, PIN_Y, PIN_Z);  /* analogReadMap called automatically if ADXL335_USE_RAW_MAP */
    accel.setShockThreshold(SHOCK_THRESHOLD_G);

    Serial.println("=== ADXL335 Shock Detection ===");
    Serial.print("Threshold : ");
    Serial.print(SHOCK_THRESHOLD_G, 1);
    Serial.println(" g");
    Serial.println("--- monitoring started.");
}

void loop()
{
    unsigned long now = millis();

    float magnitude = accel.getMagnitude();

    /* Check for shock, with re-arm guard */
    if (magnitude > accel.getShockThreshold()) {
        if ((now - g_last_shock_ms) >= REARM_MS) {
            g_last_shock_ms = now;

            float ax, ay, az;
            accel.readG(ax, ay, az);

            Serial.print("[");
            Serial.print(now);
            Serial.print(" ms] SHOCK DETECTED  |g| = ");
            Serial.print(magnitude, 3);
            Serial.print(" g   (X=");
            Serial.print(ax, 3);
            Serial.print("  Y=");
            Serial.print(ay, 3);
            Serial.print("  Z=");
            Serial.print(az, 3);
            Serial.println(")");
        }
    }

    delay(5); /* ~200 Hz polling */
}
