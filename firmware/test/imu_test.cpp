#include "imu.h"
#include <cassert>
#include <cstdio>

int main() {
  using namespace imu;
  const uint8_t bytes[] = {0xff,0xff, 0,1, 0x40,0, 12,34, 0x80,0, 0,2, 0x7f,0xff};
  const auto decoded = decode(bytes);
  assert(decoded.counts[AX] == -1 && decoded.counts[AZ] == 16384);
  assert(decoded.counts[GX] == -32768 && decoded.counts[GZ] == 32767);

  Calibration cal;
  Raw flat{{100, -50, 16584, 10, -20, 30}};
  assert(cal.add(flat));
  Raw moving = flat;
  moving.counts[GZ] += 500;
  assert(!cal.add(moving) && cal.n == 0);
  assert(!cal.add(Raw{}));
  for (int i = 0; i < Calibration::samples; ++i) assert(cal.add(flat));
  assert(cal.bias[AZ] == 200 && cal.bias[GY] == -20);

  Tilt tilt;
  tilt.update(flat, cal, 0.01f);
  assert(tilt.roll == 0 && tilt.pitch == 0);
  Raw turning = flat;
  turning.counts[GX] += 13100;
  turning.counts[GY] -= 13100;
  tilt.update(turning, cal, 0.01f);
  assert(std::fabs(tilt.roll - 0.98f) < 0.01f);
  assert(std::fabs(tilt.pitch + 0.98f) < 0.01f);
  for (int i = 0; i < 300; ++i) tilt.update(flat, cal, 0.01f);
  assert(std::fabs(tilt.roll) < 0.01f);
  tilt.update(Raw{{-8092,-50,14389,10,-20,30}}, cal, 0.2f);
  assert(std::fabs(tilt.pitch - 30) < 0.01f);
  tilt.update(Raw{{100,-8242,14389,10,-20,30}}, cal, 0.2f);
  assert(std::fabs(tilt.roll + 30) < 0.01f);
  std::puts("IMU tests passed");
}
