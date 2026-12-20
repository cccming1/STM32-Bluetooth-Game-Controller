# Mac 上测试 MW579D 蓝牙透传

本工具是 BLE UART 测试终端，不创建传统 /dev/cu.* 串口。115200 是 STM32 与模块之间的 UART 参数，电脑 BLE 端不设置波特率。

1. 给开发板/模块供电，等屏幕 BLE READY。先断开手机 LightBlue 或其他 BLE 客户端。
2. 在 Finder 双击本目录“启动蓝牙终端.command”，用 macOS Terminal 运行；首次允许终端使用蓝牙。
3. 选择扫描列表中你的模块编号。名称未必是 MW579D，可通过靠近、模块通断电变化确认。工具会在连接后验证服务和特征，匹配失败不发送任何文字。
4. 看到 CONNECTED; notifications subscribed 后，输入 HI 并回车，预期收到 [RX] PONG。
5. 输入 HELLO 也应收到 PONG；输入 /quit 退出。断线后重新启动即可重新订阅。

固件 STABLE8-R3 起可输入 `STATUS`、`EVENT`、`STREAM`、`STOP` 查看手柄操作，格式见 `Core/Src/Link/README.md`。重新连接后需再次输入命令。原有 IMU 日志仍只在有线 USART1 输出。

若权限被拒绝：系统设置 → 隐私与安全性 → 蓝牙 → 允许“终端”，再重新启动工具。
若一直没有设备：检查系统蓝牙开关、供电、其他客户端是否已占用模块。
若服务不匹配：保留工具打印的服务/特征列表，重新核对模块的实际 GATT。

使用历史候选 Service ...0100406E、TX Notify ...0300406E、RX Write ...0200406E 的完整 UUID（见脚本常量），连接后核对 properties；不改变模块名称、波特率、模式或持久参数，不执行恢复出厂。

已做语法、分包/UTF-8及控制字符显示检查；未实测本机无线收发。Bleak 来自隔离虚拟环境，未修改系统 Python。
参考：https://bleak.readthedocs.io/en/latest/usage.html

文件统一位于本工程。依赖环境为同目录`.venv`，首次启动自动创建并按requirements.txt安装；换电脑需重建，不直接复用原机器venv。无需访问Codex目录。
