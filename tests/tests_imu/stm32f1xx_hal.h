#ifndef IMU_TEST_HAL_H
#define IMU_TEST_HAL_H
#include <stdint.h>
typedef enum {HAL_OK=0,HAL_ERROR=1,HAL_BUSY=2} HAL_StatusTypeDef;
typedef struct {unsigned unused;} UART_HandleTypeDef;
extern uint32_t SystemCoreClock;
uint32_t HAL_GetTick(void);
void HAL_Delay(uint32_t ms);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *uart,uint8_t *data,uint16_t len,uint32_t timeout);
#endif
