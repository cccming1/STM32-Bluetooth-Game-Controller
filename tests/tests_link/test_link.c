#include "controller_link.h"
#include "ble.h"
#include "../../Core/Src/IMU/imu.h"
#include "../../Core/Src/Screen/controller_ui.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
UART_HandleTypeDef huart3={USART3,0},huart1={(void *)1,0};
static unsigned sta=1,fail_tx,armed;static uint32_t ticks;static uint8_t *rx;
static char sent[65536];static unsigned used;
static float tilt_x,tilt_y;static uint8_t imu_ok=1,zeroed=1,held,paused;
uint32_t HAL_GetTick(void){return ticks;}
void HAL_GPIO_WritePin(void *p,unsigned pin,unsigned v){(void)p;(void)pin;(void)v;}
unsigned HAL_GPIO_ReadPin(void *p,unsigned pin){(void)p;(void)pin;return sta;}
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *u,uint8_t *p,uint16_t n,uint32_t t){
    (void)t;if(u!=&huart3)return HAL_OK;
    if(fail_tx){fail_tx--;return HAL_TIMEOUT;}
    assert(used+n<sizeof(sent));memcpy(sent+used,p,n);used+=n;sent[used]=0;return HAL_OK;
}
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *u,uint8_t *p,uint16_t n){assert(n==1);if(u->RxState)return HAL_BUSY;u->RxState=1;rx=p;armed++;return HAL_OK;}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *);
void HAL_UART_ErrorCallback(UART_HandleTypeDef *);
HAL_StatusTypeDef IMU_GetSample(IMU_Sample *s){memset(s,0,sizeof(*s));if(!imu_ok)return HAL_ERROR;s->tilt_x_deg=tilt_x;s->tilt_y_deg=tilt_y;s->valid=1;return HAL_OK;}
uint8_t IMU_IsZeroed(void){return zeroed;}
/* Same gate as the real UI. */
uint8_t ControllerUI_Buttons(void){return zeroed && !paused && imu_ok?held:0;}
uint8_t ControllerUI_IsPaused(void){return paused;}
static void incoming(const char *p){for(;*p;p++){*rx=(uint8_t)*p;huart3.RxState=0;HAL_UART_RxCpltCallback(&huart3);}}
static void loop(void){BLE_Update();ControllerLink_Update();}
static void clear(void){used=0;sent[0]=0;}
static void run_ms(unsigned ms){while(ms--){ticks++;loop();}}
static void expect(const char *s){if(strcmp(sent,s)){printf("expected [%s]\ngot [%s]\n",s,sent);assert(0);}clear();}
#define OK_EVENT  "OK EVENT          \r\n"
#define OK_STREAM "OK STREAM         \r\n"
#define OK_STOP   "OK STOP           \r\n"
#define ERR_CMD   "ERR UNKNOWN CMD   \r\n"
static void boot(void)
{
    assert(BLE_Init()==HAL_OK);ControllerLink_Init();
    run_ms(601);incoming("a+ok");loop();loop();
    for(unsigned i=0;i<5;i++){incoming("\r\nOK\r\n");loop();loop();}
    assert(strstr(sent,"AT+ENTM"));incoming("\r\nOK\r\n");loop();
    assert(BLE_GetStatus()==BLE_STATUS_READY);clear();
}
int main(void)
{
    assert(sizeof(OK_EVENT)-1==20 && sizeof(OK_STREAM)-1==20 && sizeof(OK_STOP)-1==20 && sizeof(ERR_CMD)-1==20);
    boot();
    sta=0;run_ms(1000);expect("");                     /* silent until asked */
    incoming("HI\r\n");loop();expect("PONG\r\n");      /* unchanged */
    tilt_x=12.4f;tilt_y=-4.6f;held=CONTROLLER_JUMP;
    incoming("STATUS\r\n");loop();expect("X+012Y-005J1F0P0R1\r\n");
    run_ms(500);expect("");                            /* STATUS is one-shot */
    held=0;
    /* No CR/LF (phone apps), lower case. */
    incoming("event");loop();expect("");run_ms(151);expect(OK_EVENT "X+012Y-005J0F0P0R1\r\n");
    tilt_x=50;run_ms(1000);expect("");                 /* tilt alone is not an event */
    held=CONTROLLER_JUMP;loop();expect("X+050Y-005J1F0P0R1\r\n");
    run_ms(2000);expect("");                           /* long press: no repeat */
    held|=CONTROLLER_FIRE;loop();expect("X+050Y-005J1F1P0R1\r\n");
    held=CONTROLLER_FIRE;loop();expect("X+050Y-005J0F1P0R1\r\n");
    paused=1;loop();expect("X+050Y-005J0F0P1R1\r\n");
    paused=0;held=0;loop();expect("X+050Y-005J0F0P0R1\r\n");
    imu_ok=0;loop();expect("X+000Y+000J0F0P0R0\r\n");
    imu_ok=1;zeroed=0;held=CONTROLLER_JUMP;loop();expect(""); /* suppressed, still R0 */
    incoming("STATUS\r\n");loop();expect("X+050Y-005J0F0P0R0\r\n");
    zeroed=1;held=0;loop();expect("X+050Y-005J0F0P0R1\r\n");
    /* A failed transmit is retried, not lost. */
    fail_tx=1;held=CONTROLLER_FIRE;loop();expect("");run_ms(49);expect("");run_ms(2);expect("X+050Y-005J0F1P0R1\r\n");
    held=0;loop();clear();
    /* Streaming: 10 lines/s, all 20 bytes, short taps between lines included. */
    incoming("STREAM\r\n");loop();expect(OK_STREAM "X+050Y-005J0F0P0R1\r\n");
    run_ms(1000);assert(used==200);
    for(unsigned i=0;i<used;i+=20)assert(sent[i]=='X' && sent[i+18]=='\r' && sent[i+19]=='\n');
    clear();run_ms(10);held=CONTROLLER_JUMP;loop();held=0;loop();
    expect("X+050Y-005J1F0P0R1\r\nX+050Y-005J0F0P0R1\r\n");
    /* Slow loops must not cause a burst of late lines. */
    ticks+=1000;loop();loop();loop();assert(used==20);clear();
    /* RX error and overflow while connected: output continues, commands recover. */
    incoming("STO");huart3.RxState=0;HAL_UART_ErrorCallback(&huart3);incoming("P\r\n");loop();
    assert(BLE_IsConnected() && BLE_GetStatus()==BLE_STATUS_CONNECTED);
    run_ms(200);assert(used==40 && ControllerLink_GetMode()==CONTROLLER_LINK_STREAM);
    for(unsigned i=0;i<1100;i++)incoming("X");
    run_ms(200);assert(!strstr(sent,"ERR") && BLE_IsConnected());clear();
    incoming("STOP\r\n");loop();expect(OK_STOP);run_ms(1000);expect("");
    incoming("HELLO\r\n");loop();expect("PONG\r\n");
    incoming("EVNT\r\n\r\n");loop();expect(ERR_CMD);
    incoming("THIS LINE IS FAR TOO LONG\r\n");incoming("\x01\x02\r\n");loop();expect("");
    /* Disconnect: silent, and the next connection must ask again. */
    incoming("STREAM\r\n");loop();clear();held=CONTROLLER_JUMP;sta=1;run_ms(6000);expect("");
    assert(ControllerLink_GetMode()==CONTROLLER_LINK_OFF);
    sta=0;held=0;run_ms(1000);expect("");
    incoming("EVENT\r\n");loop();expect(OK_EVENT "X+050Y-005J0F0P0R1\r\n");
    /* Number formatting limits. */
    const struct {float v;const char *s;} n[]={{0,"X+000"},{-0.4f,"X+000"},{-0.6f,"X-001"},{179.6f,"X+180"},{-180,"X-180"},{NAN,"X+000"},{INFINITY,"X+000"}};
    for(unsigned i=0;i<sizeof(n)/sizeof(n[0]);i++){tilt_x=n[i].v;incoming("STATUS\r\n");loop();assert(used==20 && !strncmp(sent,n[i].s,5));clear();}
    /* Tick counter wrap during streaming. */
    tilt_x=0;ticks=0xFFFFFF00U;incoming("STREAM\r\n");loop();clear();run_ms(1000);assert(used==200);
    puts("PASS: STATUS/EVENT/STREAM/STOP, 20-byte lines, button edges, pause/zero/IMU gates, retry, RX fault and overflow recovery, disconnect reset, tick wrap");
}
