/*
 * ADXL335.h - Driver for ADXL335 3-axis analog accelerometer.
 * Author Interested-In-Spresense
 *
 * Target platform : Spresense (Arduino environment)
 * Sensor          : Analog Devices ADXL335 (±3g, 3.3V supply)
 *
 * Pin connections (typical Spresense):
 *   ADXL335 XOUT → A0
 *   ADXL335 YOUT → A1
 *   ADXL335 ZOUT → A2
 *   ADXL335 VCC  → 3.3V
 *   ADXL335 GND  → GND
 *
 * Features:
 *   - Raw ADC value reading (12-bit, 0–4095)
 *   - Conversion to g units
 *   - Shock / impact detection (threshold-based)
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 */

#ifndef ADXL335_H
#define ADXL335_H

#include <Arduino.h>

/* -----------------------------------------------------------------------
 * Default constants for ADXL335 on Spresense
 *
 *   Sensor supply voltage (Vcc)  = 3.3 V
 *   ADC reference voltage (Vref) = 5.0 V  (Spresense analog input range)
 *
 *   Default analogRead() returns 0–1023 (10-bit) after internal map().
 *   With analogReadMap(pin,0,0) the raw 12-bit ADC value (0–4095) is returned.
 *
 *   --- Default mode (10-bit, adc_max = 1023) ---
 *   Zero-g ADC count       = 1023 * (1.65 / 5.0) ≈ 337
 *   Sensitivity in counts  = 1023 * (0.330 / 5.0) ≈  67 counts/g
 *
 *   --- Raw mode via analogReadMap (12-bit, adc_max = 4095) ---
 *   Zero-g ADC count       = 4095 * (1.65 / 5.0) ≈ 1351
 *   Sensitivity in counts  = 4095 * (0.330 / 5.0) ≈ 270 counts/g
 * ----------------------------------------------------------------------- */
static constexpr float ADXL335_DEFAULT_VCC          = 3.3f;   // sensor supply [V]
static constexpr float ADXL335_DEFAULT_VREF         = 5.0f;   // ADC reference [V] (Spresense)
static constexpr float ADXL335_DEFAULT_SENSITIVITY_V = 0.330f; // [V/g @ 3.3V]

/* -----------------------------------------------------------------------
 * ADXL335_USE_RAW_MAP
 *   Spresense 専用: analogReadMap() を使って analogRead() が
 *   12bit raw 値（0–4095）を返すようにする。
 *   デフォルト OFF（通常の 10bit / 0–1023 モード）。
 *   有効にする場合は #include の前に定義する:
 *
 *     #define ADXL335_USE_RAW_MAP
 *     #include <ADXL335.h>
 *
 *   他のプラットフォームでは定義しても無視されます。
 * ----------------------------------------------------------------------- */
#ifdef ADXL335_USE_RAW_MAP
static constexpr int ADXL335_EFFECTIVE_ADC_BITS = 12;   // analogReadMap raw = 0–4095
#else
static constexpr int ADXL335_EFFECTIVE_ADC_BITS = 10;   // default analogRead() = 0–1023
#endif

class ADXL335 {
public:
    /**
     * @brief Constructor.
     *
     * @param vcc      Sensor supply voltage in volts (default 3.3 V)
     * @param vref     ADC reference voltage in volts (default 5.0 V for Spresense)
     * @param adc_bits ADC resolution in bits (auto-selected by ADXL335_USE_RAW_MAP).
     */
    ADXL335(float vcc      = ADXL335_DEFAULT_VCC,
            float vref     = ADXL335_DEFAULT_VREF,
            int   adc_bits = ADXL335_EFFECTIVE_ADC_BITS);

    /**
     * @brief Initialize the driver and specify analog pins.
     *        Call once in setup().
     *        Pass a negative value (e.g. -1) for any axis that is not wired;
     *        readRaw() returns 0 and readG() returns 0.0f for that axis.
     *
     *        If ADXL335_USE_RAW_MAP is defined (Spresense only), analogReadMap()
     *        is called automatically to enable 12-bit raw ADC output.
     *
     * @param pin_x  Analog pin connected to XOUT. Negative = not connected.
     * @param pin_y  Analog pin connected to YOUT. Negative = not connected.
     * @param pin_z  Analog pin connected to ZOUT. Negative = not connected.
     */
    void begin(int pin_x, int pin_y = -1, int pin_z = -1);

    /* ---- Raw ADC --------------------------------------------------- */

    /**
     * @brief Read raw 12-bit ADC counts for all three axes.
     *        Returns 0 for any axis that is disabled (pin < 0).
     *
     * @param[out] raw_x  ADC count for X axis (0–4095), or 0 if disabled
     * @param[out] raw_y  ADC count for Y axis, or 0 if disabled
     * @param[out] raw_z  ADC count for Z axis, or 0 if disabled
     */
    void readRaw(int &raw_x, int &raw_y, int &raw_z) const;

