# Prebuilt Firmware

Version: **STABLE8-R4**, flashed and hardware-tested on 2026-12-20.
All 10 consecutive reset tests successfully initialized the IMU.

`BGC_STABLE8-R4.hex` is the ready-to-flash image. The matching debug ELF is kept
locally and excluded from GitHub because it embeds machine-specific paths.

## Flash without compiling

1. Connect ST-Link to the Elite board and power the board.
2. Open STM32CubeProgrammer, select ST-LINK, and click Connect.
3. Open the HEX file and click Download.
4. Disconnect the programmer and reset the MCU. USART1 should report
   `STABLE8-R4` and `IMU OK`.

These files are snapshots and do not update automatically when source changes.
Replace a snapshot only after building and validating the new version; include
the version in its filename. The saved HEX matches the tested flash contents;
this saved HEX file was not separately flashed during the archival step.

HEX SHA-256:
`60583ba28e2b875fe2c841461dea2bdc19012cd31ca214eaaaef021ab8ab4bb2`
