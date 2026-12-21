# Landscape controller display and touch

ATK-MD0430 / GT911, Elite STM32F103ZET6 TFTLCD socket, RGB565.
LCD/FSMC/touch base came from the user-authorized Somnia firmware; vendor notices
are preserved. Controller UI code is local to this independent project.

screen.c selects vendor DISP_DIR_90 (800x480). Font/clear/image clipping in the
vendor driver now follows runtime width/height. The native panel dimensions remain
480x800. GT911 continues returning raw 480x800; controller_layout.h maps native
(raw_x,raw_y) to (raw_y,479-raw_x), matching MV+MX. Verify orientation on hardware.

TFT pins owned by the driver (not shown as assigned in CubeMX):
PG12 CS, PG0 RS/A10, PD5 WR, PD4 RD, PB0 backlight;
data PD14/15/0/1, PE7..15, PD8..10.
Touch PB1 SCL, PF9 SDA, PF10 INT, PF11 RESET.
PC6/PC7 remain IMU; PB10/PB11 and PA4/PA15 remain BLE.
Do not add a second FSMC initializer. Current runtime uses internal HSI at 8MHz; the earlier 64MHz experiment was reverted.

controller_ui.c draws two neon pads, a central circular attitude indicator,
Bluetooth status and local PAUSE/RESUME. ZERO appears only before IMU_IsZeroed.
After successful IMU_Zero, its hit region is removed and the center group moves
56px downward, filling the middle of the action area. Pressing old ZERO coordinates
cannot recalibrate. Calibration is locked in the IMU API as well as the UI.

Both pads can be held simultaneously. Utility actions are edge-triggered.
Touch errors clear actions; no new touch sample for 250ms clears held states.
HAL_BUSY alone is not treated as a release. IMU invalid/paused/not-calibrated
states suppress ControllerUI_Buttons. Effective inputs are sent through the text protocol in Core/Src/Link.

Static shapes are drawn once; dynamic dot erases only its old patch and restores
crosshair lines. Numeric text uses a small RGB565 row buffer, not a framebuffer.
No full-screen redraw on each loop. controller_font.c contains an 8x16 bold ASCII
atlas derived from DejaVu Sans Mono Bold; license in docs/fonts/LICENSE_DEJAVU.

USART1 screen logging remains disabled with SCREEN_UART_LOG_ENABLED=0.
screen_tiles.c/.h remain unused historical bring-up files, not the default UI.

Tests: tests/test_controller_host.py uses the actual UI/drawing code against an
800x480 framebuffer. It checks bounds, transform, simultaneous pads, failed/successful
ZERO, disappearing hit target, recentering, pause and error/stale input releases.
Physical latency, actual multi-touch frames and display scan direction still need
board verification. PREVIEW BLE CONNECTED is simulated, not a real PC connection.

## Motion response update

The center shows TILT X/Y gravity-based inclination, matching the dot, instead of
using Euler roll/pitch for the dot. It supports all tilt azimuths and removes the
old 30-degree edge clamp. A 1-degree visual dead zone and smooth nonlinear radius
reduce near-center jitter. At >=175 degrees inclination the azimuth is ill-defined;
title becomes FLIPPED with a pink dot, rather than inventing a direction. Pure yaw
is intentionally not a tilt control input. Actual sensor angles remain in serial.

ZERO now displays HOLD STILL / AVERAGING during asynchronous quaternion averaging.
Only success locks and hides it; failed requests can be retried. The dot and text
refresh scheduling target is 20Hz, using existing local updates. No wiring change.

Throughput correction: UI scheduling is again at most 10Hz. Earlier 20Hz notes
are superseded. FIFO reading/pose conversion is prioritized before UI servicing.

## Clock rollback during connection diagnosis

After the user reported both modules failing with the clock-change build, the
AppClock_Init call was removed. Runtime is now back to the generated HSI 8MHz
baseline. Earlier 64MHz notes are superseded. The 30Hz/latest-frame/FIFO recovery
changes remain. Actual reconnect and sustained throughput still require hardware
verification; the new report has not established the exact failing stage yet.

## STABLE8-R2 draw load and status correction

Runtime HSI stays 8MHz; local GCC O2 optimizes hot UI/touch paths. Starting/canceling
an average now redraws only ZERO's 216x72 button, not the entire 232x386 center.
Only successful calibration redraws/recenters the whole center once. BLE INIT,
BLE READY, CONNECTED and BLE ERROR are distinct. No fake CONNECTED state is used.
SFLP is 15Hz and UI/serial scheduling targets remain at most 10Hz.
