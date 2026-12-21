/**
 ****************************************************************************************************
 * @file        atk_md0430_fsmc.h
 * @author      ALIENTEK team
 * @version     V1.0
 * @date        2022-06-21
 * @brief       ATK-MD0430 module FSMC interface driver
 * @license     Copyright (c) 2020-2032, Guangzhou Xingyi Electronic Technology Co., Ltd.
 ****************************************************************************************************
 * @attention
 *
 * Target platform: ALIENTEK STM32F103 development board
 * Video tutorials:www.yuanzige.com
 * Technical forum:www.openedv.com
 * Company website:www.alientek.com
 * Store:openedv.taobao.com
 *
 ****************************************************************************************************
 */

#ifndef __ATK_MD0430_FSMC_H
#define __ATK_MD0430_FSMC_H

#include "screen_port.h"

/* ATK-MD0430 module FSMC interface definitions */
#define ATK_MD0430_FSMC_BANK                    FSMC_NORSRAM_BANK4                          /* ATK-MD0430 module FSMC bank used by the module */
#define ATK_MD0430_FSMC_BANK_ADDR               (0x6C000000)
#define ATK_MD0430_FSMC_REG_SEL                 (10)
#define ATK_MD0430_FSMC_READ_AST                0x00                                        /* Read address setup time, in HCLK cycles */
#define ATK_MD0430_FSMC_READ_DST                0x0F                                        /* Read data setup time, in HCLK cycles */
#define ATK_MD0430_FSMC_WRITE_AST               0x00                                        /* Write address setup time, in HCLK cycles */
#define ATK_MD0430_FSMC_WRITE_DST               0x01                                        /* Write data setup time, in HCLK cycles */
#define ATK_MD0430_FSMC_CLK_ENABLE()            do{ __HAL_RCC_FSMC_CLK_ENABLE(); }while(0)  /* ATK-MD0430 module FSMC peripheral clock enable */

/* ATK-MD0430 module FSMC command and data addresses */
#define ATK_MD0430_FSMC_CMD_ADDR                (ATK_MD0430_FSMC_BANK_ADDR | (((1U << ATK_MD0430_FSMC_REG_SEL) - 1) << 1))
#define ATK_MD0430_FSMC_DAT_ADDR                (ATK_MD0430_FSMC_BANK_ADDR | ((1U << ATK_MD0430_FSMC_REG_SEL) << 1))

/* ATK-MD0430 module FSMC command and data access */
#define ATK_MD0430_FSMC_CMD_REG                 (*(volatile uint16_t *)ATK_MD0430_FSMC_CMD_ADDR)
#define ATK_MD0430_FSMC_DAT_REG                 (*(volatile uint16_t *)ATK_MD0430_FSMC_DAT_ADDR)

