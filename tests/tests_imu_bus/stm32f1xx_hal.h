#ifndef IMU_BUS_TEST_HAL_H
#define IMU_BUS_TEST_HAL_H
/* Minimal pins and cycle counter for running the real imu_bus.c on a PC. */
#include <stdint.h>
typedef enum {HAL_OK=0,HAL_ERROR=1,HAL_BUSY=2} HAL_StatusTypeDef;
typedef enum {GPIO_PIN_RESET=0,GPIO_PIN_SET=1} GPIO_PinState;
typedef struct {uint32_t Pin,Mode,Pull,Speed;} GPIO_InitTypeDef;
typedef struct {uint32_t CYCCNT,CTRL;} DWT_Type;
typedef struct {uint32_t DEMCR;} CoreDebug_Type;
#define GPIOC ((void *)0)
#define GPIO_PIN_6 64U
#define GPIO_PIN_7 128U
#define GPIO_MODE_INPUT 0U
#define GPIO_MODE_OUTPUT_OD 17U
#define GPIO_NOPULL 0U
#define GPIO_PULLUP 1U
#define GPIO_SPEED_FREQ_LOW 2U
#define CoreDebug_DEMCR_TRCENA_Msk 1U
#define DWT_CTRL_CYCCNTENA_Msk 1U
#define __HAL_RCC_GPIOC_CLK_ENABLE() ((void)0)
extern uint32_t SystemCoreClock;
extern CoreDebug_Type debug_unit;
DWT_Type *dwt(void); /* every access lets time pass */
#define DWT dwt()
#define CoreDebug (&debug_unit)
void HAL_Delay(uint32_t ms);
void HAL_GPIO_WritePin(void *port,uint32_t pins,GPIO_PinState state);
GPIO_PinState HAL_GPIO_ReadPin(void *port,uint32_t pin);
void HAL_GPIO_Init(void *port,GPIO_InitTypeDef *init);
#endif
