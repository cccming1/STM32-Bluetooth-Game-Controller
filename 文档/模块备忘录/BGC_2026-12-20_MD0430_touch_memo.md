# BGC 4.3 寸触摸屏备忘录（ATK-MD0430）

日期：2026-12-20

## 已验证的结果

正点原子 STM32F103ZET6 精英板驱动 ATK-MD0430 显示 800×480 横屏手柄界面，用户已确认横屏界面可用，JUMP、FIRE 等触摸按键能正常操作。

## 接线

断电后把屏幕插到精英板的 TFTLCD 排座，对齐方向，不需要另外接线。

| 屏幕信号 | 精英板引脚 |
|---|---|
| CS | PG12（FSMC Bank4） |
| RS | PG0（A10） |
| WR / RD | PD5 / PD4 |
| 背光 BL | PB0 |
| D0–D3 | PD14、PD15、PD0、PD1 |
| D4–D12 | PE7–PE15 |
| D13–D15 | PD8、PD9、PD10 |
| 触摸 SCL | PB1 |
| 触摸 SDA | PF9 |
| 触摸 INT | PF10 |
| 触摸 RESET | PF11 |

这些引脚由驱动自己配置，.ioc 的引脚图上看不到。以后修改 .ioc 时不要把它们分给别的外设，也不要再添加一套 FSMC 初始化。

## 工作方式

显示和触摸是两条独立的通道：

| 部分 | 通信方式 | 说明 |
|---|---|---|
| 显示 | FSMC 16 位并口 | 颜色格式 RGB565 |
| 触摸 GT911 | 软件 I²C | 最多 5 个触点，地址 0x14 或 0x5D |

屏幕设为横屏后，触摸芯片仍返回竖屏 480×800 的坐标，需要转换：

```c
*x=raw_y;*y=(uint16_t)(479U-raw_x);return 1;
```

转换函数是 controller_layout.h 中的 Controller_MapTouch()。

## 工程文件

```text
Core/Src/Screen/screen.c  screen.h              初始化和主循环入口
Core/Src/Screen/atk_md0430.c  .h                屏幕驱动和基本绘图
Core/Src/Screen/atk_md0430_fsmc.c  .h           并口引脚和时序
Core/Src/Screen/screen_touch.c  .h              触摸读取
Core/Src/Screen/controller_ui.c  .h             手柄界面、按键、ZERO、暂停
Core/Src/Screen/controller_draw.c  .h           文字和圆角矩形
Core/Src/Screen/controller_layout.h             触摸坐标转换
Core/Src/Screen/screen_config.h                 触摸和日志开关
```

screen_tiles.c 是早期的六格测试页，现在不使用。

main.c 的 USER CODE BEGIN Includes 区域加入 `#include "Screen/screen.h"`。

### 主要函数

| 函数 | 作用 |
|---|---|
| Screen_Init() | 初始化屏幕和触摸，画出界面 |
| Screen_Update() | 放在主循环，读取触摸并更新界面 |
| ScreenTouch_Read(points, &count) | 读取触点，HAL_BUSY 表示没有新数据 |
| ControllerUI_Buttons() | 当前按下的键：JUMP=1，FIRE=2 |
| ControllerUI_IsPaused() | 是否暂停 |

ScreenTouch_Read() 返回 HAL_BUSY 不等于松手，不能直接清除按键。程序在读取出错或超过 250ms 没有新数据时才清除。

## main.c 中的使用位置

屏幕初始化会阻塞几秒，所以放在姿态和蓝牙之前：

```c
(void)Screen_Init();
```

while(1) 中反复调用：

```c
Screen_Update();
```

判断按键的写法：

```c
uint8_t buttons = ControllerUI_Buttons();
if (buttons & CONTROLLER_JUMP) { /* 跳跃 */ }
if (buttons & CONTROLLER_FIRE) { /* 射击 */ }
```

未归零、暂停或姿态无效时，ControllerUI_Buttons() 返回 0。屏幕边框仍会变白，这是正常的。

## 常用绘图

填充矩形，参数为左上角 x、y、宽、高、颜色：

```c
Screen_LCD_FastFill(100, 100, 200, 50, UI_CYAN);
```

写文字，scale 是放大倍数，后两个颜色是文字色和背景色：

```c
ControllerDraw_Text(18, 12, "MOTIONPAD", 3, UI_WHITE, UI_BG);
```

| 颜色 | RGB565 |
|---|---|
| UI_BG 深色背景 | 0x0022 |
| UI_CYAN 青色 | 0x07FF |
| UI_PINK 玫红 | 0xF819 |
| UI_WHITE 白色 | 0xFFFF |
| UI_MUTED 灰色 | 0x8432 |

字库只有英文、数字和符号，不能显示中文。

刷新时只重画变化的部分，不要在主循环里整屏重画。当前 CPU 为 8MHz，大面积绘制会拖慢姿态读取。

## 排查顺序

1. 断电后检查屏幕是否插到底、有没有错位。
2. 背光亮但白屏：背光亮不代表驱动成功，先查排座接触和供电。
3. 完全没有界面：把 screen_config.h 中的 SCREEN_UART_LOG_ENABLED 改为 1，重新编译下载，用 USART1 看日志。驱动只接受 LCD id 为 0x5510 或 0x9806。
4. 显示 TOUCH UNAVAILABLE：触摸芯片没有应答，检查排座接触，以及 PB1、PF9、PF10、PF11 是否被占用。
5. 触摸位置不对：检查 Controller_MapTouch() 和屏幕方向是否一致。
6. 按键边框变白但游戏没反应：先点 ZERO，并确认没有暂停。

这块屏幕在 Somnia 工程中读到的型号是 LCD id=0x9806、触摸 pid=911。本工程默认关闭屏幕日志，没有单独记录。

尚未测量触摸延迟、刷新帧率和功耗。
