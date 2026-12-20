#ifndef MOTIONPAD_BLE_H
#define MOTIONPAD_BLE_H
#include "stm32f1xx_hal.h"
/* USART1 debug output; USART3 BLE transport remains enabled. */
#ifndef BLE_UART_LOG_ENABLED
#define BLE_UART_LOG_ENABLED 0
#endif
HAL_StatusTypeDef BLE_Init(void);
void BLE_Update(void);
typedef void (*BLE_Receiver)(const uint8_t *data,uint16_t size);
/* data=NULL,size=0 signals dropped/invalid partial receive data. */
void BLE_SetReceiver(BLE_Receiver receiver);
/* Complete text lines other than HI/HELLO, uppercased, without CR/LF.
 * Called from BLE_Update; not used while a raw receiver is installed. */
typedef void (*BLE_CommandHandler)(const char *command);
void BLE_SetCommandHandler(BLE_CommandHandler handler);
uint8_t BLE_IsConnected(void);
typedef enum {BLE_STATUS_STARTING, BLE_STATUS_READY, BLE_STATUS_CONNECTED, BLE_STATUS_ERROR} BLE_Status;
BLE_Status BLE_GetStatus(void);
/* Only available after successful return to transparent mode. */
HAL_StatusTypeDef BLE_Send(const uint8_t *data,uint16_t size);
#endif
