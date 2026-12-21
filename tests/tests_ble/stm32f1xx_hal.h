#ifndef MOCK_HAL_H
#define MOCK_HAL_H
#include <stdint.h>
typedef enum {HAL_OK,HAL_ERROR,HAL_BUSY,HAL_TIMEOUT} HAL_StatusTypeDef;
typedef struct {void *Instance;unsigned RxState;} UART_HandleTypeDef;
#define USART3 ((void *)3)
#define GPIOA ((void *)1)
#define GPIO_PIN_15 32768U
#define GPIO_PIN_4 16U
#define GPIO_PIN_SET 1
#define GPIO_PIN_RESET 0
#define HAL_UART_STATE_READY 0
#define __DMB() ((void)0)
#define __HAL_UART_CLEAR_OREFLAG(x) ((void)(x))
static inline uint32_t __get_PRIMASK(void){return 0;}
static inline void __disable_irq(void){}
static inline void __set_PRIMASK(uint32_t n){(void)n;}
uint32_t HAL_GetTick(void);
void HAL_GPIO_WritePin(void *,unsigned,unsigned);
unsigned HAL_GPIO_ReadPin(void *,unsigned);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *,uint8_t *,uint16_t,uint32_t);
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *,uint8_t *,uint16_t);
#endif
