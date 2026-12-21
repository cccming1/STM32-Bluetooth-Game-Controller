# BLE Controller Text Protocol

ATK-BLE02 provides transparent UART transport for text commands. Every connection
starts silent. Disconnection stops output; send a mode command after reconnecting.

| Command (case-insensitive) | Behavior |
|---|---|
| `HI` / `HELLO` | Reply `PONG`, handled by `ble.c` |
| `STATUS` | Send one current state line |
| `EVENT` | Send current state, then only on J/F/P/R changes; tilt alone sends nothing |
| `STREAM` | Send about every 100ms, plus immediate lines on J/F/P/R changes |
| `STOP` | Stop automatic output |

Example state: `X+012Y-005J1F0P0R1`.

- X/Y: signed integer degrees, from the same tilt calculation as screen TILT X/Y.
  Invalid attitude reports +000. These are not USART1 Euler Roll/Pitch values.
- J/F: effective JUMP/FIRE state. Before calibration, while paused, or with invalid
  IMU data, firmware forces them to 0; touch feedback can still turn the pad border white.
- P: 1 means paused. R: 1 means calibrated with a valid current pose.

Acknowledgements are `OK EVENT`, `OK STREAM`, and `OK STOP`; unknown commands
receive `ERR UNKNOWN CMD`. State lines and these replies occupy exactly 20 bytes,
including CRLF; replies are space-padded. This matches the default module packet
length to avoid the default approximately 100ms UART packing wait. Actual wireless
latency has not been measured. PONG remains 6 bytes: sending HI during STREAM can
shift module packet alignment, so avoid it during latency measurements.

The debugging format has no sequence number or application checksum. Failed sends
retry after 50ms. `BLE_Send` success means data reached the module UART, not that
the computer received it. Host test: `python3 tests/test_link_host.py`.
