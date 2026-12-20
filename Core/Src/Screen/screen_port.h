#ifndef SCREEN_PORT_H
#define SCREEN_PORT_H
#include "stm32f1xx_hal.h"
static inline void delay_us(uint32_t value)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = (SystemCoreClock / 1000000U) * value;
    while ((uint32_t)(DWT->CYCCNT - start) < ticks) { }
}
#define delay_ms HAL_Delay
#endif
