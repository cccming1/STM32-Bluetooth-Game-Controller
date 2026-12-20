#include "screen.h"
#include "atk_md0430.h"
#include "screen_touch.h"
#include "controller_ui.h"
#include <stdio.h>
#include <string.h>
#if SCREEN_UART_LOG_ENABLED
extern UART_HandleTypeDef huart1;
#endif
static uint8_t lcd_ready, touch_ready;
static void log_line(const char *s)
{
#if SCREEN_UART_LOG_ENABLED
    HAL_UART_Transmit(&huart1,(uint8_t *)s,(uint16_t)strlen(s),100);
#else
    (void)s;
#endif
}
HAL_StatusTypeDef Screen_Init(void)
{
    char message[96],pid[5]={0};
    lcd_ready=touch_ready=0;
    snprintf(message,sizeof(message),"SCREEN: FSMC Bank4 CPU=%luMHz\r\n",(unsigned long)(SystemCoreClock/1000000U));
    log_line(message);
    if (atk_md0430_init()!=ATK_MD0430_EOK) {
        snprintf(message,sizeof(message),"SCREEN LCD FAIL id=0x%04X: check socket, power and FSMC\r\n",Screen_LCD_ChipID());
        log_line(message);
        return HAL_ERROR;
    }
    if(atk_md0430_set_disp_dir(ATK_MD0430_LCD_DISP_DIR_90)!=ATK_MD0430_EOK) return HAL_ERROR;
    lcd_ready=1;
    snprintf(message,sizeof(message),"SCREEN LCD OK id=0x%04X 800x480\r\n",Screen_LCD_ChipID());
    log_line(message);
#if SCREEN_TOUCH_ENABLED
    touch_ready=ScreenTouch_Init(pid)==HAL_OK;
    snprintf(message,sizeof(message),"SCREEN TOUCH %s pid=%s\r\n",touch_ready ? "OK" : "FAIL",touch_ready ? pid : "unknown");
    log_line(message);
#else
    (void)pid;
#endif
    ControllerUI_Init(touch_ready);
    log_line("SCREEN: landscape controller ready\r\n");
    return HAL_OK;
}
void Screen_Update(void)
{
    if (!lcd_ready) return;
    ControllerUI_Update();
}
