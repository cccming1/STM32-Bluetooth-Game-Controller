# BGC 姿态解算模块备忘录（ATK-MS6DSV）

日期：2026-12-20

## 已验证的结果

正点原子 STM32F103ZET6 精英板通过软件 I²C 读取 ATK-MS6DSV（芯片 LSM6DSV16X），串口持续输出 Roll / Pitch / Yaw，屏幕圆点和 Chrome 测试页能跟随手柄倾斜，用户已确认可用。

当前固件 STABLE8-R4 实机测试：连续复位 10 次，10 次都正常启动；连续监听 2 分钟，约 14.5 个姿态/秒，没有中断。

## 接线

断电后按模块丝印接线。

| ATK-MS6DSV | 精英板 |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SCL | PC6 |
| SDA | PC7 |
| SA0 | GND（地址 0x6A） |
| INT | 不接 |

模块自带 I²C 上拉电阻，PC6、PC7 用开漏输出，不加内部上下拉。

官方例程使用 PB10/PB11，和蓝牙冲突，所以本工程改到 PC6/PC7。不要直接搬官方例程的引脚配置。

## 工作方式

姿态由芯片内部的 SFLP 功能算好，STM32 只负责从 FIFO 读取四元数，不需要自己写融合算法。

| 项目 | 当前设置 |
|---|---|
| 芯片 ID（WHO_AM_I） | 0x70 |
| 加速度计 / 陀螺仪 | ±4g / ±2000dps，30Hz |
| SFLP 姿态输出 | 15Hz |
| 读取方式 | 主循环轮询 FIFO，不用中断 |
| 串口输出 | USART1，115200 8N1，最多每 100ms 一行 |

屏幕和游戏用的是 TILT X / TILT Y，根据重力方向计算，不受 Yaw 漂移影响。Yaw 没有磁力计校正，会慢慢漂移，只在串口里显示。

## 工程文件

```text
Core/Src/IMU/imu.c  imu.h            启动、读取、归零、自动恢复
Core/Src/IMU/imu_bus.c  imu_bus.h    PC6/PC7 软件 I²C
Core/Src/IMU/imu_math.c  imu_math.h  四元数换算、滤波、倾斜计算
Core/Src/IMU/lsm6dsv16x_reg.c  .h    ST 官方寄存器驱动，保持原样
```

main.c 的 USER CODE BEGIN Includes 区域加入 `#include "IMU/imu.h"`。

PC6、PC7 在 .ioc 中设为 GPIO Output Open Drain、No pull、初始 High，以后不要分配给其他外设。

### 主要函数

| 函数 | 作用 |
|---|---|
| IMU_Init() | 检查芯片、复位、写入配置 |
| IMU_Update() | 放在主循环，读取新数据；出错时自动重试 |
| IMU_GetSample(&sample) | 取最新姿态，超过 1 秒没有新数据返回 HAL_ERROR |
| IMU_Zero() | 开始归零，需拿稳约 1–3 秒 |
| IMU_IsZeroed() | 是否已经归零 |

### 启动时最关键的一步

发出全局复位后，芯片会短暂不应答，必须等待，不能立刻判为故障：

```c
#define RESET_BOOT_MS 30U    /* no bus traffic while the sensor reboots itself */
#define RESET_TIMEOUT_MS 300U
```

实测芯片复位用时 35ms。旧固件 STABLE8-R3 没有等待，连续复位 10 次全部读不到数据，日志为 `IMU FAIL: reset read`。

## main.c 中的使用位置

在屏幕初始化之后、蓝牙初始化之前调用 IMU_Init()，在 while(1) 中反复调用 IMU_Update()：

```c
(void)Screen_Init();
(void)IMU_Init();
(void)BLE_Init();
```

读取倾斜角的写法：

```c
IMU_Sample sample;
if (IMU_GetSample(&sample) == HAL_OK) {
    float x = sample.tilt_x_deg;
    float y = sample.tilt_y_deg;
    (void)x; (void)y;
}
```

必须先判断返回值，HAL_ERROR 时不要使用里面的角度。

## 归零规则

1. 开机后按自然握姿拿稳，点屏幕上的 ZERO。
2. 保持不动约 1–3 秒，程序取一段稳定数据的平均值。
3. 成功后 ZERO 消失，这次开机不能再改，重启后可重新归零。
4. 移动过大或 6 秒内没有成功会取消，可以再点一次。

零点只存在内存里，断电或复位后需要重新归零。

## 正常的串口日志

```text
IMU FW: STABLE8-R4 CPU=8MHz
IMU: MS6DSV PC6=SCL PC7=SDA SA0=GND addr=0x6A
IMU BUS: PC6/SCL=1 PC7/SDA=1 (idle expected 1/1)
IMU: WHO_AM_I=0x70 verified
IMU: sensor reset done in 35ms, retries=0
IMU OK: id=0x70 SFLP=15Hz CPU=8MHz accel=4g gyro=2000dps
IMU t=4172 seq=2 ROLL=82.16 PITCH=5.31 YAW=4.60 FIFO=1 REC=0
```

REC 是队列清空恢复的次数，正常应保持 0 或很少增加。

## 排查顺序

1. 对照丝印检查 VCC→3.3V、GND、SCL→PC6、SDA→PC7、SA0→GND。
2. 看启动标记是否为 STABLE8-R4。R3 有重启后读不到数据的问题。
3. `IMU BUS` 不是 1/1：有一根线被拉低，先查接线和供电。本项目最初 SDA 一直为 0，最后确认是接线问题。
4. `no ACK/read failed at 0x6A`：芯片没有应答，查供电、SDA/SCL 是否接反、SA0 是否接地。
5. 启动失败或通信出错后，固件每 2 秒自动重试；3 秒没有数据会自动重启传感器。一直重试说明接线或供电仍有问题。
6. 屏幕显示 `--.-`：没有有效姿态，看串口日志确定是哪一步。
7. REC 持续增加：主循环太慢，来不及读取。不要先提高采样率，60Hz 曾导致停止输出，已经撤回。

尚未测量角度准确度、长时间漂移，也没有实测传感器掉线后的自动恢复。
