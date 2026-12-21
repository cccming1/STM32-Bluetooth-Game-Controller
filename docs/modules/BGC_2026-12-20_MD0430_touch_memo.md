# BGC 4.3-inch Touchscreen Notes: ATK-MD0430

Date: 2026-12-20.

## Verified behavior

The STM32F103ZET6 Elite board drives the ATK-MD0430 as an 800x480 landscape
controller. The user confirmed the display and JUMP/FIRE touch controls work.

## Wiring

Disconnect power, then insert the panel into the Elite board TFTLCD header with
the correct orientation. No separate jumper wiring is needed.

| Display signal | Elite board pins |
|---|---|
| CS | PG12, FSMC Bank4 |
| RS | PG0, A10 |
| WR / RD | PD5 / PD4 |
| Backlight BL | PB0 |
| D0-D3 | PD14, PD15, PD0, PD1 |
| D4-D12 | PE7-PE15 |
| D13-D15 | PD8, PD9, PD10 |
| Touch SCL | PB1 |
| Touch SDA | PF9 |
| Touch INT | PF10 |
| Touch RESET | PF11 |

The driver configures these pins; they may look unassigned in CubeMX. Do not reuse
them for other peripherals or add a second FSMC initializer.

## Display and touch channels

| Component | Interface | Format |
|---|---|---|
| LCD | FSMC 16-bit parallel | RGB565 |
| GT911 touch | Software I2C | Up to five contacts; address 0x14 or 0x5D |

Touch coordinates remain native portrait 480x800 even when the display is landscape.
`Controller_MapTouch()` in `controller_layout.h` applies:

```c
*x=raw_y;*y=(uint16_t)(479U-raw_x);return 1;
```

## Source and APIs

| Source under `Core/Src/Screen/` | Responsibility |
|---|---|
| `screen.c`, `.h` | Initialization and main-loop entry |
| `atk_md0430.c`, `.h` | LCD driver and drawing primitives |
| `atk_md0430_fsmc.c`, `.h` | Parallel bus pins and timing |
| `screen_touch.c`, `.h` | Touch acquisition |
| `controller_ui.c`, `.h` | Controller UI, actions, ZERO, pause |
| `controller_draw.c`, `.h` | Text and rounded rectangles |
| `controller_layout.h` | Coordinate transform |
| `screen_config.h` | Touch/logging switches |

`screen_tiles.c` is an unused early six-tile bring-up screen. Include
`Screen/screen.h` in the user include section of `main.c`.

| API | Purpose |
|---|---|
| `Screen_Init()` | Initialize LCD/touch and draw the UI |
| `Screen_Update()` | Read touch and update the UI in the main loop |
| `ScreenTouch_Read(points, &count)` | Read contacts; HAL_BUSY means no new sample |
| `ControllerUI_Buttons()` | Effective held bits: JUMP=1, FIRE=2 |
| `ControllerUI_IsPaused()` | Current pause state |

HAL_BUSY does not mean released. Clear held actions only on a read error or after
250ms without fresh touch data.

## Integration and drawing

Screen startup blocks for several seconds; initialize it before the IMU and BLE:

```c
(void)Screen_Init();
```

Call `Screen_Update()` repeatedly inside `while (1)`. Example action handling:

```c
uint8_t buttons = ControllerUI_Buttons();
if (buttons & CONTROLLER_JUMP) { /* Jump */ }
if (buttons & CONTROLLER_FIRE) { /* Fire */ }
```

Before calibration, while paused, or with invalid pose, buttons return zero even
though the pad border still turns white for physical touch feedback.

Fill a rectangle using x, y, width, height, and color:

```c
Screen_LCD_FastFill(100, 100, 200, 50, UI_CYAN);
```

Draw text using a scale factor, foreground, and background:

```c
ControllerDraw_Text(18, 12, "MOTIONPAD", 3, UI_WHITE, UI_BG);
```

| Color | RGB565 |
|---|---|
| UI_BG, dark background | 0x0022 |
| UI_CYAN | 0x07FF |
| UI_PINK | 0xF819 |
| UI_WHITE | 0xFFFF |
| UI_MUTED, gray | 0x8432 |

The UI font contains ASCII letters, digits, and symbols only. Redraw changed
regions rather than the full screen each loop; large redraws delay IMU polling
on the 8MHz CPU.

## Troubleshooting

1. With power off, check header seating and orientation.
2. A lit backlight does not prove LCD initialization succeeded; check contact and power.
3. For no UI, set `SCREEN_UART_LOG_ENABLED=1`, rebuild, and inspect USART1 logs.
   Accepted LCD IDs are 0x5510 and 0x9806.
4. TOUCH UNAVAILABLE means the touch controller did not respond; inspect the
   header and possible conflicts on PB1, PF9, PF10, and PF11.
5. Incorrect touch position: verify `Controller_MapTouch()` matches display orientation.
6. White pad borders without game actions: calibrate with ZERO and ensure not paused.

The same panel previously reported LCD ID 0x9806 and touch PID 911 in the source
hardware project. Screen logging is disabled here by default, so these IDs were
not separately recorded in this project. Touch latency, refresh rate, and power
consumption have not been measured.
