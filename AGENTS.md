# Working on the two-wheeled balancing robot

This repository spans ESP32 firmware, hardware design, simulation and bench testing. The current milestone is validating the MPU6050. Keep motor actuation and PID out of sensor-only work.

## Engineering practice

- Inspect the working tree, relevant design notes and configuration first. Preserve local edits and keep changes specific to the requested milestone.
- Keep the Git root here and the PlatformIO project in `firmware/`. Prefer existing libraries and conventions. Explain the cost and rationale for new dependencies or hardware changes.
- Record units, coordinate axes, sign conventions and reference poses when they affect a calculation or interface. Distinguish confirmed wiring, measured values and assumptions.
- Keep editable CAD, circuits and models with their discipline. Document how to reproduce generated outputs. Avoid committing caches, local paths or machine-specific serial ports.
- Ask before flashing hardware, enabling actuators, committing or pushing. Keep brownout protection enabled.

## Verification

- Build from the root with `pio run --project-dir firmware`. For changes to IMU math, update and run the [host checks](firmware/README.md#host-checks) from `firmware/`.
- For hardware tests, record the setup, expected result, observation and remaining uncertainty. Passing a build or simulated test does not establish physical performance.
- Review staged, unstaged and untracked changes. Report checks that could not run and why.

## Learning approach

Explain the physics behind each important change in plain language. State a prediction before a bench experiment, then compare it with the observation. For example, during a slow tilt the gyro should respond to motion. Once held still, its rate should return near zero while the estimated angle remains tilted.
