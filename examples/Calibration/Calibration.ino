/*
 * Calibration.ino - Interactive ADXL335 calibration example.
 *
 * This sketch captures three fixed postures and derives the 0g center and
 * counts-per-g values used by ADXL335::setCalibration().
 *
 * Procedure:
 *   1. Open Serial Monitor at 115200 baud.
 *   2. Place XY near 0g and Z at +1g, then press Enter.
 *   3. Place XZ near 0g and Y at +1g, then press Enter.
 *   4. Place YZ near 0g and X at +1g, then press Enter.
 *   5. Copy the printed accel.setCalibration(...) line into your sketch.
 *
 * Unconnected axes should use pin = -1 and are skipped.
 */

/* To enable Spresense 12-bit raw ADC mode, uncomment the line below
 * before the #include. */
// #define ADXL335_USE_RAW_MAP
#include <ADXL335.h>
#include <File.h>
#include <Flash.h>

static constexpr int PIN_X = A0;
static constexpr int PIN_Y = A1;
static constexpr int PIN_Z = A2;

static constexpr int CAPTURE_SAMPLES = 64;
static constexpr unsigned long SETTLE_MS = 3000UL;
static const char *CALIBRATION_FILE = "adxl335_calib.txt";

static const char *kStepPrompts[3] = {
    "Step 1/3: Place XY at 0g and Z at +1g.",
    "Step 2/3: Place XZ at 0g and Y at +1g.",
    "Step 3/3: Place YZ at 0g and X at +1g."
};

ADXL335 accel;

struct AxisAverage {
    long sum;
    int count;

    void add(int value)
    {
        sum += value;
        ++count;
    }

    int get() const
    {
        return static_cast<int>(sum / count);
    }
};

static bool saveCalibration(const int center[3], const int one_g[3])
{
    Flash.remove(CALIBRATION_FILE);

    File file = Flash.open(CALIBRATION_FILE, FILE_WRITE);
    if (!file) {
        return false;
    }

    file.print(center[0]);
    file.print(',');
    file.print(one_g[0]);
    file.print(',');
    file.print(center[1]);
    file.print(',');
    file.print(one_g[1]);
    file.print(',');
    file.print(center[2]);
    file.print(',');
    file.println(one_g[2]);
    file.close();
    return true;
}

static bool loadCalibration(int center[3], int one_g[3])
{
    File file = Flash.open(CALIBRATION_FILE, FILE_READ);
    if (!file || !file.available()) {
        return false;
    }

    const String line = file.readString();
    file.close();

    return sscanf(line.c_str(), "%d,%d,%d,%d,%d,%d",
                  &center[0],
                  &one_g[0],
                  &center[1],
                  &one_g[1],
                  &center[2],
                  &one_g[2]) == 6;
}

static void waitForEnter(const char *message)
{
    Serial.println();
    Serial.println(message);
    Serial.println("Press Enter to capture.");

    while (Serial.available() > 0) {
        Serial.read();
    }

    while (true) {
        if (Serial.available() > 0) {
            const int ch = Serial.read();
            if (ch == '\r' || ch == '\n') {
                break;
            }
        }
    }

    while (Serial.available() > 0) {
        Serial.read();
    }
}

static bool calibration(int center[3], int one_g[3])
{
    AxisAverage center_avg[3] = {};

    for (int step = 0; step < 3; ++step) {
        const int axis = 2 - step;  // Z, Y, X
        const char axis_name = 'X' + axis;
        const int pin = (axis == 0) ? PIN_X : (axis == 1) ? PIN_Y : PIN_Z;

        if (pin < 0) {
            Serial.print(axis_name);
            Serial.println(" axis: skipped (pin < 0)");
            continue;
        }

        waitForEnter(kStepPrompts[step]);
        delay(SETTLE_MS);
        int raw_x, raw_y, raw_z;
        accel.averageReadRaw(CAPTURE_SAMPLES, raw_x, raw_y, raw_z);

        if (axis == 0) {
            one_g[0] = raw_x;
        } else if (axis == 1) {
            one_g[1] = raw_y;
        } else {
            one_g[2] = raw_z;
        }

        if (axis != 0 && PIN_X >= 0) center_avg[0].add(raw_x);
        if (axis != 1 && PIN_Y >= 0) center_avg[1].add(raw_y);
        if (axis != 2 && PIN_Z >= 0) center_avg[2].add(raw_z);

        Serial.print(axis_name);
        Serial.print(" +1g raw: ");
        Serial.print(raw_x);
        Serial.print(", ");
        Serial.print(raw_y);
        Serial.print(", ");
        Serial.println(raw_z);
    }

    for (int axis = 0; axis < 3; ++axis) {
        const int pin = (axis == 0) ? PIN_X : (axis == 1) ? PIN_Y : PIN_Z;

        if (pin < 0) {
            continue;
        }
        center[axis] = center_avg[axis].get();
    }

    accel.setCalibration(center[0], one_g[0],
                         center[1], one_g[1],
                         center[2], one_g[2]);

    if (saveCalibration(center, one_g)) {
        Serial.println("Saved calibration to flash.");
    } else {
        Serial.println("Failed to save calibration to flash.");
    }

    return true;
}

void setup()
{
    int center[3] = {0, 0, 0};
    int one_g[3] = {0, 0, 0};

    Serial.begin(115200);
    delay(500);

    accel.begin(PIN_X, PIN_Y, PIN_Z);
    Serial.println("=== ADXL335 Calibration ===");
    Serial.println("3-step sequence:");
    Serial.println(" 1) XY=0, Z=+1");
    Serial.println(" 2) XZ=0, Y=+1");
    Serial.println(" 3) YZ=0, X=+1");
    Serial.println("Keep the board still before pressing Enter each step.");

    calibration(center, one_g);

    if (loadCalibration(center, one_g)) {
        accel.setCalibration(center[0], one_g[0],
                             center[1], one_g[1],
                             center[2], one_g[2]);
        Serial.println("Loaded calibration from flash.");
    } else {
        Serial.println("Load error");
    }

    Serial.println();
    Serial.println("Calibration result:");

    for (int axis = 0; axis < 3; ++axis) {
        const char axis_name = 'X' + axis;
        const int pin = (axis == 0) ? PIN_X : (axis == 1) ? PIN_Y : PIN_Z;

        if (pin < 0) {
            continue;
        }

        Serial.print(axis_name);
        Serial.print(": center=");
        Serial.print(center[axis]);
        Serial.print(" one_g=");
        Serial.print(one_g[axis]);
        Serial.print(" counts_per_g=");
        Serial.println(one_g[axis] - center[axis]);
    }
}

void loop()
{
    float ax, ay, az;
    accel.readG(ax, ay, az);

    Serial.print(ax, 3);
    Serial.print("\t");
    Serial.print(ay, 3);
    Serial.print("\t");
    Serial.println(az, 3);

    delay(200);
}