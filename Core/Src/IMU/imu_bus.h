#ifndef MOTIONPAD_IMU_BUS_H
#define MOTIONPAD_IMU_BUS_H
#include "stm32f1xx_hal.h"
HAL_StatusTypeDef IMUBus_Init(void);
/* Current physical line levels: bit0=SCL/PC6, bit1=SDA/PC7. */
uint8_t IMUBus_ReadLines(void);
/* Failed-init diagnostic only: briefly input-pull-up PC7, then restore OD. */
uint8_t IMUBus_ProbeSDA(void);
/* Diagnostic fallback; preserve low/open-drain, release high as input-pull-up. */
HAL_StatusTypeDef IMUBus_EnableSDAWeakPullup(void);
uint8_t IMUBus_UsingWeakPullup(void);
int32_t IMUBus_Read(void *handle, uint8_t reg, uint8_t *data, uint16_t len);
int32_t IMUBus_Write(void *handle, uint8_t reg, const uint8_t *data, uint16_t len);
#endif
