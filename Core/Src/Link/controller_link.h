#ifndef CONTROLLER_LINK_H
#define CONTROLLER_LINK_H
#include "stm32f1xx_hal.h"
/* Readable controller state over the BLE UART, controlled by text commands.
 * Every line is exactly CONTROLLER_LINK_LINE bytes including CR/LF, the
 * ATK-BLE02 default packet size. See README.md in this folder.
 */
#define CONTROLLER_LINK_LINE 20U
typedef enum {CONTROLLER_LINK_OFF, CONTROLLER_LINK_EVENT, CONTROLLER_LINK_STREAM} ControllerLink_Mode;
/* Call after BLE_Init, then Update once per loop after Screen_Update. */
void ControllerLink_Init(void);
void ControllerLink_Update(void);
ControllerLink_Mode ControllerLink_GetMode(void);
#endif
