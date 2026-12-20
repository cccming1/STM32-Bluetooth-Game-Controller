#ifndef APP_CLOCK_H
#define APP_CLOCK_H
#include "stm32f1xx_hal.h"
/* HSI/2 * 16 = 64MHz. Call while still on generated HSI, before UART init. */
HAL_StatusTypeDef AppClock_Init(void);
#endif
