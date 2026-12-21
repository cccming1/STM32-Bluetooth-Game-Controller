# BGC Project Recap

Original recap: 2026-12-20. English repository layout: 2026-12-21.

## What it does

An STM32 Bluetooth motion controller steers a character by tilting and provides
jump and fire pads on a touchscreen. It connects directly to Chrome to play the
companion browser game, **Forest Runner**.

## Start again after a break

1. Power the controller and wait for BLE READY.
2. Double-click `web/forest-runner/launch_forest_runner.command`.
3. Click Connect controller and select ATK-BLE02.
4. Hold a neutral grip, tap ZERO, and wait for the button to disappear.
5. Press A to start.

If connection fails, use `web/controller-test/launch_controller_test.command`
to see which step fails.

## Architecture

```text
MS6DSV IMU ------- software I2C ---+
                                  +-- STM32F103 -- UART -- BLE02 -- BLE -- Chrome
MD0430 touchscreen -- FSMC / I2C --+                                  +-- Input test
                                                                      +-- Forest Runner
```

The firmware runs without an RTOS. After initialization, `main.c` repeatedly calls:

| Function | Responsibility | Source |
|---|---|---|
| `BLE_Update` | Process received BLE UART data | `Core/Src/BLE` |
| `IMU_Update` | Read and process attitude | `Core/Src/IMU` |
| `Screen_Update` | Read touch and refresh UI | `Core/Src/Screen` |
| `ControllerLink_Update` | Send controller state | `Core/Src/Link` |

A line such as `X+012Y-005J1F0P0R1` contains X/Y tilt, jump, fire, pause,
and calibrated/valid status. STREAM sends about 10 lines per second, with extra
lines on button or status changes.

## Files and workflow

- `Core/`: firmware; project-owned implementations mainly live in `Core/Src/`.
- `Drivers/`: ST libraries.
- `Debug/`: locally generated CubeIDE build output, excluded from Git.
- `web/forest-runner/`: game and visual concepts.
- `web/controller-test/`: BLE and input diagnostics.
- `web/shared/`: common browser connection and local server code.
- `ble-terminal/`: command-line BLE diagnostics.
- `firmware/`: prebuilt R4 HEX image.
- `tests/`: build checks and simulated host tests.
- `docs/`: recap, module notes, and font license.

Open the project containing `Bluetooth Game Controller.ioc` in CubeIDE:
Refresh -> Build -> Download. Older local migration backups are not part of the
public repository and should not be used as active development directories.

## Problems encountered

| Problem | Finding | Lesson |
|---|---|---|
| No initial IMU response | Wiring fault | Check wiring before changing software |
| Output stopped at 60Hz | Foreground processing could not keep up at 8MHz | Process the newest frame and retain a conservative 15Hz SFLP rate |
| Both modules failed during the 64MHz experiment | Exact cause was not isolated; change reverted | Change one variable at a time |
| IMU failed after reset | Sensor temporarily stopped acknowledging while rebooting | Allow startup time and retry transient failures |

## Current state

Attitude, touchscreen, BLE, Chrome input testing, and real controller gameplay
have been confirmed working by the user. The stable firmware is STABLE8-R4.
Automated game and firmware tests have passed. Wireless latency, long-duration
operation, and drift have not been quantified. Future tuning should start with
measurement rather than immediately increasing the sample or transmit rate.

## Further reading

- Wiring and API examples: `docs/modules/`.
- Game rules and tuning: `web/forest-runner/README.md`.
- Wire format: `Core/Src/Link/README.md`.
- Ready-to-flash firmware: `firmware/README.md`.

Private development logs, machine-specific debug configuration, and debug ELF
images are intentionally excluded from GitHub.
