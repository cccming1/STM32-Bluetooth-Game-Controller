# STM32 Bluetooth Game Controller

A handheld motion controller built around an STM32F103ZET6, an ATK-MS6DSV IMU,
an ATK-MD0430 / GT911 touchscreen, and an ATK-BLE02 BLE UART module.
Tilt steers the player; touchscreen pads provide jump, fire, and pause.
The companion **Forest Runner** game connects directly from Chrome using Web Bluetooth.
The user has confirmed that the complete hardware-to-game interaction works.

Returning to the project? Start with the [project recap](docs/PROJECT_RECAP.md).
Wiring and usage notes are in [docs/modules](docs/modules/).
Repository updates are recorded in the [changelog](docs/CHANGELOG.md).

## Run the game

1. Power the controller and wait for **BLE READY**.
2. Double-click [launch_forest_runner.command](web/forest-runner/launch_forest_runner.command) on macOS.
3. In Chrome, click **Connect controller** and select the ATK-BLE02.
4. Hold the controller in a comfortable neutral grip, tap **ZERO**, and remain still
   until calibration finishes. Press **A** to start.
5. Tilt to steer, tap A to jump, and hold B to fire. PAUSE / RESUME controls the game.

Keep the launcher terminal open while playing. Only one BLE client can use the
controller at a time; close LightBlue, the BLE terminal, and other test pages first.
The pages need a browser with Web Bluetooth support; use Chrome on this Mac.
No virtual serial port or Python-to-browser bridge is required.

## Repository layout

| Location | Contents |
|---|---|
| `web/forest-runner/` | Game, launcher, and visual concepts |
| `web/controller-test/` | Step-by-step BLE connection and input test page |
| `web/shared/` | Shared BLE client, local web server, and launcher helper |
| `ble-terminal/` | Python BLE UART terminal and macOS launcher |
| `firmware/` | Ready-to-flash STABLE8-R4 HEX image |
| `tests/` | Firmware build checks, host module tests, and headless browser tests |
| `docs/` | Project recap, module notes, source checksums, and font license |
| `Core/`, `Drivers/`, root project files | STM32CubeIDE firmware project; keep these names |

Machine-specific launch configurations, debug ELF files, and private development
logs are excluded from the public repository. CubeIDE generates `Debug/` locally.

## Controller behavior

The 800x480 landscape UI has a cyan A/JUMP pad, a magenta B/FIRE pad, a central
circular tilt indicator, BLE status, and PAUSE / RESUME. No directional pad is used.
The indicator reaches its outer limit at approximately 90 degrees of inclination.

Each MCU boot allows one successful ZERO capture. Hold still for approximately
1-3 seconds. On success the ZERO button disappears and the central indicator moves
down between the pads. Failed requests can be retried; restart the MCU to select
another neutral pose. Calibration is held in RAM and never written to flash.

Both action pads may be held together. Button outputs are suppressed before
calibration, while paused, when IMU data is invalid, or after touch errors/timeouts.
BLE READY means initialization succeeded; CONNECTED reflects the module link pin,
not an application-level delivery acknowledgement.

Tilt and buttons are transmitted as fixed-length text lines. See the
[wire protocol](Core/Src/Link/README.md).

## Firmware build and checks

1. Import the project containing `Bluetooth Game Controller.ioc` into STM32CubeIDE.
2. Refresh the project, then build it before downloading through ST-Link / SWD.
3. Open USART1 at **115200 8N1** and reset. The marker should read
   `IMU FW: STABLE8-R4 CPU=8MHz`.
4. Verify the landscape UI, calibrate once, and test both action pads.

The current clock is internal HSI **8MHz**. The experimental `AppClock_Init` call
is disabled. Accel/gyro run at 30Hz, SFLP at 15Hz, and UI / serial / BLE streaming
are scheduled at about 10Hz. Latest-frame processing and FIFO recovery are enabled.

Run from the repository root:

```sh
python3 tests/check_build.py
python3 tests/test_imu_host.py
python3 tests/test_ble_host.py
python3 tests/test_link_host.py
python3 tests/test_controller_host.py
python3 tests/test_game_host.py
python3 ble-terminal/ble_terminal.py --self-test
```

Host tests use simulated peripherals and do not establish physical bus timing or
wireless latency. R4 hardware evidence includes 10 successful resets out of 10 and
a two-minute continuous IMU run. The user also confirmed real controller gameplay.
Long-duration drift, power consumption, and end-to-end wireless latency remain
unmeasured. See [IMU notes](Core/Src/IMU/README.md) and
[display notes](Core/Src/Screen/README.md) for implementation details.
