# 手柄测试页（Chrome 直连手柄）

双击本目录“启动手柄测试页.command”，会在本机开启 http://localhost:8765 并用 Chrome 打开测试页。测试时保持该窗口打开。

- `../公用/controller.js`：Web Bluetooth 连接、文字行解析、断线和超时处理，测试页与游戏共用。
- `test.html`：连接测试页，逐步显示连接到哪一步，并显示倾斜、按键和收发记录。
- `../公用/serve_web.py`：仅本机可访问的静态服务，不缓存网页；`open_page.sh`：两个启动文件共用的启动步骤。

连接流程：选择设备 → 连接 → 订阅 Notify → 发 HI 等 PONG → 发 STREAM。数据格式见 `Core/Src/Link/README.md`。
STREAM 模式下超过 500ms 没有有效状态行，`controller.js` 把状态恢复为全部松开并触发 `stale`；断线时触发 `disconnected`。EVENT 模式没有新数据属于正常，不触发超时。

- 只支持 Chrome 等带 Web Bluetooth 的浏览器，Safari 不支持。首次使用需允许 Chrome 访问蓝牙（系统设置 → 隐私与安全性 → 蓝牙）。
- 手柄同一时间只能连一个程序，先关闭蓝牙终端和 LightBlue。
- 必须由用户点击按钮并在弹窗里选设备，网页不能自动连接。
- 三个文件夹（森林快跑游戏、手柄测试页、公用）要放在一起，不要单独移走。
