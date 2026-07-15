/*
 * ADXL335.cpp - Driver for ADXL335 3-axis analog accelerometer.
 * Author Interested-In-Spresense
 *
 * See ADXL335.h for full documentation.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 */

#include "ADXL335.h"
#include <math.h>

/* -------------------------------------------------------------------------
 * Constructor
 * ---------------------------------------------------------------------- */
ADXL335::ADXL335(float vcc, float vref, int adc_bits)
    : _pin_x(-1)
    , _pin_y(-1)
    , _pin_z(-1)
    , _vcc(vcc)
    , _vref(vref)
    , _adc_bits(adc_bits)
    , _adc_max((1 << adc_bits) - 1)
    , _center_x(0)
    , _center_y(0)
    , _center_z(0)
    , _counts_per_g_x(0.0f)
    , _counts_per_g_y(0.0f)
    , _counts_per_g_z(0.0f)
    , _shock_threshold_g(2.0f)
{
    /* Zero-g output voltage = Vcc/2.
     * Zero-g ADC count = adc_max * (Vcc/2) / Vref
     */
    _zero_g_count = static_cast<int>(
        static_cast<float>(_adc_max) * (_vcc * 0.5f / _vref) + 0.5f);

    resetCalibration();
}

/* -------------------------------------------------------------------------
 * begin()
 * ---------------------------------------------------------------------- */
void ADXL335::begin(int pin_x, int pin_y, int pin_z)
{
    _pin_x = pin_x;
    _pin_y = pin_y;
    _pin_z = pin_z;

#if defined(ADXL335_USE_RAW_MAP) && defined(ARDUINO_ARCH_SPRESENSE)
    /* Disable the internal map() so analogRead() returns the raw
     * 12-bit ADC value (0-4095) instead of the default 0-1023. */
    if (_pin_x >= 0) analogReadMap(_pin_x, 0, 0);
    if (_pin_y >= 0) analogReadMap(_pin_y, 0, 0);
    if (_pin_z >= 0) analogReadMap(_pin_z, 0, 0);
#endif
}

/* -------------------------------------------------------------------------
 * readRaw()
 * ---------------------------------------------------------------------- */
void ADXL335::readRaw(int &raw_x, int &raw_y, int &raw_z) const
{
    raw_x = (_pin_x >= 0) ? analogRead(_pin_x) : 0;
    raw_y = (_pin_y >= 0) ? analogRead(_pin_y) : 0;
    raw_z = (_pin_z >= 0) ? analogRead(_pin_z) : 0;
}

void ADXL335::averageReadRaw(int count,
                             int &raw_x, int &raw_y, int &raw_z) const
{
    const int samples = (count > 0) ? count : 1;

    int64_t sum_x = 0;
    int64_t sum_y = 0;
    int64_t sum_z = 0;

    for (int i = 0; i < samples; ++i) {
        int sx, sy, sz;
        readRaw(sx, sy, sz);

        sum_x += sx;
        sum_y += sy;
        sum_z += sz;
    }

    raw_x = static_cast<int>((sum_x + (samples / 2)) / samples);
    raw_y = static_cast<int>((sum_y + (samples / 2)) / samples);
    raw_z = static_cast<int>((sum_z + (samples / 2)) / samples);
}

/* -------------------------------------------------------------------------
 * readG()
 * ---------------------------------------------------------------------- */
void ADXL335::readG(float &ax, float &ay, float &az) const
{
    int raw_x, raw_y, raw_z;
    readRaw(raw_x, raw_y, raw_z);

    ax = (_pin_x >= 0) ? static_cast<float>(raw_x - _center_x) / _counts_per_g_x : 0.0f;
    ay = (_pin_y >= 0) ? static_cast<float>(raw_y - _center_y) / _counts_per_g_y : 0.0f;
    az = (_pin_z >= 0) ? static_cast<float>(raw_z - _center_z) / _counts_per_g_z : 0.0f;
}

/* -------------------------------------------------------------------------
 * calibration
 * ---------------------------------------------------------------------- */

void ADXL335::setCalibration(int center_x, int one_g_x,
                             int center_y, int one_g_y,
                             int center_z, int one_g_z)
{
    if (_pin_x >= 0 && center_x >= 0 && one_g_x >= 0) {
        const float counts_per_g_x = static_cast<float>(one_g_x - center_x);

        if (counts_per_g_x != 0.0f) {
            _center_x = center_x;
            _counts_per_g_x = counts_per_g_x;
        }
    }

    if (_pin_y >= 0 && center_y >= 0 && one_g_y >= 0) {
        const float counts_per_g_y = static_cast<float>(one_g_y - center_y);

        if (counts_per_g_y != 0.0f) {
            _center_y = center_y;
            _counts_per_g_y = counts_per_g_y;
        }
    }

    if (_pin_z >= 0 && center_z >= 0 && one_g_z >= 0) {
        const float counts_per_g_z = static_cast<float>(one_g_z - center_z);

        if (counts_per_g_z != 0.0f) {
            _center_z = center_z;
            _counts_per_g_z = counts_per_g_z;
        }
    }
}

void ADXL335::resetCalibration()
{
    _center_x = _center_y = _center_z = _zero_g_count;
    _counts_per_g_x = _counts_per_g_y = _counts_per_g_z =
        static_cast<float>(_adc_max) * (ADXL335_DEFAULT_SENSITIVITY_V / _vref);
}

/* -------------------------------------------------------------------------
 * getMagnitude()
 * ---------------------------------------------------------------------- */
float ADXL335::getMagnitude() const
{
    float ax, ay, az;
    readG(ax, ay, az);
    return sqrtf(ax * ax + ay * ay + az * az);
}

/* -------------------------------------------------------------------------
 * detectShock()
 * ---------------------------------------------------------------------- */

bool ADXL335::detectShock(float &magnitude, float &ax, float &ay, float &az) const
{
    readG(ax, ay, az);
    magnitude = sqrtf(ax * ax + ay * ay + az * az);
    return magnitude > _shock_threshold_g;
}

bool ADXL335::detectShock(float &magnitude) const
{
    float ax, ay, az;
    return detectShock(magnitude, ax, ay, az);
}

bool ADXL335::detectShock() const
{
    float magnitude;
    return detectShock(magnitude);
}

/* -------------------------------------------------------------------------
 * setShockThreshold() / getShockThreshold()
 * ---------------------------------------------------------------------- */
void ADXL335::setShockThreshold(float threshold_g)
{
    if (threshold_g > 0.0f) {
        _shock_threshold_g = threshold_g;
    }
}

float ADXL335::getShockThreshold() const
{
    return _shock_threshold_g;
}
