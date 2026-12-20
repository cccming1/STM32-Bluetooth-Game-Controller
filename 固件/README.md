# 编译好的固件

当前版本：**STABLE8-R4**，2026-12-20 已烧进手柄并实机验证（连续复位 10 次，陀螺仪都正常）。

| 文件 | 用途 |
|---|---|
| `BGC_STABLE8-R4.hex` | 直接烧录用这个 |
| `BGC_STABLE8-R4.elf` | 同一份固件，带调试信息 |

## 不编译，直接烧录

1. 用 ST-Link 连接精英板并供电。
2. 打开 STM32CubeProgrammer，选 ST-LINK，点 Connect。
3. 打开 `.hex` 文件，点 Download。
4. 完成后断开连接，按一下复位键。USART1 日志应显示 `STABLE8-R4` 和 `IMU OK`。

这里的文件不会随源码自动更新。改了代码并验证后，再把新版本存进来，文件名写上版本号。

`.hex` 的 SHA-256：`60583ba28e2b875fe2c841461dea2bdc19012cd31ca214eaaaef021ab8ab4bb2`
