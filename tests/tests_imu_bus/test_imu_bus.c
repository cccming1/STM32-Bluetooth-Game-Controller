/* Real imu_bus.c against a bit-level I2C sensor model. The MCU is "reset" at
 * every single pin change of a transfer while the sensor keeps its state, then
 * starts again: the bus must come up and the device ID must read correctly. */
#include "imu_bus.h"
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>
uint32_t SystemCoreClock=8000000U;
CoreDebug_Type debug_unit;
static DWT_Type counter;
DWT_Type *dwt(void) {counter.CYCCNT+=8;return &counter;}
void HAL_Delay(uint32_t ms) {counter.CYCCNT+=ms*8000U;}
void HAL_GPIO_Init(void *port,GPIO_InitTypeDef *init) {(void)port;(void)init;}
static int m_scl=1,m_sda=1,s_sda=1,bus_scl=1,bus_sda=1;
static enum {IDLE,ADDRESS,REGISTER,WRITE,READ} phase;
static int bits,acking,reading,nack;
static uint8_t shift,pointer,mem[256];
static long operations,cut=-1;
static jmp_buf reboot;
static void rising(void)
{
    if(phase==IDLE) return;
    if(acking) {if(phase==READ) nack=bus_sda;return;}
    if(phase!=READ) shift=(uint8_t)((shift<<1)|bus_sda);
    bits++;
}
static void falling(void)
{
    if(phase==IDLE) return;
    if(acking) {
        acking=0;bits=0;s_sda=1;
        if(phase==ADDRESS) phase=reading?READ:REGISTER;
        else if(phase==REGISTER) phase=WRITE;
        else if(phase==READ) {if(nack) {phase=IDLE;return;}pointer++;}
        if(phase==READ) s_sda=mem[pointer]>>7;
    } else if(bits==8) {
        acking=1;
        if(phase==READ) {s_sda=1;return;}
        if(phase==ADDRESS) {
            if((shift>>1)!=0x6A) {phase=IDLE;acking=0;s_sda=1;return;}
            reading=shift&1;
        } else if(phase==REGISTER) pointer=shift;
        else {if(pointer!=0x0F) mem[pointer]=shift;pointer++;}
        s_sda=0;
    } else if(phase==READ) s_sda=(mem[pointer]>>(7-bits))&1;
}
static void settle(void)
{
    if(m_scl!=bus_scl) {
        bus_scl=m_scl;
        if(bus_scl) rising(); else falling();
    }
    int line=m_sda&s_sda;
    if(line!=bus_sda) {
        bus_sda=line;
        if(bus_scl) { /* START or STOP resets the sensor's bus logic in any state */
            phase=line?IDLE:ADDRESS;bits=acking=nack=0;s_sda=1;bus_sda=m_sda&s_sda;
        }
    }
}
void HAL_GPIO_WritePin(void *port,uint32_t pins,GPIO_PinState state)
{
    (void)port;
    if(cut>=0 && operations++==cut) {cut=-1;longjmp(reboot,1);}
    if(pins&GPIO_PIN_6) {m_scl=state;settle();}
    if(pins&GPIO_PIN_7) {m_sda=state;settle();}
}
GPIO_PinState HAL_GPIO_ReadPin(void *port,uint32_t pin)
{(void)port;return (pin==GPIO_PIN_6?bus_scl:bus_sda)?GPIO_PIN_SET:GPIO_PIN_RESET;}
static int transfer(int kind)
{
    uint8_t data[7];
    if(kind==0) return IMUBus_Read(0,0x1B,data,2);  /* FIFO status */
    if(kind==1) return IMUBus_Read(0,0x78,data,7);  /* FIFO frame */
    data[0]=0x55;return IMUBus_Write(0,0x10,data,1);
}
int main(void)
{
    unsigned total=0,failed=0;uint32_t seed=1;
    for(int round=0;round<40;round++) for(int kind=0;kind<3;kind++) for(int sda_first=0;sda_first<2;sda_first++) for(long at=0;;at++) {
        for(unsigned i=0;i<256;i++) {seed=seed*1103515245U+12345U;mem[i]=(uint8_t)(seed>>16);}
        mem[0x0F]=0x70;
        m_scl=m_sda=s_sda=bus_scl=bus_sda=1;phase=IDLE;bits=acking=nack=0;
        assert(IMUBus_Init()==HAL_OK);
        volatile int finished=0;
        operations=0;cut=at;
        if(!setjmp(reboot)) {assert(transfer(kind)==0);finished=1;}
        cut=-1;
        if(finished) break;
        /* Reset releases both pins; either may rise first. */
        if(sda_first) {m_sda=1;settle();m_scl=1;settle();} else {m_scl=1;settle();m_sda=1;settle();}
        uint8_t id=0;total++;
        if(IMUBus_Init()!=HAL_OK || IMUBus_Read(0,0x0F,&id,1)!=0 || id!=0x70) failed++;
    }
    printf("%s: restart after an interrupted transfer, %u of %u cases failed\n",failed?"FAIL":"PASS",failed,total);
    return failed!=0;
}
