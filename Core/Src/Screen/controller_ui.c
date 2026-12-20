#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("O2")
#endif
#include "controller_ui.h"
#include "controller_layout.h"
#include "controller_draw.h"
#include "screen_touch.h"
#include "atk_md0430.h"
#include "../IMU/imu.h"
#include "../BLE/ble.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
static uint8_t touch_ok,held,utility_previous,paused,zeroed,link_drawn,valid_drawn;
static uint32_t poll_at,touch_at,display_at;
static int dot_x,dot_y;
static uint8_t dot_valid,calibrating_drawn,flipped_drawn;
static char last_roll[24],last_pitch[24];
static int inside(int x,int y,int left,int top,int width,int height)
{return x>=left && x<left+width && y>=top && y<top+height;}
static void pad(int x,const char *key,const char *label,uint16_t color)
{
    ControllerDraw_Round(x,90,256,374,30,color);
    ControllerDraw_Centered(x,150,256,key,10,UI_BG,color);
    ControllerDraw_Centered(x,345,256,label,3,UI_BG,color);
}
static void press_border(int x,uint16_t color)
{
    Screen_LCD_FastFill(x+30,100,196,3,color);
    Screen_LCD_FastFill(x+30,451,196,3,color);
    Screen_LCD_FastFill(x+10,120,3,314,color);
    Screen_LCD_FastFill(x+243,120,3,314,color);
}
static void held_set(uint8_t next)
{
    uint8_t changed=held^next;
    if(changed&CONTROLLER_JUMP) press_border(16,(next&CONTROLLER_JUMP)?UI_WHITE:UI_CYAN);
    if(changed&CONTROLLER_FIRE) press_border(528,(next&CONTROLLER_FIRE)?UI_WHITE:UI_PINK);
    held=next;
}
static void pause_draw(void)
{
    ControllerDraw_Round(656,12,128,42,10,paused?UI_PINK:UI_WHITE);
    ControllerDraw_Round(659,15,122,36,8,UI_BG);
    ControllerDraw_Centered(659,17,122,paused?"RESUME":"PAUSE",2,UI_WHITE,UI_BG);
}
static void zero_draw(void)
{
    calibrating_drawn=IMU_IsCalibrating();
    if(!zeroed) {
        ControllerDraw_Round(292,384,216,72,16,0x9FE0);
        ControllerDraw_Round(296,388,208,64,12,0x1808);
        ControllerDraw_Centered(296,390,208,calibrating_drawn?"HOLD STILL":"ZERO",2,UI_WHITE,0x1808);
        ControllerDraw_Centered(296,425,208,calibrating_drawn?"AVERAGING...":"SET NEUTRAL",1,UI_WHITE,0x1808);
    }
 }
