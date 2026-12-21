# macOS BLE UART Terminal

This terminal tests the ATK-BLE02 transparent UART service. It does not create a
traditional `/dev/cu.*` serial device. 115200 baud applies to the MCU-to-module
UART; the computer's BLE connection has no baud-rate setting.

1. Power the board and wait for BLE READY. Disconnect other BLE clients first.
2. Double-click `launch_ble_terminal.command` in Finder and run it in Terminal.
   Allow Terminal to access Bluetooth when prompted.
3. Select the module number from the scan list. Confirm by proximity or power
   cycling if necessary. The script verifies service/characteristic properties
   before transmitting; a mismatch sends no text.
4. After `CONNECTED; notifications subscribed`, enter `HI`. Expect `[RX] PONG`.
5. `HELLO` also returns PONG. Use `/quit` to exit. Restart after disconnection.

From STABLE8-R3 onward, `STATUS`, `EVENT`, `STREAM`, and `STOP` expose controller
inputs. See `Core/Src/Link/README.md`. Every new connection starts silent, so send
a mode command again. IMU logs remain on wired USART1 only.

If permission is denied, allow Terminal in System Settings > Privacy & Security
> Bluetooth and restart the tool. If no device appears, check system Bluetooth,
power, and other connected clients. For a GATT mismatch, retain the printed
service/characteristic list and compare it to the actual module.

The script uses the complete service UUID ending in `0100406E`, Notify UUID ending
in `0300406E`, and Write UUID ending in `0200406E`. It changes no persistent module
settings and performs no factory reset. Earlier comments referring to MW579D are
legacy names; the user identified this hardware as ATK-BLE02.

Syntax, fragmented UTF-8 parsing, and terminal-control escaping have been checked.
The user confirmed HI/PONG on hardware; wireless latency remains unmeasured.
Dependencies are installed into a local `.venv` on first launch using
`requirements.txt`. Recreate the environment on another computer rather than
copying it. System Python packages are not modified.

Bleak reference: https://bleak.readthedocs.io/en/latest/usage.html
