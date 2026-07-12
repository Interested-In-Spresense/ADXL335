/*
 * BasicRead.ino - ADXL335 basic reading example for Spresense.
 *
 * Wiring:
 *   ADXL335 XOUT → A0
 *   ADXL335 YOUT → A1
 *   ADXL335 ZOUT → A2
 *   ADXL335 VCC  → 3.3V
 *   ADXL335 GND  → GND
 *
 * Serial output (115200 baud):
 *   Prints raw ADC counts and g-values for all three axes every 100 ms.
 */

/* To enable Spresense 12-bit raw ADC mode, uncomment the line below
 * before the #include. */
// #define ADXL335_USE_RAW_MAP
#include <ADXL335.h>

/* Analog pin assignments */
static constexpr int PIN_X = A0;
static constexpr int PIN_Y = A1;
static constexpr int PIN_Z = A2;

ADXL335 accel;  /* adc_bits auto-selected by ADXL335_USE_RAW_MAP */

void setup()
{
    Serial.begin(115200);
    delay(500); /* Spresense: wait for USB-serial to stabilise */

    accel.begin(PIN_X, PIN_Y, PIN_Z);  /* analogReadMap called if ADXL335_USE_RAW_MAP */

    Serial.println("=== ADXL335 Basic Read ===");
    Serial.println("---");
    Serial.println(" RAW_X  RAW_Y  RAW_Z |  aX(g)  aY(g)  aZ(g)");
}

void loop()
{
    int raw_x, raw_y, raw_z;
    accel.readRaw(raw_x, raw_y, raw_z);

    float ax, ay, az;
    accel.readG(ax, ay, az);

    /* Print raw counts */
    Serial.print(raw_x);
    Serial.print("\t");
    Serial.print(raw_y);
    Serial.print("\t");
    Serial.print(raw_z);
    Serial.print(" | ");

    /* Print g values */
    Serial.print(ax, 3);
    Serial.print("\t");
    Serial.print(ay, 3);
    Serial.print("\t");
    Serial.println(az, 3);

    delay(100);
}
