#include <Arduino.h>
#include <Wire.h>
#include "imu.h"

namespace {
uint8_t address;
imu::Calibration calibration;
imu::Tilt tilt;
uint32_t lastSample, lastPrint;
bool ready = false;

bool readRegisters(uint8_t reg, uint8_t *data, size_t length) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 ||
      Wire.requestFrom(address, length, true) != length) return false;
  for (size_t i = 0; i < length; ++i) data[i] = Wire.read();
  return true;
}

bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool startSensor() {
  for (uint8_t candidate : {0x68, 0x69}) {
    address = candidate;
    uint8_t id;
    if (!readRegisters(0x75, &id, 1)) continue;
    Serial.printf("I2C 0x%02X WHO_AM_I=0x%02X\n", address, id);
    if (id != 0x68) continue;

    if (!writeRegister(0x6B, 0x80)) break; // Reset to known defaults.
    delay(100);
    if (!writeRegister(0x6B, 0x01) || // Wake, use X gyro clock.
        !writeRegister(0x1A, 0x03) || // Low-pass filter near 42 Hz.
        !writeRegister(0x1B, 0x00) || // +/-250 degrees/s
        !writeRegister(0x1C, 0x00)) break; // +/-2 g
    delay(200);
    calibration = {};
    tilt = {};
    Serial.println("MPU6050 ready. Hold flat, +Z up and still for 2 seconds.");
    return true;
  }
  Serial.println("MPU6050 setup failed. Check power, SDA 21, SCL 22. Retrying.");
  return false;
}
} // namespace

void setup() {
  Serial.begin(115200);
  while (!Wire.begin(21, 22, 100000)) {
    Serial.println("I2C startup failed. Retrying.");
    delay(1000);
  }
}

void loop() {
  if (!ready) {
    ready = startSensor();
    if (!ready) delay(1000);
    return;
  }

  const uint32_t now = micros();
  const uint32_t elapsed = now - lastSample;
  if (elapsed < 10000) {
    delay(1);
    return;
  }
  lastSample = now;
  uint8_t bytes[14];
  if (!readRegisters(0x3B, bytes, sizeof(bytes))) {
    Serial.println("I2C read failed. Restarting detection and calibration.");
    ready = false;
    return;
  }
  const imu::Raw raw = imu::decode(bytes);
  if (calibration.n < imu::Calibration::samples) {
    if (!calibration.add(raw) && now - lastPrint >= 500000) {
      Serial.println("Calibration restarted. Keep flat and still, +Z up.");
      lastPrint = now;
    }
    if (calibration.n == imu::Calibration::samples) {
      Serial.print("Bias counts [ax ay az gx gy gz]:");
      for (float bias : calibration.bias) Serial.printf(" %.1f", bias);
      Serial.println("\nCalibrated. Tilt slowly. Angles in degrees.");
    }
    return;
  }

  tilt.update(raw, calibration, elapsed * 1e-6f);
  // Print at 10 Hz so the serial monitor stays readable.
  if (now - lastPrint >= 100000) {
    lastPrint = now;
    const auto &v = raw.counts;
    Serial.printf("raw Axyz[%d %d %d] Gxyz[%d %d %d] roll=%.2f pitch=%.2f\n",
                  v[0], v[1], v[2], v[3], v[4], v[5], tilt.roll, tilt.pitch);
  }
}
