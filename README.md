# Zephyr Environment Monitor

[![CI](https://github.com/AttiaBatool79/zephyr-env-monitor/actions/workflows/ci.yml/badge.svg)](https://github.com/AttiaBatool79/zephyr-env-monitor/actions/workflows/ci.yml)

A small **Zephyr RTOS** application that monitors temperature and humidity, smooths the readings with a moving-average filter, raises a temperature alarm with **hysteresis**, and can be controlled at runtime through **Zephyr shell commands**. The logic is covered by **Ztest unit tests** that run with **Twister** in **GitHub Actions CI** on every push.

It runs on Zephyr's `native_sim` board, so it builds and runs on a Linux PC (or WSL2) without hardware. The sensor is simulated for now.

## Features

- Periodic sampling (1 s) in the main thread
- **Fixed-point** values (milli-°C, milli-%) instead of floats
- **Moving-average filter** with a fixed-size ring buffer (no dynamic memory)
- **Threshold alarm with hysteresis**: no on/off chattering near the limit
- **Thread-safe shared state**: the sampling loop and the shell thread share data through a `k_mutex`, and the shell works on a snapshot
- **Shell commands** to read status and change alarm settings with input validation
- **Unit tests** (Ztest) for the filter and the alarm, including edge cases
- **CI** with GitHub Actions: builds the app and runs Twister on every push and pull request

## Architecture

```mermaid
flowchart LR
    S[Simulated sensor<br/>sim_sensor.c] --> F[Moving average<br/>moving_avg.c]
    F --> A[Hysteresis alarm<br/>alarm.c]
    A --> ST[(Shared state<br/>k_mutex)]
    F --> ST
    ST --> L[Logging]
    SH[Shell thread<br/>envmon commands] <--> ST
```

`moving_avg.c` and `alarm.c` are plain C with no Zephyr dependency, so they are unit-tested directly.

## Shell commands

| Command | Description |
| --- | --- |
| `envmon status` | Latest raw and filtered readings, and the alarm state |
| `envmon threshold <C>` | Set the alarm threshold, 0 to 80 °C |
| `envmon hysteresis <C>` | Set the alarm hysteresis, 0 to 10 °C |

Example session:

```
uart:~$ envmon status
Samples:     35
Temperature: 33.05 C (raw 32.14 C)
Humidity:    41.41 % (raw 42.20 %)
Alarm:       ON (on at 30 C, off below 29.00 C)
uart:~$ envmon threshold 25
Alarm threshold set to 25 C
uart:~$ envmon hysteresis 2
Alarm hysteresis set to 2 C
uart:~$ envmon threshold abc
Enter a whole number from 0 to 80
```

With threshold 25 °C and hysteresis 2 °C, the alarm turns on at 25 °C and clears only below 23 °C.

## Unit tests

| Suite | Tests |
| --- | --- |
| `moving_avg` | Rejects invalid window sizes, partial window, full window drops the oldest sample, negative values, constant input |
| `alarm` | Starts off, turns on at the exact threshold, stays on inside the hysteresis band, turns off below the band, no chattering near the threshold, configure keeps the state and clamps negative hysteresis |

11 test cases, all passing on `native_sim/native/64`.

## Repository layout

```
west.yml                    West manifest (Zephyr v4.2.0)
app/
  CMakeLists.txt
  prj.conf                  Logging and shell configuration
  src/
    main.c                  Sampling loop and shell commands
    sim_sensor.c/.h         Simulated temperature / humidity sensor
    moving_avg.c/.h         Fixed-size moving-average filter
    alarm.c/.h              Threshold alarm with hysteresis
tests/
  unit/                     Ztest suites for moving_avg and alarm
.github/workflows/ci.yml    Build and Twister in GitHub Actions
```

## Getting started (Ubuntu or WSL2)

```bash
# Host tools
sudo apt install --no-install-recommends -y git cmake ninja-build gperf ccache \
  device-tree-compiler python3-venv python3-pip gcc gcc-multilib g++-multilib

# Workspace
mkdir -p ~/envmon-ws && cd ~/envmon-ws
python3 -m venv .venv && source .venv/bin/activate
pip install west
git clone https://github.com/AttiaBatool79/zephyr-env-monitor.git
west init -l zephyr-env-monitor
west update
west zephyr-export
pip install -r zephyr/scripts/requirements-base.txt \
            -r zephyr/scripts/requirements-build-test.txt \
            -r zephyr/scripts/requirements-run-test.txt

# native_sim uses the host compiler, no Zephyr SDK needed
export ZEPHYR_TOOLCHAIN_VARIANT=host
```

### Build and run the app

```bash
west build -p always -b native_sim/native/64 zephyr-env-monitor/app -d build/app
./build/app/zephyr/zephyr.exe
```

Type shell commands at the `uart:~$` prompt. Press `Ctrl+C` to stop.

### Run the unit tests

```bash
west twister -T zephyr-env-monitor/tests -p native_sim/native/64 -O twister-out
```

## Roadmap

- [x] Simulated sensor, moving-average filter and logging
- [x] Threshold alarm with hysteresis
- [x] Shell commands with input validation
- [x] Ztest unit tests and Twister
- [x] GitHub Actions CI
- [ ] Use the Zephyr sensor API with a real sensor (for example SHT31 or BME280 over I2C)
- [ ] Run on a real board (for example nRF52840 or ESP32-S3)
- [ ] Save alarm settings to flash with the Zephyr settings subsystem
- [ ] Publish readings over BLE or MQTT

## Tech stack

C, Zephyr RTOS 4.2, Kconfig, CMake, west, Zephyr shell and logging, Ztest, Twister, GitHub Actions, Linux / WSL2

## Author

Attia Batool, Embedded Systems Engineer
[GitHub](https://github.com/AttiaBatool79) · [LinkedIn](https://www.linkedin.com/in/attia-batool-engineer)
