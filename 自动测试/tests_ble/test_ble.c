#include "ble.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
UART_HandleTypeDef huart3={USART3,0},huart1={(void *)1,0};
static unsigned sta=1;
static uint32_t ticks;static uint8_t *rx;static char sent[8192];static unsigned used,armed;
uint32_t HAL_GetTick(void){return ticks;}
void HAL_GPIO_WritePin(void *p,unsigned pin,unsigned v){(void)p;(void)pin;(void)v;}
unsigned HAL_GPIO_ReadPin(void *p,unsigned pin){(void)p;(void)pin;return sta;}
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *u,uint8_t *p,uint16_t n,uint32_t t){
 (void)t;if(u==&huart3){assert(used+n<sizeof(sent));memcpy(sent+used,p,n);used+=n;sent[used]=0;}return HAL_OK;
}
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *u,uint8_t *p,uint16_t n){assert(n==1);if(u->RxState)return HAL_BUSY;u->RxState=1;rx=p;armed++;return HAL_OK;}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *);
void HAL_UART_ErrorCallback(UART_HandleTypeDef *);
static void incoming(const char *p){for(;*p;p++){*rx=(uint8_t)*p;huart3.RxState=0;HAL_UART_RxCpltCallback(&huart3);}}
static void fresh(void){ticks=used=armed=0;sent[0]=0;huart3.RxState=0;assert(BLE_Init()==HAL_OK);}
static uint8_t raw_data[1024];static unsigned raw_length,raw_resets;
static void capture_raw(const uint8_t *p,uint16_t n){if(!p){raw_resets++;return;}assert(raw_length+n<=sizeof(raw_data));memcpy(raw_data+raw_length,p,n);raw_length+=n;}
int main(void){
 fresh();assert(BLE_GetStatus()==BLE_STATUS_STARTING);assert(armed==1);assert(BLE_Send((uint8_t *)"hello",5)==HAL_ERROR);
 ticks=600;BLE_Update();assert(!strcmp(sent,"+++a"));
 incoming("a+");BLE_Update();assert(!strcmp(sent,"+++a"));incoming("ok");BLE_Update();BLE_Update();assert(strstr(sent,"AT\r\n"));
 const char *replies[]={"\r\nOK\r\n","\r\n+VERSION:ATK-BLE02\r\nOK\r\n","\r\n+UART:115200,8,0,1\r\nOK\r\n","\r\n+MODE:S\r\nOK\r\n","\r\nUUID:0123456789\r\nOK\r\n"};
 for(unsigned i=0;i<5;i++){incoming(replies[i]);for(unsigned j=0;j<6;j++)BLE_Update();}
 assert(strstr(sent,"AT+ENTM\r\n"));incoming("\r\nOK\r\n");BLE_Update();
 assert(BLE_Send((uint8_t *)"hello",5)==HAL_OK);
 assert(BLE_GetStatus()==BLE_STATUS_READY);sta=0;assert(BLE_GetStatus()==BLE_STATUS_CONNECTED);sta=1;
 /* No reply in configuration; only exact data commands after ENTM ACK. */
 unsigned before=used;incoming("H");BLE_Update();ticks+=50;BLE_Update();assert(used==before);
 incoming("I");BLE_Update();assert(used==before);ticks+=151;BLE_Update();
 assert(!strcmp(sent+before,"PONG\r\n"));
 before=used;incoming("HEL");BLE_Update();incoming("LO\r\n");BLE_Update();assert(!strcmp(sent+before,"PONG\r\n"));
 before=used;incoming("THIS IS NOT HI\r\n");BLE_Update();assert(used==before);
 incoming("HELLOHELLOHELLOHELLO\r\n");BLE_Update();assert(used==before);
 incoming("PONG\r\n");BLE_Update();assert(used==before);
 incoming("HI\r\nHELLO\r\n");BLE_Update();assert(!strcmp(sent+before,"PONG\r\nPONG\r\n"));
 assert(!strstr(sent,"RELOAD")&&!strstr(sent,"RESET")&&!strstr(sent,"MODE="));
 BLE_SetReceiver(capture_raw);unsigned before_raw=used;
 const uint8_t raw_sample[]={0xE4,0xBD,0xA0,0,0xFF,'H','I','\n'};
 for(unsigned i=0;i<sizeof(raw_sample);i++){*rx=raw_sample[i];huart3.RxState=0;HAL_UART_RxCpltCallback(&huart3);}
 BLE_Update();assert(raw_length==sizeof(raw_sample)&&!memcmp(raw_data,raw_sample,sizeof(raw_sample)));
 ticks+=151;BLE_Update();assert(used==before_raw); /* Chat callback disables auto-PONG. */
 for(unsigned i=0;i<1100;i++)incoming("X");BLE_Update();assert(BLE_Send((uint8_t *)"x",1)==HAL_OK);assert(raw_resets==1); /* RX overflow keeps TX usable. */
 BLE_SetReceiver(0);
 fresh();ticks=600;BLE_Update();ticks=1801;BLE_Update();assert(strstr(sent,"AT+ENTM\r\n"));ticks=3002;BLE_Update();assert(BLE_Send((uint8_t *)"x",1)==HAL_ERROR);
 /* Reproduce the real module rejecting a split CIVER response. */
 fresh();ticks=600;BLE_Update();incoming("a+ok");BLE_Update();BLE_Update();
 incoming("\r\nOK\r\n");BLE_Update();BLE_Update();assert(strstr(sent,"AT+CIVER\r\n"));
 incoming("\r\nERRO");BLE_Update();assert(!strstr(sent,"AT+UART?"));
 incoming("R\r\n");BLE_Update();BLE_Update();assert(strstr(sent,"AT+UART?\r\n"));
 assert(!strstr(sent,"AT+ENTM"));
 incoming("\r\n+UART:115200,8,0,1\r\nOK\r\n");BLE_Update();BLE_Update();assert(strstr(sent,"AT+MODE?"));
 incoming("\r\n+MODE:S\r\nOK\r\n");BLE_Update();BLE_Update();assert(strstr(sent,"AT+UUID?"));
 incoming("\r\nUUID:1234\r\nOK\r\n");BLE_Update();assert(strstr(sent,"AT+ENTM"));
 assert(BLE_Send((uint8_t *)"x",1)==HAL_ERROR);
 incoming("\r\nOK\r\n");BLE_Update();assert(BLE_Send((uint8_t *)"x",1)==HAL_OK);
 /* A required UART query rejection still fails safely. */
 fresh();ticks=600;BLE_Update();incoming("a+ok");BLE_Update();BLE_Update();
 incoming("OK\r\n");BLE_Update();BLE_Update();incoming("ERROR\r\n");BLE_Update();BLE_Update();
 incoming("ERROR\r\n");BLE_Update();assert(strstr(sent,"AT+ENTM"));assert(!strstr(sent,"AT+MODE?"));
 fresh();incoming("old bytes");huart3.RxState=0;HAL_UART_ErrorCallback(&huart3);BLE_Update();assert(armed>1);
 fresh();ticks=600;BLE_Update();ticks=1801;BLE_Update();ticks=3002;BLE_Update();
 assert(BLE_GetStatus()==BLE_STATUS_ERROR);unsigned old_used=used;
 ticks=5601;BLE_Update();assert(BLE_GetStatus()==BLE_STATUS_STARTING);
 ticks=6201;BLE_Update();assert(used==old_used+4 && !strcmp(sent+old_used,"+++a"));
 /* No AT retry on the historical connected STA level. */
 fresh();ticks=600;BLE_Update();ticks=1801;BLE_Update();ticks=3002;BLE_Update();
 sta=0;old_used=used;ticks=9000;BLE_Update();assert(used==old_used && BLE_GetStatus()==BLE_STATUS_ERROR);sta=1;
 puts("PASS: RX rearm, split HI/HELLO PONG framing, read-only queries, ENTM acknowledgement gate, overflow, timeout, UART errors, accurate READY/CONNECTED states and disconnected-only retry");
}
