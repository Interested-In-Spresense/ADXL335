/*
 * ADXL335.cpp - Driver for ADXL335 3-axis analog accelerometer.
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
    , _shock_threshold_g(2.0f)
{
    /* Sensitivity in ADC counts per g.
     * ADXL335 sensitivity is defined at Vcc, but ADC reference is Vref.
     *   counts/g = adc_max * (sensitivity_V / Vref)
     */
    _sensitivity_cpg = static_cast<float>(_adc_max) *
                       (ADXL335_DEFAULT_SENSITIVITY_V / _vref);

    /* Zero-g output voltage = Vcc/2.
     * Zero-g ADC count = adc_max * (Vcc/2) / Vref
     */
    _zero_g_count = static_cast<int>(
        static_cast<float>(_adc_max) * (_vcc * 0.5f / _vref) + 0.5f);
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

/* -------------------------------------------------------------------------
 * readG()
 * ---------------------------------------------------------------------- */
void ADXL335::readG(float &ax, float &ay, float &az) const
{
    int raw_x, raw_y, raw_z;
    readRaw(raw_x, raw_y, raw_z);

    ax = (_pin_x >= 0) ? static_cast<float>(raw_x - _zero_g_count) / _sensitivity_cpg : 0.0f;
    ay = (_pin_y >= 0) ? static_cast<float>(raw_y - _zero_g_count) / _sensitivity_cpg : 0.0f;
    az = (_pin_z >= 0) ? static_cast<float>(raw_z - _zero_g_count) / _sensitivity_cpg : 0.0f;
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
 * isShock()
 * ---------------------------------------------------------------------- */
bool ADXL335::isShock(float threshold_g) const
{
    return getMagnitude() > threshold_g;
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
