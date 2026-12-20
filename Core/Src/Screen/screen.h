#ifndef SCREEN_H
#define SCREEN_H
#include "screen_config.h"
#include "stm32f1xx_hal.h"
/* Call after HAL, clocks, GPIO and USART1 initialization. */
HAL_StatusTypeDef Screen_Init(void);
void Screen_Update(void);
#endif
