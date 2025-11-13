// ======================================================
// motionSensor.ino — For TinyCircuits BMA250 Accelerometer
// ======================================================
//
// NO external libraries required.
// Reads BMA250 via raw I2C on address 0x18.
// Provides:
//   detectShake()
//   detectOrientation()
// ======================================================

#include <Wire.h>

#define BMA250_ADDR 0x18

unsigned long lastShakeTime = 0;

// ======================================================
// READ 10-BIT ACCEL VALUE FROM BMA250
// ======================================================
int16_t readAxis(uint8_t lsbReg, uint8_t msbReg) {
    Wire.beginTransmission(BMA250_ADDR);
    Wire.write(lsbReg);
    Wire.endTransmission(false);
    Wire.requestFrom(BMA250_ADDR, 2);

    uint8_t lsb = Wire.read(); 
    uint8_t msb = Wire.read();

    // BMA250 gives 10-bit data: msb:bits7-0, lsb:bits7-6
    int16_t raw = ((int16_t)msb << 8) | (lsb);
    raw >>= 6;  

    return raw; // raw acceleration, approx +/-2g
}

// ======================================================
// INIT SENSOR
// ======================================================
void initMotionSensor() {
    Wire.begin();

    // Put BMA250 into normal mode
    Wire.beginTransmission(BMA250_ADDR);
    Wire.write(0x11);   // PMU_LOW_POWER register
    Wire.write(0x00);   // normal mode
    Wire.endTransmission();

    delay(10);
}

// ======================================================
// SHAKE DETECTION
// ======================================================
bool detectShake() {
    int16_t ax = readAxis(0x02, 0x03);
    int16_t ay = readAxis(0x04, 0x05);
    int16_t az = readAxis(0x06, 0x07);

    float mag = sqrt(ax*ax + ay*ay + az*az);

    // Threshold determined experimentally
    if (mag > 500) {
        if (millis() - lastShakeTime > 600) {
            lastShakeTime = millis();
            return true;
        }
    }
    return false;
}

// ======================================================
// ORIENTATION DETECTION
// Returns:
//   0 = flat
//   1 = upright
// ======================================================
int detectOrientation() {
    int16_t ax = readAxis(0x02, 0x03);
    int16_t ay = readAxis(0x04, 0x05);
    int16_t az = readAxis(0x06, 0x07);

    // Flat detection (Z-axis pointing up)
    if (az > 300) return 0;

    // Upright detection (Y axis strong)
    if (abs(ay) > 300) return 1;

    return 0; // default to flat
}