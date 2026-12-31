# MPU6050 bench test

GY-521 on ESP32 Dev Module, with 3.3 V, common ground, SDA on GPIO 21,
SCL on GPIO 22, AD0 low or open and INT unused.

1. Lay the module level with +Z up. Keep it still while it starts.
2. Upload with PlatformIO and open the serial monitor at 115200 baud.
   Press EN once if you missed startup. Each reset recalibrates the sensor.
3. Look for WHO_AM_I=0x68, six bias values after about two seconds,
   then raw counts and angles. A failed read restarts detection and calibration.
4. At rest, expect Axyz roughly [0 0 16384] and Gxyz roughly [0 0 0].
   These are uncorrected counts, so offsets are normal. Roll and pitch
   should be close to zero. If calibration keeps restarting, check level,
   orientation and vibration.
5. Slowly tilt about X by 30 degrees and hold. Roll should settle near
   +30 or -30 degrees. Repeat about Y for pitch. The gyro responds during
   rotation and returns near its resting value while the angle stays tilted.
   Check that both angles return near zero when you lay the board flat.
6. With the module mounted, identify which angle changes when the robot
   leans forward and record its sign. Calibration still requires +Z up.

## How it works

src/main.cpp checks the chip identity and reads a 14-byte block at about
100 Hz. include/imu.h skips the temperature bytes and decodes six signed
values. At the selected ranges, divide accelerometer counts by 16384 for g
and gyroscope counts by 131 for degrees per second.

The first 200 accepted samples estimate offsets in one known pose.
We subtract 1 g from the Z average to retain gravity. This cannot distinguish
a slightly tilted table from sensor bias or correct scale errors.

The complementary filter predicts each angle by adding angular rate times
elapsed seconds. It then nudges that prediction toward the gravity angle
with a 0.5 second time constant. This approximation is for small tilts near
upright. Sustained acceleration can fool it. It does not estimate heading.

[MPU6050 register map](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Register-Map.pdf)

## Host checks

From the project root with a C++ compiler on PATH, run

    g++ -std=c++11 -Wall -Wextra -Werror -Iinclude test/imu_test.cpp -o imu_test.exe
    .\imu_test.exe