    /**
     * @brief Read raw ADC counts multiple times and return the rounded average.
     *        Returns 0 for any axis that is disabled (pin < 0).
     *
    * @param count         Number of samples to average (<=0 is treated as 1)
     * @param[out] raw_x    Averaged ADC count for X axis
     * @param[out] raw_y    Averaged ADC count for Y axis
     * @param[out] raw_z    Averaged ADC count for Z axis
     */
    void averageReadRaw(int count,
                        int &raw_x, int &raw_y, int &raw_z) const;

    /* ---- Acceleration in g ----------------------------------------- */

    /**
     * @brief Read acceleration in g units for all three axes.
     *        Returns 0.0f for any axis that is disabled (pin < 0).
     *
     * @param[out] ax  Acceleration X [g], or 0.0f if disabled
     * @param[out] ay  Acceleration Y [g], or 0.0f if disabled
     * @param[out] az  Acceleration Z [g], or 0.0f if disabled
     */
    void readG(float &ax, float &ay, float &az) const;

    /* ---- Calibration ----------------------------------------------- */

    /**
    * @brief Set per-axis calibration from measured center and +1g counts.
    *
    *        The base conversion is always computed from vcc / vref / adc_bits.
    *        This function derives per-axis offset and gain corrections on top
    *        of that theoretical value so that:
    *
    *          corrected_g(center) = 0
    *          corrected_g(one_g)  = 1
     *
     *        This is intended for systems where the actual analog path
     *        differs from the ideal sensor model (for example due to board
     *        resistor dividers, source impedance, or module-specific Vcc).
     *
    *        Pass a negative value for either center or one_g to skip that axis
    *        and keep the existing calibration unchanged.
    *
    * @param center_x  Measured raw count at 0g for X axis, or negative to skip
    * @param one_g_x   Measured raw count at +1g for X axis, or negative to skip
    * @param center_y  Measured raw count at 0g for Y axis, or negative to skip
    * @param one_g_y   Measured raw count at +1g for Y axis, or negative to skip
    * @param center_z  Measured raw count at 0g for Z axis, or negative to skip
    * @param one_g_z   Measured raw count at +1g for Z axis, or negative to skip
     */
    void setCalibration(int center_x, int one_g_x,
                        int center_y, int one_g_y,
                        int center_z, int one_g_z);

    /**
     * @brief Restore the default theoretical calibration derived from
     *        vcc / vref / adc_bits.
     */
    void resetCalibration();

    /* ---- Magnitude -------------------------------------------------- */

    /**
     * @brief Compute the scalar magnitude |a| = sqrt(ax²+ay²+az²) in g.
     */
    float getMagnitude() const;

    /* ---- Shock detection ------------------------------------------- */

    /**
     * @brief Read acceleration once, compute magnitude, and return whether
     *        the current default shock threshold was exceeded.
     *
     * @param[out] magnitude  Computed scalar magnitude in g
     */
    bool detectShock(float &magnitude) const;

    /**
     * @brief Read acceleration once, return per-axis values and magnitude,
     *        and report whether the current default shock threshold was exceeded.
     *
     * @param[out] magnitude  Computed scalar magnitude in g
     * @param[out] ax         X-axis acceleration in g
     * @param[out] ay         Y-axis acceleration in g
     * @param[out] az         Z-axis acceleration in g
     */
    bool detectShock(float &magnitude, float &ax, float &ay, float &az) const;

    /**
     * @brief Read acceleration once and return whether the current default
     *        shock threshold was exceeded.
     */
    bool detectShock() const;

    /**
     * @brief Set the default shock detection threshold.
        *        After calling this, detectShock() uses this value.
     *
     * @param threshold_g  Threshold in g
     */
    void setShockThreshold(float threshold_g);

    /**
     * @brief Get the current default shock threshold in g.
     */
    float getShockThreshold() const;

private:
    /* Pin assignments (-1 = not connected) */
    int   _pin_x;
    int   _pin_y;
    int   _pin_z;

    /* ADC / electrical constants */
    float _vcc;                // sensor supply voltage [V]
    float _vref;               // ADC reference voltage [V]
    int   _adc_bits;
    int   _adc_max;            // 2^adc_bits - 1
    int   _zero_g_count;       // zero-g ADC count = adc_max * (Vcc/2) / Vref

    /* Per-axis calibration state: g = (raw - center) / counts_per_g */
    int   _center_x;
    int   _center_y;
    int   _center_z;
    float _counts_per_g_x;
    float _counts_per_g_y;
    float _counts_per_g_z;

    /* Shock threshold */
    float _shock_threshold_g;
};

#endif /* ADXL335_H */