static void center_draw(void)
{
    Screen_LCD_FastFill(284,82,232,386,UI_BG);
    int cy=zeroed?254:198;
    calibrating_drawn=IMU_IsCalibrating();flipped_drawn=0;
    ControllerDraw_Centered(284,zeroed?148:92,232,"TILT CONTROL",2,UI_WHITE,UI_BG);
    atk_md0430_draw_circle(400,cy,68,UI_WHITE);
    atk_md0430_draw_circle(400,cy,67,UI_WHITE);
    Screen_LCD_FastFill(318,cy,165,2,UI_WHITE);
    Screen_LCD_FastFill(400,cy-82,2,165,UI_WHITE);
    zero_draw();
    last_roll[0]=last_pitch[0]=0;dot_valid=0;valid_drawn=255;
}
static void circle_dot(int x,int y,uint16_t color)
{
    for(int dy=-7;dy<=7;dy++) {
        int dx=(int)sqrtf((float)(49-dy*dy));
        Screen_LCD_FastFill(x-dx,y+dy,2*dx+1,1,color);
    }
}
static void ring_patch_point(int x,int y,int px,int py)
{
    if(abs(x-px)<=8 && abs(y-py)<=8) atk_md0430_draw_point(x,y,UI_WHITE);
}
static void restore_ring_patch(int cy,int px,int py)
{
    int dx=px-400,dy=py-cy;
    if(dx*dx+dy*dy<55*55) return;
    /* Same integer raster as the LCD driver, clipped to the erased 17x17 patch. */
    for(int r=67;r<=68;r++) {
        int x=-r,y=0,error=2-2*r;
        do {
            ring_patch_point(400-x,cy+y,px,py);ring_patch_point(400+x,cy+y,px,py);
            ring_patch_point(400+x,cy-y,px,py);ring_patch_point(400-x,cy-y,px,py);
            int e2=error;
            if(e2<=y) {y++;error+=y*2+1;if(-x==y && e2<=x)e2=0;}
            if(e2>x) {x++;error+=x*2+1;}
        } while(x<=0);
    }
}
static void attitude_draw(void)
{
    IMU_Sample sample;uint8_t valid=IMU_GetSample(&sample)==HAL_OK;
    int cy=zeroed?254:198;
    int dx=0,dy=0;
    if(valid) {
        /* Display only: 1deg center dead zone; at 90deg dot touches inner rim. */
        float angle=sample.tilt_deg;
        if(angle>1.0f && angle<175.0f) {
            float length=sqrtf(sample.tilt_x_deg*sample.tilt_x_deg+sample.tilt_y_deg*sample.tilt_y_deg);
            float radius=60.0f*(angle-1.0f)/89.0f;
            if(radius>60.0f) radius=60.0f; /* inner ring 67px - dot radius 7px */
            if(length>0.00001f) {dx=(int)(radius*sample.tilt_x_deg/length);dy=(int)(-radius*sample.tilt_y_deg/length);}
        }
    }
    uint8_t flipped=valid && sample.tilt_deg>=175.0f;
    if(flipped!=flipped_drawn) {
        Screen_LCD_FastFill(284,zeroed?148:92,232,32,UI_BG);
        ControllerDraw_Centered(284,zeroed?148:92,232,flipped?"FLIPPED":"TILT CONTROL",2,flipped?UI_PINK:UI_WHITE,UI_BG);
        flipped_drawn=flipped;
    }
    int x=400+dx,y=cy+dy;
    if(!dot_valid || x!=dot_x || y!=dot_y || valid!=valid_drawn || flipped) {
        if(dot_valid) {
            Screen_LCD_FastFill(dot_x-8,dot_y-8,17,17,UI_BG);
            restore_ring_patch(cy,dot_x,dot_y);
            if(dot_y-8<=cy+1 && dot_y+8>=cy) Screen_LCD_FastFill(dot_x-8,cy,17,2,UI_WHITE);
            if(dot_x-8<=401 && dot_x+8>=400) Screen_LCD_FastFill(400,dot_y-8,2,17,UI_WHITE);
        }
        circle_dot(x,y,flipped?UI_PINK:(valid?UI_CYAN:UI_MUTED));dot_x=x;dot_y=y;dot_valid=1;
    }
    char r[24],p[24];
    if(valid) {
        int rv=(int)(sample.tilt_x_deg*10.0f),pv=(int)(sample.tilt_y_deg*10.0f);
        snprintf(r,sizeof(r),"TILT X %c%3d.%d",rv<0?'-':'+',abs(rv)/10,abs(rv)%10);
        snprintf(p,sizeof(p),"TILT Y %c%3d.%d",pv<0?'-':'+',abs(pv)/10,abs(pv)%10);
    } else {strcpy(r,"TILT X   --.-");strcpy(p,"TILT Y   --.-");}
    if(strcmp(r,last_roll)) {ControllerDraw_Centered(284,zeroed?346:290,232,r,2,valid?UI_WHITE:UI_MUTED,UI_BG);strcpy(last_roll,r);}
    if(strcmp(p,last_pitch)) {ControllerDraw_Centered(284,zeroed?378:322,232,p,2,valid?UI_WHITE:UI_MUTED,UI_BG);strcpy(last_pitch,p);}
    valid_drawn=valid;
}
static void connection_draw(void)
{
    uint8_t linked=(uint8_t)BLE_GetStatus();
    if(linked==link_drawn) return;
    link_drawn=linked;
    Screen_LCD_FastFill(300,12,340,42,UI_BG);
    /* Stylized Bluetooth mark, actual status comes from BLE driver ready+STA. */
    uint16_t c=linked==BLE_STATUS_CONNECTED?UI_CYAN:(linked==BLE_STATUS_ERROR?UI_PINK:UI_MUTED);
    atk_md0430_draw_line(314,17,314,48,c);
    atk_md0430_draw_line(314,17,327,28,c);atk_md0430_draw_line(327,28,304,42,c);
    atk_md0430_draw_line(304,22,327,38,c);atk_md0430_draw_line(327,38,314,48,c);
    const char *labels[]={"BLE INIT","BLE READY","CONNECTED","BLE ERROR"};
    ControllerDraw_Text(342,18,labels[linked],2,(linked==BLE_STATUS_READY || linked==BLE_STATUS_CONNECTED)?0x07E0U:c,UI_BG);
}
void ControllerUI_Init(uint8_t available)
{
    touch_ok=available;held=utility_previous=paused=0;zeroed=IMU_IsZeroed();
    link_drawn=255;poll_at=touch_at=display_at=HAL_GetTick();
    Screen_LCD_FastFill(0,0,800,480,UI_BG);
    ControllerDraw_Text(18,12,"MOTIONPAD",3,UI_WHITE,UI_BG);
    Screen_LCD_FastFill(16,66,768,3,UI_CYAN);
    pad(16,"A","JUMP",UI_CYAN);pad(528,"B","FIRE",UI_PINK);
    pause_draw();center_draw();connection_draw();attitude_draw();
    if(!touch_ok) ControllerDraw_Text(292,465,"TOUCH UNAVAILABLE",1,UI_PINK,UI_BG);
}
uint8_t ControllerUI_IsPaused(void) {return paused;}
uint8_t ControllerUI_Buttons(void)
{
    IMU_Sample sample;
    return zeroed && !paused && touch_ok && IMU_GetSample(&sample)==HAL_OK ? held : 0;
}
void ControllerUI_Update(void)
{
    uint32_t now=HAL_GetTick();
    if(touch_ok && (uint32_t)(now-poll_at)>=5U) {
        ScreenTouchPoint points[5];uint8_t count=0;poll_at=now;
        HAL_StatusTypeDef status=ScreenTouch_Read(points,&count);
        if(status==HAL_OK) {
            uint8_t next=0,utility=0;touch_at=now;
            for(unsigned i=0;i<count;i++) {
                uint16_t x,y;if(!Controller_MapTouch(points[i].x,points[i].y,&x,&y)) continue;
                if(inside(x,y,16,90,256,374)) next|=CONTROLLER_JUMP;
                if(inside(x,y,528,90,256,374)) next|=CONTROLLER_FIRE;
                if(!zeroed && inside(x,y,292,384,216,72)) utility|=1U;
                if(inside(x,y,656,12,128,42)) utility|=2U;
            }
            if((utility&2U) && !(utility_previous&2U)) {paused=!paused;pause_draw();}
            if(count==1 && (utility&1U) && !(utility_previous&1U) && !next && IMU_Zero()==HAL_OK) {
                zeroed=1;center_draw();attitude_draw();
            }
            utility_previous=utility;held_set(next);
        } else if(status==HAL_ERROR) {utility_previous=0;held_set(0);}
        /* BUSY is not release, but stale/error touch must not stick actions. */
    }
    if((uint32_t)(now-touch_at)>250U) {utility_previous=0;held_set(0);}
    uint8_t calibrated=IMU_IsZeroed();
    if(calibrated!=zeroed) {zeroed=calibrated;center_draw();}
    else if(IMU_IsCalibrating()!=calibrating_drawn) zero_draw();
    if((uint32_t)(now-display_at)>=100U) {
        display_at=now;connection_draw();attitude_draw();
    }
}
