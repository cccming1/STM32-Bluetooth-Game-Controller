#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("O2")
#endif
/* GT911/GT115x, Elite socket: PB1 SCL, PF9 SDA, PF10 INT, PF11 RESET.
 * Independent software I2C; existing hardware I2C buses are untouched.
 */
#include "screen_touch.h"
#include <string.h>
static uint8_t address;
static void us(uint32_t value)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = (SystemCoreClock / 1000000U) * value;
    while ((uint32_t)(DWT->CYCCNT - start) < ticks) { }
}
static void scl(GPIO_PinState v) { HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, v); }
static void sda(GPIO_PinState v) { HAL_GPIO_WritePin(GPIOF, GPIO_PIN_9, v); }
static uint8_t read_sda(void) { return HAL_GPIO_ReadPin(GPIOF, GPIO_PIN_9) == GPIO_PIN_SET; }
static uint8_t high(void)
{
    scl(GPIO_PIN_SET);
    uint32_t start = DWT->CYCCNT;
    while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1) == GPIO_PIN_RESET)
        if ((uint32_t)(DWT->CYCCNT-start) > SystemCoreClock/1000U) return 0;
    us(3); return 1;
}
static void stop(void)
{
    scl(GPIO_PIN_RESET); sda(GPIO_PIN_RESET); us(3);
    (void)high(); sda(GPIO_PIN_SET); us(3);
}
static uint8_t start(void)
{
    sda(GPIO_PIN_SET);
    if (!high() || !read_sda()) return 0;
    sda(GPIO_PIN_RESET); us(3); scl(GPIO_PIN_RESET); return 1;
}
static uint8_t send(uint8_t b)
{
    for (unsigned i=0;i<8;i++) {
        scl(GPIO_PIN_RESET); sda((b & 0x80U) ? GPIO_PIN_SET : GPIO_PIN_RESET); us(3);
        if (!high()) return 0;
        scl(GPIO_PIN_RESET); b <<= 1;
    }
    sda(GPIO_PIN_SET); us(3);
    if (!high()) return 0;
    uint8_t ack = !read_sda(); scl(GPIO_PIN_RESET); return ack;
}
static uint8_t receive(uint8_t *b, uint8_t ack)
{
    *b=0; sda(GPIO_PIN_SET);
    for (unsigned i=0;i<8;i++) {
        us(3); if (!high()) return 0;
        *b=(uint8_t)((*b<<1)|read_sda()); scl(GPIO_PIN_RESET);
    }
    sda(ack ? GPIO_PIN_RESET : GPIO_PIN_SET); us(3);
    if (!high()) return 0;
    scl(GPIO_PIN_RESET); sda(GPIO_PIN_SET); return 1;
}
static HAL_StatusTypeDef transfer(uint16_t reg, uint8_t *data, unsigned len, uint8_t reading)
{
    if (!len || !data) return HAL_ERROR;
    if (!start() || !send(address<<1) || !send(reg>>8) || !send(reg&255U)) goto fail;
    if (reading) {
        if (!start() || !send((address<<1)|1U)) goto fail;
        for (unsigned i=0;i<len;i++) if (!receive(&data[i],i+1<len)) goto fail;
    } else {
        for (unsigned i=0;i<len;i++) if (!send(data[i])) goto fail;
    }
    stop(); return HAL_OK;
fail:
    stop(); return HAL_ERROR;
}
HAL_StatusTypeDef ScreenTouch_Init(char pid[5])
{
    GPIO_InitTypeDef gpio={0};
    memset(pid,0,5);
    __HAL_RCC_GPIOB_CLK_ENABLE(); __HAL_RCC_GPIOF_CLK_ENABLE();
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOF,GPIO_PIN_9,GPIO_PIN_SET);
    gpio.Mode=GPIO_MODE_OUTPUT_OD; gpio.Pull=GPIO_NOPULL; gpio.Speed=GPIO_SPEED_FREQ_HIGH;
    gpio.Pin=GPIO_PIN_1; HAL_GPIO_Init(GPIOB,&gpio);
    gpio.Pin=GPIO_PIN_9; HAL_GPIO_Init(GPIOF,&gpio);
    for (unsigned attempt=0;attempt<2;attempt++) {
        address=attempt ? 0x5D : 0x14;
        HAL_GPIO_WritePin(GPIOF,GPIO_PIN_11|GPIO_PIN_10,GPIO_PIN_RESET);
        gpio.Pin=GPIO_PIN_11|GPIO_PIN_10; gpio.Mode=GPIO_MODE_OUTPUT_PP;
        HAL_GPIO_Init(GPIOF,&gpio); HAL_Delay(20);
        HAL_GPIO_WritePin(GPIOF,GPIO_PIN_10,attempt ? GPIO_PIN_RESET : GPIO_PIN_SET);
        HAL_Delay(1); HAL_GPIO_WritePin(GPIOF,GPIO_PIN_11,GPIO_PIN_SET); HAL_Delay(10);
        HAL_GPIO_WritePin(GPIOF,GPIO_PIN_10,GPIO_PIN_RESET); HAL_Delay(50);
        gpio.Pin=GPIO_PIN_10; gpio.Mode=GPIO_MODE_INPUT; HAL_GPIO_Init(GPIOF,&gpio);
        HAL_Delay(100); stop();
        memset(pid,0,5);
        if (transfer(0x8140,(uint8_t *)pid,4,1)!=HAL_OK) continue;
        if (strcmp(pid,"911") && strcmp(pid,"1158") && strcmp(pid,"1151")) continue;
        uint8_t cmd=2;
        if (transfer(0x8040,&cmd,1,0)!=HAL_OK) continue;
        HAL_Delay(10); cmd=0;
        if (transfer(0x8040,&cmd,1,0)==HAL_OK) return HAL_OK;
    }
    memset(pid,0,5); return HAL_ERROR;
}
HAL_StatusTypeDef ScreenTouch_Read(ScreenTouchPoint points[5], uint8_t *count)
{
    if (!points || !count) return HAL_ERROR;
    *count=0; uint8_t status=0, data[40], clear=0;
    if (transfer(0x814E,&status,1,1)!=HAL_OK) return HAL_ERROR;
    if (!(status&0x80U)) return HAL_BUSY;
    uint8_t n=status&15U;
    if (n>5U) { (void)transfer(0x814E,&clear,1,0); return HAL_ERROR; }
    if (n && transfer(0x814F,data,n*8U,1)!=HAL_OK) return HAL_ERROR;
    if (transfer(0x814E,&clear,1,0)!=HAL_OK) return HAL_ERROR;
    for (unsigned i=0;i<n;i++) {
        uint8_t *p=&data[i*8U];
        points[i].id=p[0]; points[i].x=p[1]|((uint16_t)p[2]<<8);
        points[i].y=p[3]|((uint16_t)p[4]<<8); points[i].size=p[5]|((uint16_t)p[6]<<8);
        if (points[i].x>=480U || points[i].y>=800U) return HAL_ERROR;
    }
    *count=n; return HAL_OK;
}
