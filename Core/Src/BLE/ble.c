#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("O2")
#endif
/* ATK-MW579D on USART3 PB10/PB11. IRQ only buffers, foreground handles AT/logs. */
#include "ble.h"
#include <string.h>
#include <stdio.h>
#define RX_SIZE 1024U
extern UART_HandleTypeDef huart3;
#if BLE_UART_LOG_ENABLED
extern UART_HandleTypeDef huart1;
#endif
static uint8_t rx_byte,ring[RX_SIZE];
static volatile uint16_t head,tail;
static volatile uint32_t dropped,uart_errors,last_rx;
static uint32_t start_at,deadline,seen_errors,seen_dropped,last_status,last_probe;
static uint8_t phase,query,ready;
static BLE_Receiver receiver;
void BLE_SetReceiver(BLE_Receiver cb){receiver=cb;}
static BLE_CommandHandler command_handler;
void BLE_SetCommandHandler(BLE_CommandHandler cb){command_handler=cb;}
uint8_t BLE_IsConnected(void){return ready && HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_4)==GPIO_PIN_RESET;}
static char reply[384];static unsigned reply_length;
static char test_command[16];
static uint8_t test_length,test_overflow;
/* No persistent configuration writes, resets or factory reloads. */
static const char *queries[]={"AT\r\n","AT+CIVER\r\n","AT+UART?\r\n","AT+MODE?\r\n","AT+UUID?\r\n"};
enum {BOOT,ENTER,QUERY,SEND_QUERY,EXIT,IDLE};
BLE_Status BLE_GetStatus(void)
{
    if(ready) return BLE_IsConnected()?BLE_STATUS_CONNECTED:BLE_STATUS_READY;
    return phase==IDLE?BLE_STATUS_ERROR:BLE_STATUS_STARTING;
}
static void log_line(const char *s)
{
#if BLE_UART_LOG_ENABLED
    HAL_UART_Transmit(&huart1,(uint8_t *)s,(uint16_t)strlen(s),100);
#else
    (void)s;
#endif
}
static void clear_reply(void) {reply_length=0;reply[0]=0;}
static HAL_StatusTypeDef send_text(const char *s)
{clear_reply();return HAL_UART_Transmit(&huart3,(uint8_t *)s,(uint16_t)strlen(s),50);}
static void leave_config(void)
{
    ready=0;log_line("BLE: leaving AT configuration; wait for OK\r\n");
    if(send_text("AT+ENTM\r\n")!=HAL_OK) {log_line("BLE: ENTM transmit failed; check USART3\r\n");phase=IDLE;return;}
    phase=EXIT;deadline=HAL_GetTick()+1200U;
}
HAL_StatusTypeDef BLE_Init(void)
{
    head=tail=0;dropped=uart_errors=0;seen_dropped=seen_errors=0;
    phase=BOOT;query=ready=0;test_length=test_overflow=0;clear_reply();
    start_at=last_rx=last_status=last_probe=HAL_GetTick();
    HAL_GPIO_WritePin(GPIOA,GPIO_PIN_15,GPIO_PIN_SET);
    HAL_StatusTypeDef status=HAL_UART_Receive_IT(&huart3,&rx_byte,1);
    log_line(status==HAL_OK?"BLE: USART3 RX armed (115200 8N1); read-only AT probe queued\r\n":"BLE: USART3 RX start failed\r\n");
    if(status!=HAL_OK)phase=IDLE;
    return status;
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *uart)
{
    if(uart->Instance!=USART3)return;
    uint16_t next=(uint16_t)((head+1U)%RX_SIZE);
    if(next==tail)dropped++;
    else {ring[head]=rx_byte;__DMB();head=next;}
    last_rx=HAL_GetTick();
    (void)HAL_UART_Receive_IT(&huart3,&rx_byte,1);
}
void HAL_UART_ErrorCallback(UART_HandleTypeDef *uart)
{
    if(uart->Instance!=USART3)return;
    uart_errors++;
    /* ORE recovery: HAL has ended the failed transfer before this callback.
     * For recoverable non-blocking errors the existing RX may still be busy.
     */
    __HAL_UART_CLEAR_OREFLAG(uart);
    if(uart->RxState==HAL_UART_STATE_READY)(void)HAL_UART_Receive_IT(uart,&rx_byte,1);
}
HAL_StatusTypeDef BLE_Send(const uint8_t *data,uint16_t size)
{
    if(!ready || !data || !size)return HAL_ERROR;
    return HAL_UART_Transmit(&huart3,(uint8_t *)data,size,100);
}
/* HI/HELLO are answered here; other complete lines go to the command handler.
 * CR/LF delimiters are preferred. A single write without a delimiter
 * is accepted after 150ms of UART silence. Overlong/binary input is discarded.
 */
