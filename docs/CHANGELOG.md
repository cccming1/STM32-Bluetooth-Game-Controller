# Changelog

## 2026-12-21 - English repository localization

- Renamed documentation, firmware, web, test, and BLE terminal directories to English.
- Translated README files, module notes, vendor driver comments, browser UI text,
  terminal messages, and browser test assertions; retained vendor attribution.
- Updated relative imports, URLs, launchers, license references, and source checksums.
- Re-rendered all three visual concepts from their source canvas with English HUD labels.
- Retained the privacy exclusions for local logs, debug symbols, and launch configuration.
- Verified that executable C tokens and the archived STABLE8-R4 HEX image are unchanged.

Validation: complete firmware build (34 sources, no compiler/link diagnostics),
IMU/BLE/link/controller host tests, BLE terminal parser self-test, 23 game-rule
checks, 37 browser UI checks, and both macOS web launcher integration checks passed.
The firmware was not reflashed and no new physical Bluetooth test was performed.
