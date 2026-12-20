/* Elite STM32F103ZET6 TFT socket: 16-bit asynchronous 8080 bus.
 * Pin map and bank selection adapted from ALIENTEK's supplied FSMC example.
 * This module owns FSMC Bank4; do not configure it a second time in CubeMX.
 */
#include "atk_md0430_fsmc.h"
void atk_md0430_fsmc_init(void)
{
    GPIO_InitTypeDef gpio = {0};
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_FSMC_CLK_ENABLE();
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5 |
               GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOD, &gpio);
    gpio.Pin = GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 |
               GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOE, &gpio);
    gpio.Pin = GPIO_PIN_0 | GPIO_PIN_12;
    HAL_GPIO_Init(GPIOG, &gpio);
    /* Separate read >=400ns at 72MHz; write AST=0/DST=1 follows
     * the supplied Elite F103 72MHz example. Never overclock the bus.
     */
    FSMC_Bank1->BTCR[6] = FSMC_BCRx_WREN | FSMC_BCRx_MWID_0 | FSMC_BCRx_EXTMOD;
    FSMC_Bank1->BTCR[7] = (31U << 8);
    FSMC_Bank1E->BWTR[6] = (1U << 8);
    FSMC_Bank1->BTCR[6] |= FSMC_BCRx_MBKEN;
    __DSB();
}