static void finish_test_command(void)
{
    test_command[test_length]=0;
    for(unsigned i=0;i<test_length;i++)
        if(test_command[i]>='a' && test_command[i]<='z')test_command[i]=(char)(test_command[i]-'a'+'A');
    if(!test_overflow && (!strcmp(test_command,"HI") || !strcmp(test_command,"HELLO"))) {
        static const uint8_t pong[]="PONG\r\n";
        HAL_StatusTypeDef status=BLE_Send(pong,sizeof(pong)-1U);
        log_line(status==HAL_OK?"BLE TX: PONG (UART sent; check phone notification)\r\n":"BLE: PONG UART send failed\r\n");
    } else if(!test_overflow && test_length && command_handler)command_handler(test_command);
    test_length=test_overflow=0;
}
static void test_byte(uint8_t byte)
{
    if(byte=='\r' || byte=='\n') {finish_test_command();return;}
    if(byte<32U || byte>126U) {test_overflow=1;return;}
    if(test_length<sizeof(test_command)-1U)test_command[test_length++]=(char)byte;
    else test_overflow=1;
}
void BLE_Update(void)
{
    if(huart3.RxState==HAL_UART_STATE_READY)(void)HAL_UART_Receive_IT(&huart3,&rx_byte,1);
    if(dropped!=seen_dropped || uart_errors!=seen_errors) {
        char message[96];
        snprintf(message,sizeof(message),"BLE: RX fault errors=%lu dropped=%lu; discard partial data\r\n",(unsigned long)uart_errors,(unsigned long)dropped);log_line(message);
        seen_dropped=dropped;seen_errors=uart_errors;
        uint32_t mask=__get_PRIMASK();__disable_irq();tail=head;__set_PRIMASK(mask);
        /* Lost RX bytes do not end transparent mode: keep ready so BLE_Send still
         * works, and ignore the damaged line up to its end (or 150ms silence). */
        clear_reply();test_length=0;test_overflow=(uint8_t)(phase==IDLE && ready);
        if(receiver)receiver(0,0);
        if(phase==QUERY || phase==SEND_QUERY || phase==ENTER)leave_config();
        else if(phase==EXIT) {phase=IDLE;log_line("BLE: exit result unknown; power-cycle to retry probe\r\n");}
    }
    char chunk[129];uint8_t raw[128];unsigned raw_used=0,used=0;
    while(tail!=head && used<sizeof(chunk)-1U) {
        uint8_t byte=ring[tail];tail=(uint16_t)((tail+1U)%RX_SIZE);
        /* Keep debug output safe/plain; raw binary transport is future work. */
        char c=(byte>=32 && byte<=126)||byte=='\r'||byte=='\n'?(char)byte:'.';
        chunk[used++]=c;
        if(phase==IDLE && ready){if(receiver)raw[raw_used++]=byte;else test_byte(byte);}
        if(phase==ENTER || phase==QUERY || phase==EXIT) {
            if(reply_length<sizeof(reply)-1U) {reply[reply_length++]=c;reply[reply_length]=0;}
            else {log_line("BLE: AT response too long; abandoning probe\r\n");leave_config();break;}
        }
    }
    if(raw_used && receiver)receiver(raw,(uint16_t)raw_used);
    if(used) {chunk[used]=0;log_line("BLE RX: ");log_line(chunk);log_line("\r\n");}
    uint32_t now=HAL_GetTick();
    /* Retry read-only initialization only while STA says no wireless link.
     * Never inject AT retries into a live link just to change the UI label. */
    if(phase==IDLE && !ready && (uint32_t)(now-last_probe)>=5000U &&
       HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_4)==GPIO_PIN_SET) {
        uint32_t mask=__get_PRIMASK();__disable_irq();tail=head;__set_PRIMASK(mask);
        clear_reply();query=0;test_length=test_overflow=0;
        start_at=last_rx=last_probe=now;phase=BOOT;
    }
    if(phase==BOOT && (uint32_t)(now-start_at)>=600U && (uint32_t)(now-last_rx)>=150U) {
        log_line("BLE TX: +++a (no CRLF)\r\n");
        if(send_text("+++a")!=HAL_OK){phase=IDLE;return;}
        last_probe=now;phase=ENTER;deadline=now+1200U;
    } else if(phase==ENTER) {
        if(strstr(reply,"a+ok")) {phase=SEND_QUERY;query=0;clear_reply();}
        else if((int32_t)(now-deadline)>=0) {log_line("BLE: no configuration handshake; check power, baud and TX/RX. No reload performed.\r\n");leave_config();}
    } else if(phase==SEND_QUERY) {
        log_line("BLE TX: ");log_line(queries[query]);
        if(send_text(queries[query])!=HAL_OK){leave_config();return;}
        phase=QUERY;deadline=now+1200U;
    } else if(phase==QUERY) {
        if(strstr(reply,"ERROR")) {
            if(query==1U) {
                /* Version text is optional: this firmware rejects documented CIVER. */
                log_line("BLE: optional AT+CIVER unsupported; continue with UART/MODE/UUID\r\n");
                query++;clear_reply();phase=SEND_QUERY;
            } else {log_line("BLE: query rejected; stop probe\r\n");leave_config();}
        }
        else if(strstr(reply,"OK\r\n")) {
            query++;
            if(query<sizeof(queries)/sizeof(queries[0]))phase=SEND_QUERY;
            else leave_config();
        } else if((int32_t)(now-deadline)>=0) {log_line("BLE: query timeout; stop probe\r\n");leave_config();}
    } else if(phase==EXIT) {
        if(strstr(reply,"OK\r\n")) {ready=1;phase=IDLE;clear_reply();log_line("BLE: AT+ENTM acknowledged; transparent UART ready (not proof of a phone connection)\r\n");}
        else if((int32_t)(now-deadline)>=0) {phase=IDLE;ready=0;log_line("BLE: transparent mode result unknown; inspect module and power-cycle to retry\r\n");}
    }
    if(!receiver && phase==IDLE && ready && tail==head && (test_length || test_overflow) &&
       (uint32_t)(now-last_rx)>=150U)finish_test_command();
    if((uint32_t)(now-last_status)>=5000U) {
        last_status=now;
        log_line(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_4)==GPIO_PIN_RESET?"BLE STA: LOW (connected level; pin alone does not prove link)\r\n":"BLE STA: HIGH (disconnected level)\r\n");
    }
}