/* Pin definitions */
#define ATK_MD0430_FSMC_RS_GPIO_PORT            GPIOG
#define ATK_MD0430_FSMC_RS_GPIO_PIN             GPIO_PIN_0
#define ATK_MD0430_FSMC_RS_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOG_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_CS_GPIO_PORT            GPIOG
#define ATK_MD0430_FSMC_CS_GPIO_PIN             GPIO_PIN_12
#define ATK_MD0430_FSMC_CS_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOG_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_RD_GPIO_PORT            GPIOD
#define ATK_MD0430_FSMC_RD_GPIO_PIN             GPIO_PIN_4
#define ATK_MD0430_FSMC_RD_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_WR_GPIO_PORT            GPIOD
#define ATK_MD0430_FSMC_WR_GPIO_PIN             GPIO_PIN_5
#define ATK_MD0430_FSMC_WR_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D0_GPIO_PORT            GPIOD
#define ATK_MD0430_FSMC_D0_GPIO_PIN             GPIO_PIN_14
#define ATK_MD0430_FSMC_D0_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D1_GPIO_PORT            GPIOD
#define ATK_MD0430_FSMC_D1_GPIO_PIN             GPIO_PIN_15
#define ATK_MD0430_FSMC_D1_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D2_GPIO_PORT            GPIOD
#define ATK_MD0430_FSMC_D2_GPIO_PIN             GPIO_PIN_0
#define ATK_MD0430_FSMC_D2_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D3_GPIO_PORT            GPIOD
#define ATK_MD0430_FSMC_D3_GPIO_PIN             GPIO_PIN_1
#define ATK_MD0430_FSMC_D3_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D4_GPIO_PORT            GPIOE
#define ATK_MD0430_FSMC_D4_GPIO_PIN             GPIO_PIN_7
#define ATK_MD0430_FSMC_D4_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOE_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D5_GPIO_PORT            GPIOE
#define ATK_MD0430_FSMC_D5_GPIO_PIN             GPIO_PIN_8
#define ATK_MD0430_FSMC_D5_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOE_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D6_GPIO_PORT            GPIOE
#define ATK_MD0430_FSMC_D6_GPIO_PIN             GPIO_PIN_9
#define ATK_MD0430_FSMC_D6_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOE_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D7_GPIO_PORT            GPIOE
#define ATK_MD0430_FSMC_D7_GPIO_PIN             GPIO_PIN_10
#define ATK_MD0430_FSMC_D7_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOE_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D8_GPIO_PORT            GPIOE
#define ATK_MD0430_FSMC_D8_GPIO_PIN             GPIO_PIN_11
#define ATK_MD0430_FSMC_D8_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOE_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D9_GPIO_PORT            GPIOE
#define ATK_MD0430_FSMC_D9_GPIO_PIN             GPIO_PIN_12
#define ATK_MD0430_FSMC_D9_GPIO_CLK_ENABLE()    do{ __HAL_RCC_GPIOE_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D10_GPIO_PORT           GPIOE
#define ATK_MD0430_FSMC_D10_GPIO_PIN            GPIO_PIN_13
#define ATK_MD0430_FSMC_D10_GPIO_CLK_ENABLE()   do{ __HAL_RCC_GPIOE_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D11_GPIO_PORT           GPIOE
#define ATK_MD0430_FSMC_D11_GPIO_PIN            GPIO_PIN_14
#define ATK_MD0430_FSMC_D11_GPIO_CLK_ENABLE()   do{ __HAL_RCC_GPIOE_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D12_GPIO_PORT           GPIOE
#define ATK_MD0430_FSMC_D12_GPIO_PIN            GPIO_PIN_15
#define ATK_MD0430_FSMC_D12_GPIO_CLK_ENABLE()   do{ __HAL_RCC_GPIOE_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D13_GPIO_PORT           GPIOD
#define ATK_MD0430_FSMC_D13_GPIO_PIN            GPIO_PIN_8
#define ATK_MD0430_FSMC_D13_GPIO_CLK_ENABLE()   do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D14_GPIO_PORT           GPIOD
#define ATK_MD0430_FSMC_D14_GPIO_PIN            GPIO_PIN_9
#define ATK_MD0430_FSMC_D14_GPIO_CLK_ENABLE()   do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)
#define ATK_MD0430_FSMC_D15_GPIO_PORT           GPIOD
#define ATK_MD0430_FSMC_D15_GPIO_PIN            GPIO_PIN_10
#define ATK_MD0430_FSMC_D15_GPIO_CLK_ENABLE()   do{ __HAL_RCC_GPIOD_CLK_ENABLE(); }while(0)

/* API functions */
void atk_md0430_fsmc_init(void);                                                            /* ATK-MD0430 module FSMC interface initialization */
static inline void atk_md0430_fsmc_write_cmd(volatile uint16_t cmd)                         /* ATK-MD0430 module write a command through FSMC */
{
    ATK_MD0430_FSMC_CMD_REG = cmd;
}
static inline void atk_md0430_fsmc_write_dat(volatile uint16_t dat)                         /* ATK-MD0430 module write data through FSMC */
{
    ATK_MD0430_FSMC_DAT_REG = dat;
}
static inline void atk_md0430_fsmc_write_reg(volatile uint16_t reg, volatile uint16_t dat)  /* ATK-MD0430 module write a register through FSMC */
{
    ATK_MD0430_FSMC_CMD_REG = reg;
    ATK_MD0430_FSMC_DAT_REG = dat;
}
static inline uint16_t atk_md0430_fsmc_read_dat(void)                                       /* ATK-MD0430 module read data through FSMC */
{
    uint16_t dat;
    
    __NOP();
    __NOP();
    dat = ATK_MD0430_FSMC_DAT_REG;
    
    return dat;
}

#endif
