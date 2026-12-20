#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("O2")
#endif
/* Independent software I2C. SA0 is physically tied to GND; INT is unused.
 * No access to PA4/PA15 (BLE) or PB1/PF9 (touch).
 */
#include "imu_bus.h"
#include <string.h>
#define IMU_ADDR 0x6AU
static uint8_t sda_weak_pullup;
static void us(uint32_t n)
{
    if(sda_weak_pullup && n<20U) n=20U; /* Allow slow weak-pull-up rise. */
    uint32_t start=DWT->CYCCNT, ticks=(SystemCoreClock/1000000U)*n;
    while((uint32_t)(DWT->CYCCNT-start)<ticks) { }
}
static void scl(GPIO_PinState s) {HAL_GPIO_WritePin(GPIOC,GPIO_PIN_6,s);}
static void sda(GPIO_PinState s)
{
    if(!sda_weak_pullup) {HAL_GPIO_WritePin(GPIOC,GPIO_PIN_7,s);return;}
    GPIO_InitTypeDef gpio={0};gpio.Pin=GPIO_PIN_7;gpio.Speed=GPIO_SPEED_FREQ_LOW;
    if(s==GPIO_PIN_SET) {
        gpio.Mode=GPIO_MODE_INPUT;gpio.Pull=GPIO_PULLUP;
        HAL_GPIO_Init(GPIOC,&gpio);
    } else {
        HAL_GPIO_WritePin(GPIOC,GPIO_PIN_7,GPIO_PIN_RESET);
        gpio.Mode=GPIO_MODE_OUTPUT_OD;gpio.Pull=GPIO_NOPULL;
        HAL_GPIO_Init(GPIOC,&gpio);
    }
}
static uint8_t read_sda(void) {return HAL_GPIO_ReadPin(GPIOC,GPIO_PIN_7)==GPIO_PIN_SET;}
static uint8_t high(void)
{
    uint32_t start=DWT->CYCCNT;
    scl(GPIO_PIN_SET);
    while(HAL_GPIO_ReadPin(GPIOC,GPIO_PIN_6)==GPIO_PIN_RESET)
        if((uint32_t)(DWT->CYCCNT-start)>=SystemCoreClock/1000U) return 0;
    us(5); return 1;
}
static void stop(void)
{
    scl(GPIO_PIN_RESET);sda(GPIO_PIN_RESET);us(5);
    (void)high();sda(GPIO_PIN_SET);us(5);
}
static uint8_t start(void)
{
    sda(GPIO_PIN_SET);us(5);
    if(!high() || !read_sda()) return 0;
    sda(GPIO_PIN_RESET);us(5);scl(GPIO_PIN_RESET);return 1;
}
static uint8_t send_byte(uint8_t b)
{
    for(unsigned i=0;i<8;i++) {
        scl(GPIO_PIN_RESET);sda((b&128U)?GPIO_PIN_SET:GPIO_PIN_RESET);us(5);
        if(!high()) return 0;
        scl(GPIO_PIN_RESET);b<<=1;
    }
    sda(GPIO_PIN_SET);us(5);
    if(!high()) return 0;
    uint8_t ack=!read_sda();scl(GPIO_PIN_RESET);return ack;
}
static uint8_t read_byte(uint8_t *b,uint8_t ack)
{
    *b=0;sda(GPIO_PIN_SET);
    for(unsigned i=0;i<8;i++) {
        us(5);if(!high()) return 0;
        *b=(uint8_t)((*b<<1)|read_sda());scl(GPIO_PIN_RESET);
    }
    sda(ack?GPIO_PIN_RESET:GPIO_PIN_SET);us(5);
    if(!high()) return 0;
    scl(GPIO_PIN_RESET);sda(GPIO_PIN_SET);return 1;
}
HAL_StatusTypeDef IMUBus_Init(void)
{
    sda_weak_pullup=0;
    __HAL_RCC_GPIOC_CLK_ENABLE();
    CoreDebug->DEMCR|=CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL|=DWT_CTRL_CYCCNTENA_Msk;
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_6|GPIO_PIN_7,GPIO_PIN_SET);
    GPIO_InitTypeDef gpio={0};
    gpio.Pin=GPIO_PIN_6|GPIO_PIN_7;gpio.Mode=GPIO_MODE_OUTPUT_OD;
    gpio.Pull=GPIO_NOPULL;gpio.Speed=GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC,&gpio);
    us(5);
    /* An MCU-only reset can interrupt the sensor in the middle of a byte. SDA
     * reading high may then be just a data bit, so always give the 9 clocks that
     * finish the byte without an ACK, and more while SDA is still held low. */
    for(unsigned i=0;i<9U || (i<18U && !read_sda());i++) {
        scl(GPIO_PIN_RESET);us(5);if(!high()) {stop();return HAL_ERROR;}
    }
    (void)start();stop();
    return (read_sda() && HAL_GPIO_ReadPin(GPIOC,GPIO_PIN_6)==GPIO_PIN_SET)?HAL_OK:HAL_ERROR;
}
int32_t IMUBus_Read(void *handle,uint8_t reg,uint8_t *data,uint16_t len)
{
    (void)handle;
    if(!data || !len) return -1;
    if(!start() || !send_byte(IMU_ADDR<<1) || !send_byte(reg) ||
       !start() || !send_byte((IMU_ADDR<<1)|1U)) goto fail;
    for(unsigned i=0;i<len;i++) if(!read_byte(&data[i],i+1U<len)) goto fail;
    stop();return 0;
fail:
    stop();memset(data,0,len);return -1;
}
int32_t IMUBus_Write(void *handle,uint8_t reg,const uint8_t *data,uint16_t len)
{
    (void)handle;
    if(!data || !len) return -1;
    if(!start() || !send_byte(IMU_ADDR<<1) || !send_byte(reg)) goto fail;
    for(unsigned i=0;i<len;i++) if(!send_byte(data[i])) goto fail;
    stop();return 0;
fail:
    stop();return -1;
}

uint8_t IMUBus_ReadLines(void)
{
    return (uint8_t)((HAL_GPIO_ReadPin(GPIOC,GPIO_PIN_6)==GPIO_PIN_SET ? 1U : 0U) |
                     (HAL_GPIO_ReadPin(GPIOC,GPIO_PIN_7)==GPIO_PIN_SET ? 2U : 0U));
}

uint8_t IMUBus_ProbeSDA(void)
{
    /* Weak input pull-up, never push-pull HIGH against an attached slave. */
    GPIO_InitTypeDef gpio={0};
    gpio.Pin=GPIO_PIN_7;gpio.Mode=GPIO_MODE_INPUT;gpio.Pull=GPIO_PULLUP;
    HAL_GPIO_Init(GPIOC,&gpio);HAL_Delay(2);
    uint8_t level=read_sda();
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_7,GPIO_PIN_SET);
    gpio.Mode=GPIO_MODE_OUTPUT_OD;gpio.Pull=GPIO_NOPULL;gpio.Speed=GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC,&gpio);
    return level;
}

HAL_StatusTypeDef IMUBus_EnableSDAWeakPullup(void)
{
    sda_weak_pullup=1;sda(GPIO_PIN_SET);
    for(unsigned i=0;i<9 && !read_sda();i++) {
        scl(GPIO_PIN_RESET);us(20);
        if(!high()) {stop();return HAL_ERROR;}
    }
    stop();
    return IMUBus_ReadLines()==3U ? HAL_OK : HAL_ERROR;
}

uint8_t IMUBus_UsingWeakPullup(void) {return sda_weak_pullup;}
