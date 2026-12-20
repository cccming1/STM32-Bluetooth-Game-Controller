# Bluetooth Game Controller

很久没打开这个项目，先看 **[项目复盘](文档/项目复盘.md)**。

当前协同入口：**[PROJECT_STATUS.md](文档/PROJECT_STATUS.md)**；操作历史：[DEVELOPMENT_LOG.md](文档/DEVELOPMENT_LOG.md)。

## 文件夹说明

| 位置 | 内容 |
|---|---|
| `网页/森林快跑游戏/` | 网页游戏，双击里面的 **启动森林快跑.command**；含概念图 |
| `网页/手柄测试页/` | 手柄连接测试，双击里面的 **启动手柄测试页.command** |
| `网页/公用/` | 上面两个网页共用的连接代码和本机服务 |
| `蓝牙终端/` | 蓝牙文字调试，双击里面的 **启动蓝牙终端.command** |
| `文档/` | 项目复盘、开发日志、当前进度与交接、字体许可；`模块备忘录/` 是姿态、蓝牙、触摸屏的接线和用法 |
| `固件/` | 编译好的 STABLE8-R4，可直接烧录 |
| `自动测试/` | 固件编译检查和各模块测试 |
| `Core/` `Drivers/` `Debug/` 及根目录其他文件 | CubeIDE 工程，**不要移动或改名** |

STM32F103ZET6 motion controller with ATK-MD0430/GT911 TFT, ATK-MS6DSV IMU
and ATK-BLE02 BLE UART module. Independent from the Somnia source project.

## Landscape controller

800x480 landscape UI: cyan A/JUMP pad on the left, magenta B/FIRE on the right,
gravity-based circular tilt indicator in the middle, BLE link state and PAUSE/RESUME above.
No direction keys; movement uses tilt. Tilt/buttons are sent over BLE as text
(Core/Src/Link/README.md) and read directly by the Chrome pages in 网页/, without a PC bridge.

Each hardware boot allows one successful ZERO capture. Hold the controller steady
in its neutral grip and tap ZERO, then hold still while AVERAGING for about 1s
(longer immediately after boot). On success the button disappears for this boot,
and the central attitude group moves down to center between the action pads.
Failed/stale-sample attempts keep ZERO available. Restart the MCU to choose another
neutral. There is no flash write. Reinitializing IMU/UI cannot unlock calibration.

Pad touch states support simultaneous JUMP/FIRE. Feedback is shown while held;
actions are suppressed before calibration, while paused, on stale IMU data, or
on touch errors/timeouts. ControllerUI_Buttons and ControllerUI_IsPaused expose
local state for a future game protocol. PAUSE currently controls local state only.
BLE status reflects driver ready + historical STA level, not PC application ACK.

## Build / test

1. Right-click this project in CubeIDE -> Refresh, then Project -> Build Project.
2. Download through ST-Link/SWD; open USART1 at 115200 8N1, reset to capture IMU logs.
3. Check landscape screen and touch alignment, ZERO once, then press both pads.
4. IMU runs at configured SFLP 15Hz with accel/gyro at 30Hz, prints up to 10Hz. Screen/BLE UART logs stay muted.

Host checks: `python3 自动测试/check_build.py`, `python3 自动测试/test_imu_host.py`,
`python3 自动测试/test_ble_host.py`, `python3 自动测试/test_link_host.py`,
`python3 自动测试/test_controller_host.py`. The last produces framebuffer PPM previews
and validates UI bounds and input state; it does not emulate physical LCD/I2C timing.

Clock is restored to the original generated HSI 8MHz baseline. The experimental
AppClock_Init hook is disabled: main.c does not call it. The unused helper is retained
for history only. No external crystal, UART pin or .ioc changes are needed.
SFLP is conservatively 15Hz with accel/gyro at 30Hz. Latest-frame processing and FIFO recovery remain enabled.
Current hardware results and open checks are in 文档/PROJECT_STATUS.md.
See Core/Src/Screen/README.md and Core/Src/IMU/README.md for details.
Development changes and physical results are tracked in 文档/DEVELOPMENT_LOG.md.

Current marker: IMU FW: STABLE8-R4 CPU=8MHz. ZERO averaging now asks for 1-3s
of stillness. BLE READY means the module is initialized and awaiting a wireless
link; CONNECTED requires the link indication. Capture is still once per boot.
