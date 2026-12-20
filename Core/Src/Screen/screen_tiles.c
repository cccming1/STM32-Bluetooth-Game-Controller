/* Minimal 2-column x 3-row touch feedback demo, no animation compositor. */
#include "screen_tiles.h"
#include "screen_touch.h"
#include "screen_config.h"
#include "atk_md0430.h"
#include <stdio.h>
#include "../IMU/imu.h"
#define TILE_W 214U
#define TILE_H 200U
#define TILE_BG 0x0843U
static const uint16_t palette[12]={
    0xF980,0x07D4,0xFC40,0x783F,0xFFE0,0xF81F,
    0x05BF,0x87E0,0xFBAE,0xA81F,0x07FF,0xFD68
};
static uint8_t colors[6],hidden[6],held,available;
static const char *zero_status="HOLD STEADY";
static uint32_t return_at[6],poll_at,hits,rng;
static uint16_t tile_x(unsigned i) {return (uint16_t)(18U+(i%2U)*230U);}
static uint16_t tile_y(unsigned i) {return (uint16_t)(110U+(i/2U)*216U);}
static void paint(unsigned i,uint16_t color)
{
    Screen_LCD_FastFill(tile_x(i),tile_y(i),TILE_W,TILE_H,color);
    if(i==0) {
        atk_md0430_show_string(tile_x(i)+20,tile_y(i)+50,180,40,"ZERO",ATK_MD0430_LCD_FONT_32,0xFFFF);
        atk_md0430_show_string(tile_x(i)+20,tile_y(i)+105,180,25,(char *)zero_status,ATK_MD0430_LCD_FONT_16,0xFFFF);
    }
}
static void label(unsigned y,const char *s,uint16_t color)
{atk_md0430_show_string(18,y,444,25,(char *)s,ATK_MD0430_LCD_FONT_16,color);}
static void counter(void)
{
    char s[56];
    Screen_LCD_FastFill(18,68,444,25,TILE_BG);
    snprintf(s,sizeof(s),"HITS: %lu   REAPPEAR: %ums",(unsigned long)hits,(unsigned)SCREEN_TILE_PAUSE_MS);
    label(70,s,0xFFE0);
}
static unsigned next_random(void)
{
    rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;
}
static uint8_t new_color(unsigned tile)
{
    unsigned first=next_random()%12U;
    for(unsigned j=0;j<12;j++) {
        unsigned c=(first+j)%12U;uint8_t used=(c==colors[tile]);
        for(unsigned k=0;k<6;k++)if(k!=tile && colors[k]==c)used=1;
        if(!used)return (uint8_t)c;
    }
    return (uint8_t)((colors[tile]+1U)%12U);
}
void ScreenTiles_Init(uint8_t touch_ok)
{
    available=touch_ok;held=0;hits=0;poll_at=HAL_GetTick();zero_status="HOLD STEADY";
    rng=0x6493C58DU^poll_at;if(!rng)rng=1;
    Screen_LCD_FastFill(0,0,480,800,TILE_BG);
    label(14,"MOTIONPAD / TOUCH TEST",0x07FF);
    label(42,"Hold controller steady, then tap ZERO.",0xFFFF);
    for(unsigned i=0;i<6;i++) {colors[i]=(uint8_t)i;hidden[i]=0;return_at[i]=0;paint(i,palette[i]);}
    counter();
    label(767,available?"One tap per press. Lift to tap again.":"Touch unavailable: check UART / wiring.",0xFFFF);
}
void ScreenTiles_Update(void)
{
    uint32_t now=HAL_GetTick();
    /* Poll before painting so a press isn't held behind a redraw. */
    if(available && (uint32_t)(now-poll_at)>=SCREEN_POLL_MS) {
        poll_at=now;ScreenTouchPoint points[5];uint8_t count=0;
        HAL_StatusTypeDef result=ScreenTouch_Read(points,&count);
        if(result==HAL_OK) {
            if(!count)held=0;
            else if(!held) {
                held=1; /* Holding, dragging or additional fingers cannot repeat. */
                unsigned x=points[0].x,y=points[0].y;
                for(unsigned i=0;i<6;i++) {
                    if(!hidden[i] && x>=tile_x(i) && x<tile_x(i)+TILE_W &&
                       y>=tile_y(i) && y<tile_y(i)+TILE_H) {
                        if(i==0) {
                            zero_status=IMU_Zero()==HAL_OK?"ZERO SET":"NO FRESH IMU";
                            paint(i,palette[colors[i]]);hits++;counter();break;
                        }
                        hidden[i]=1;paint(i,TILE_BG);hits++;
                        return_at[i]=HAL_GetTick()+SCREEN_TILE_PAUSE_MS;
                        counter();break;
                    }
                }
            }
        }
        /* HAL_BUSY/errors don't fabricate releases or create false taps. */
    }
    now=HAL_GetTick();
    for(unsigned i=0;i<6;i++)if(hidden[i] && (int32_t)(now-return_at[i])>=0) {
        colors[i]=new_color(i);paint(i,palette[colors[i]]);hidden[i]=0;
    }
}
