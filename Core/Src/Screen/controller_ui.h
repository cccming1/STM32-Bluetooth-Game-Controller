#ifndef CONTROLLER_UI_H
#define CONTROLLER_UI_H
#include "stm32f1xx_hal.h"
#define CONTROLLER_JUMP 1U
#define CONTROLLER_FIRE 2U
void ControllerUI_Init(uint8_t touch_available);
void ControllerUI_Update(void);
/* For future transport: held buttons, suppressed until zeroed, stale or paused. */
uint8_t ControllerUI_Buttons(void);
uint8_t ControllerUI_IsPaused(void);
#endif
