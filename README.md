# Two-wheeled self-balancing robot

An ESP32 robotics project for learning how a two-wheeled robot senses its tilt and eventually balances. Development starts with repeatable measurements on the bench. Each milestone connects a physical observation to the code or design that explains it.

**Current milestone — verify the IMU on hardware.** The firmware builds and the host tests pass. The last bench run encountered repeated ESP32 brownout resets before sensor detection. Live readings and angle accuracy remain unverified.

## Roadmap

| Stage | Status | Evidence or next check |
| --- | --- | --- |
| Sensor firmware | Implemented | MPU6050 identity check, stationary calibration, six raw channels and complementary-filter roll and pitch |
| Bench validation | Blocked by brownouts | Confirm stable startup, check readings at rest and compare angles with a known tilt |
| Mechanical and electrical integration | Planned | Document the chassis, sensor orientation, drivetrain and power design |
| Simulation | Planned | Model the robot and compare predictions with measurements |
| Motion and balance | Planned | Verify motor direction and response, then implement and tune closed-loop balance control |

Motor control and PID are outside the current firmware.

## Hardware

The confirmed bench wiring uses an ESP32 development board and a GY-521 module with an MPU6050 accelerometer and gyroscope.

| GY-521 | ESP32 connection |
| --- | --- |
| VCC / GND | 3.3 V / GND |
| SDA / SCL | GPIO 21 / GPIO 22 |
| AD0 | Low or open |
| INT | Unconnected |

## Software

[PlatformIO](https://platformio.org/) builds Arduino C++ for the `esp32dev` environment. Arduino's `Wire` library handles I²C. The gyro tracks quick rotations and the accelerometer provides a gravity reference to limit drift. See the [bench guide](firmware/README.md) for calibration, limitations and host tests.

## Getting started

Open the repository root in VS Code and install the recommended PlatformIO IDE extension. Allow its first-time setup to finish. The [workspace tasks](.vscode/tasks.json) run in `firmware/`. Windows tasks use PlatformIO IDE's default installation under your user profile. On macOS and Linux, make `pio` available on VS Code's PATH.

1. Press **Ctrl+Shift+B** to build. No board is required.
2. To flash a board, close any serial monitor, connect the ESP32 by USB and choose **Tasks → Run Task → Firmware: Upload**. This replaces the current sketch.
3. Choose **Tasks → Run Task → Firmware: Monitor**. Keep the module level with +Z up and still for about two seconds after reset. Press **Ctrl+C** to release the port.

For the same operations from the repository root, use a terminal with PlatformIO Core on PATH. Run each command separately.

```sh
pio run --project-dir firmware
pio run --project-dir firmware --target upload
pio device monitor --baud 115200
```

If auto-detection selects the wrong board, run `pio device list`. Supply the desired port with `--upload-port` for upload and `--port` for monitoring.

## Repository guide

| Directory | Purpose |
| --- | --- |
| [firmware](firmware/) | PlatformIO project, IMU code, tests and bench procedure |
| [mechanical](mechanical/) | Chassis, mounts and fabrication files |
| [electronics](electronics/) | Wiring, schematics and electrical design |
| [simulation](simulation/) | Models and reproducible experiments |
| [docs](docs/) | Design decisions and test records |
| [tools](tools/) | Development and analysis utilities |
| [assets](assets/) | Shared photos, diagrams and media |
