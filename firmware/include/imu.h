#pragma once

#include <cmath>
#include <cstdint>

namespace imu {
enum Axis { AX, AY, AZ, GX, GY, GZ, Count };
struct Raw {
  int16_t counts[Count];
};

// The MPU6050 sends high bytes first, with temperature between accel and gyro.
inline Raw decode(const uint8_t *bytes) {
  Raw raw{};
  for (int i = 0; i < Count; ++i) {
    const int offset = 2 * (i + (i >= GX));
    raw.counts[i] = static_cast<int16_t>((bytes[offset] << 8) | bytes[offset + 1]);
  }
  return raw;
}

constexpr float countsPerG = 16384.0f;
constexpr float countsPerDps = 131.0f;

struct Calibration {
  static constexpr int samples = 200;
  float bias[Count]{};
  int n = 0;

  // Require a stationary, level, +Z-up reference. Restart on visible motion.
  bool add(const Raw &raw) {
    if (n == samples) return false;
    for (int i = 0; i < Count; ++i) {
      const float value = raw.counts[i] - (i == AZ ? countsPerG : 0);
      const float scale = i < GX ? countsPerG : countsPerDps;
      if (std::fabs(value) > scale * (i < GX ? 0.12f : 10.0f) ||
          (n && std::fabs(value - bias[i]) > scale * (i < GX ? 0.04f : 1.5f))) {
        *this = Calibration{};
        return false;
      }
      bias[i] += (value - bias[i]) / (n + 1);
    }
    ++n;
    return true;
  }
};

struct Tilt {
  float roll = 0, pitch = 0;
  bool initialized = false;

  // Near upright, X rate tracks roll and Y rate tracks pitch.
  void update(const Raw &raw, const Calibration &cal, float dt) {
    const auto corrected = [&](Axis i) { return raw.counts[i] - cal.bias[i]; };
    const float x = corrected(AX), y = corrected(AY), z = corrected(AZ);
    constexpr float degrees = 57.29578f;
    const float accelRoll = std::atan2(y, z) * degrees;
    const float accelPitch = std::atan2(-x, std::sqrt(y*y + z*z)) * degrees;
    // Re-anchor to gravity after a gap instead of integrating stale rates.
    constexpr float tau = 0.5f;
    const float weight = initialized && dt > 0 && dt < 0.1f ? tau / (tau + dt) : 0;
    roll = weight * (roll + corrected(GX) / countsPerDps * dt) + (1-weight) * accelRoll;
    pitch = weight * (pitch + corrected(GY) / countsPerDps * dt) + (1-weight) * accelPitch;
    initialized = true;
  }
};
} // namespace imu
