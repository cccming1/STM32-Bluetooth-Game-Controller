#ifndef SCREEN_TOUCH_H
#define SCREEN_TOUCH_H
#include "stm32f1xx_hal.h"
typedef struct { uint16_t x, y, size; uint8_t id; } ScreenTouchPoint;
HAL_StatusTypeDef ScreenTouch_Init(char pid[5]);
/* HAL_BUSY: no new sample. HAL_ERROR: bus error/invalid sample. */
HAL_StatusTypeDef ScreenTouch_Read(ScreenTouchPoint points[5], uint8_t *count);
#endif
