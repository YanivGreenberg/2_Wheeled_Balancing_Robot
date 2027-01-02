#include <Arduino.h>
#include <Wire.h>
#include "imu.h"

namespace {
#ifdef IMU_TEST
constexpr bool liveTest = true;
#else
constexpr bool liveTest = false;
#endif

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
    const bool is6500 = id == 0x70;
    if (id != 0x68 && !is6500) {
      Serial.println("Unsupported IMU chip ID.");
      continue;
    }

    if (!writeRegister(0x6B, 0x80)) break; // Reset to known defaults.
    delay(100);
    if (!writeRegister(0x6B, 0x01) || // Wake and select clock.
        !writeRegister(0x1A, 0x03) || // Gyro low-pass filter.
        !writeRegister(0x1B, 0x00) || // +/-250 degrees/s
        !writeRegister(0x1C, 0x00)) break; // +/-2 g
    // MPU6500 has a separate accelerometer low-pass filter.
    if (is6500 && !writeRegister(0x1D, 0x03)) break;
    delay(200);
    calibration = {};
    tilt = {};
    Serial.printf("%s ready. %s\n",
                  is6500 ? "MPU6500" : "MPU6050",
                  liveTest ? "imu_test: uncalibrated live readings" :
                             "Hold flat, +Z up and still for 2 seconds.");
    return true;
  }
  Serial.println("IMU setup failed (SDA 21, SCL 22). Retrying.");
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
    Serial.println("I2C read failed. Restarting sensor detection.");
    ready = false;
    return;
  }
  const imu::Raw raw = imu::decode(bytes);
  if (!liveTest && calibration.n < imu::Calibration::samples) {
    if (!calibration.add(raw) && now - lastPrint >= 500000) {
      const auto &v = raw.counts;
      Serial.printf("Calibration restarted. Keep flat and still, +Z up. "
                    "Axyz[%d %d %d] Gxyz[%d %d %d] (counts)\n",
                    v[0], v[1], v[2], v[3], v[4], v[5]);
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
  constexpr uint32_t printIntervalUs = liveTest ? 333333 : 100000;
  if (now - lastPrint >= printIntervalUs) {
    lastPrint = now;
    const auto &v = raw.counts;
    if (liveTest) {
      Serial.printf("\nTilt (deg)       Roll (X) %6.1f    Pitch (Y) %6.1f\n"
                    "Rotation (deg/s) X %6.1f    Y %6.1f    Z %6.1f\n"
                    "Acceleration (g) X %6.2f    Y %6.2f    Z %6.2f\n",
                    tilt.roll, tilt.pitch,
                    v[imu::GX] / imu::countsPerDps, v[imu::GY] / imu::countsPerDps,
                    v[imu::GZ] / imu::countsPerDps, v[imu::AX] / imu::countsPerG,
                    v[imu::AY] / imu::countsPerG, v[imu::AZ] / imu::countsPerG);
      return;
    }
    Serial.printf("raw Axyz[%d %d %d] Gxyz[%d %d %d] roll=%.2f pitch=%.2f\n",
                  v[0], v[1], v[2], v[3], v[4], v[5], tilt.roll, tilt.pitch);
  }
}
