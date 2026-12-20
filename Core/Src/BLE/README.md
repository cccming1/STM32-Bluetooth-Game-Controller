# MW579D BLE UART transport

Reused from the user-authorized Somnia firmware; HAL callbacks are owned by ble.c.
Do not define duplicate HAL_UART_RxCpltCallback or HAL_UART_ErrorCallback functions.

- USART3: PB10 TX -> module RXD; PB11 RX <- module TXD, 115200 8N1.
- PA4: STA input with pull-down; historical connected level is LOW.
- PA15: WKUP push-pull output HIGH. SYS debug must use Serial Wire.
- Use the actual baseboard supply rating; MCU-side logic is 3.3V.
- USART1 PA9/PA10 is a separate 115200 8N1 channel. BLE debug output is
  disabled by BLE_UART_LOG_ENABLED=0 in ble.h; set to 1 to restore it.
  USART3 traffic and protocol behavior remain enabled.

Call BLE_Init() once after UART initialization and BLE_Update() frequently.
The generated USART3_IRQHandler must call HAL_UART_IRQHandler(&huart3).
Startup queries use +++a, AT, optional CIVER, UART?, MODE?, UUID?, and ENTM.
They do not change persistent settings or factory-reset the module.

Without an application receiver, HI or HELLO produces PONG after transparent
mode is ready. Subscribe to module TX Notify before writing the RX characteristic.
Historical service: 9ECADC24-0EE5-A9E0-93F3-A3B50100406E
Historical module TX/Notify: 9ECADC24-0EE5-A9E0-93F3-A3B50300406E
Historical module RX/Write: 9ECADC24-0EE5-A9E0-93F3-A3B50200406E
Rediscover characteristics/properties on the actual module before PC integration.

BLE_SetReceiver() installs a raw-byte callback (not one message per callback).
NULL/0 reports discarded receive data. BLE_Send() reports UART status, not BLE
application delivery. No computer bridge is implemented. BLE_SetCommandHandler()
passes other complete text lines (uppercased, max 15 chars) to Core/Src/Link, which
prints controller state for debugging; see its README.
An RX error/overflow in transparent mode discards the damaged line but keeps ready,
so BLE_Send keeps working (before STABLE8-R3 it failed until disconnect). Large
blocking redraws/logging can overflow RX.

## STABLE8-R2 status and recovery

BLE_GetStatus reports STARTING (BLE INIT), READY (BLE READY), CONNECTED, or ERROR
(BLE ERROR). READY means ENTM was acknowledged but no wireless link is indicated;
it is not a PC application handshake. CONNECTED still uses ready+historical STA LOW.

When an initialization/fault path ends in IDLE without ready and STA is HIGH (no
wireless link), the read-only AT probe may retry after a 5s cooldown. There is no
factory reset or persistent setting change. Retries are suppressed at STA LOW to
avoid injecting AT bytes into a live link. HAL RX recovery remains separate.
No constant UART logging has been reenabled. Module failure can now be distinguished
on screen from a ready module waiting for the phone/computer to connect.
