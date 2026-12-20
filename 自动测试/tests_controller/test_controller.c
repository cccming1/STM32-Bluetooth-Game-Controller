#include <stdint.h>
#include "controller_ui.h"
#include "controller_layout.h"
#include "controller_draw.h"
#include "screen_touch.h"
#include "atk_md0430_font.h"
#include "imu.h"
#include "ble.h"
#include <assert.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static uint16_t pixels[480][800];
static unsigned full_center_clears;
static uint32_t tick;
static uint8_t zeroed,calibrating,valid=1,zero_calls,linked;
static ScreenTouchPoint frame[5];static uint8_t fingers;
static HAL_StatusTypeDef touch_status=HAL_BUSY;
uint32_t HAL_GetTick(void) {return tick;}
uint8_t IMU_IsZeroed(void) {return zeroed;}
uint8_t IMU_IsCalibrating(void) {return calibrating;}
HAL_StatusTypeDef IMU_GetSample(IMU_Sample *out)
{memset(out,0,sizeof(*out));out->valid=valid;out->quaternion_xyzw[3]=1;return valid?HAL_OK:HAL_ERROR;}
HAL_StatusTypeDef IMU_Zero(void)
{zero_calls++;if(!valid || zeroed) return HAL_ERROR;calibrating=1;return HAL_BUSY;}
uint8_t BLE_IsConnected(void) {return linked;}
BLE_Status BLE_GetStatus(void) {return linked?BLE_STATUS_CONNECTED:BLE_STATUS_READY;}
HAL_StatusTypeDef ScreenTouch_Read(ScreenTouchPoint out[5],uint8_t *count)
{memcpy(out,frame,sizeof(frame));*count=fingers;HAL_StatusTypeDef s=touch_status;touch_status=HAL_BUSY;return s;}
void Screen_LCD_FastFill(uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint16_t c)
{assert(x+w<=800 && y+h<=480);if(x==284 && y==82 && w==232 && h==386) full_center_clears++;for(unsigned j=y;j<y+h;j++)for(unsigned i=x;i<x+w;i++)pixels[j][i]=c;}
void Screen_LCD_WriteRow(uint16_t x,uint16_t y,const uint16_t *data,uint16_t n)
{assert(x+n<=800 && y<480);memcpy(&pixels[y][x],data,n*2U);}
void atk_md0430_draw_point(uint16_t x,uint16_t y,uint16_t c)
{assert(x<800 && y<480);pixels[y][x]=c;}
void atk_md0430_draw_line(uint16_t x0,uint16_t y0,uint16_t x1,uint16_t y1,uint16_t c)
{
 int x=x0,y=y0,dx=abs((int)x1-x),sx=x<x1?1:-1,dy=-abs((int)y1-y),sy=y<y1?1:-1,e=dx+dy;
 for(;;){atk_md0430_draw_point(x,y,c);if(x==x1 && y==y1)break;int e2=2*e;if(e2>=dy){e+=dy;x+=sx;}if(e2<=dx){e+=dx;y+=sy;}}
}
void atk_md0430_draw_circle(uint16_t x,uint16_t y,uint16_t r,uint16_t c)
{for(int dy=-r;dy<=r;dy++){int dx=(int)roundf(sqrtf((float)(r*r-dy*dy)));atk_md0430_draw_point(x-dx,y+dy,c);atk_md0430_draw_point(x+dx,y+dy,c);}for(int dx=-r;dx<=r;dx++){int dy=(int)roundf(sqrtf((float)(r*r-dx*dx)));atk_md0430_draw_point(x+dx,y-dy,c);atk_md0430_draw_point(x+dx,y+dy,c);}}
static void save(const char *folder,const char *name)
{
 char path[1024];snprintf(path,sizeof(path),"%s/%s.ppm",folder,name);FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n800 480\n255\n");
 for(unsigned y=0;y<480;y++)for(unsigned x=0;x<800;x++){uint16_t c=pixels[y][x];unsigned char rgb[3]={(c>>11)*255/31,((c>>5)&63)*255/63,(c&31)*255/31};fwrite(rgb,1,3,f);}fclose(f);
}
static void step(void) {tick+=110;ControllerUI_Update();}
static void touches(int x0,int y0,int x1,int y1,unsigned count)
{fingers=count;touch_status=HAL_OK;if(count){frame[0].x=479-y0;frame[0].y=x0;}if(count>1){frame[1].x=479-y1;frame[1].y=x1;}step();}
int main(int argc,char **argv)
{
 uint16_t x,y;assert(Controller_MapTouch(0,0,&x,&y) && x==0 && y==479);
 assert(Controller_MapTouch(479,799,&x,&y) && x==799 && y==0);
 assert(!Controller_MapTouch(480,0,&x,&y));
 ControllerUI_Init(1);if(argc>1)save(argv[1],"controller-before-zero");
 touches(100,250,650,250,2);assert(ControllerUI_Buttons()==0); /* calibration gate */
 touches(0,0,0,0,0);valid=0;touches(400,420,0,0,1);assert(!zeroed);
 touches(0,0,0,0,0);valid=1;unsigned cleared=full_center_clears;touches(400,420,0,0,1);assert(calibrating && !zeroed);
 assert(full_center_clears==cleared); /* Pending text must not repaint the whole center. */
 zeroed=1;calibrating=0;step();
 assert(pixels[430][300]==UI_BG); /* ZERO region really cleared */
 assert(pixels[254][400]==UI_CYAN); /* Attitude display moved downward */
 unsigned calls=zero_calls;touches(400,420,0,0,1);assert(zero_calls==calls);
 linked=1;step();if(argc>1)save(argv[1],"controller-after-zero");
 ControllerUI_Init(1);touches(400,420,0,0,1);assert(zero_calls==calls && zeroed);
 touches(0,0,0,0,0);touches(100,250,650,250,2);assert(ControllerUI_Buttons()==3);
 touches(650,250,0,0,1);assert(ControllerUI_Buttons()==CONTROLLER_FIRE);
 touches(700,32,0,0,1);assert(ControllerUI_IsPaused() && ControllerUI_Buttons()==0);
 touches(700,32,0,0,1);assert(ControllerUI_IsPaused()); /* no hold repeat */
 touches(0,0,0,0,0);touches(700,32,0,0,1);assert(!ControllerUI_IsPaused());
 touches(100,250,0,0,1);assert(ControllerUI_Buttons()==1);valid=0;assert(ControllerUI_Buttons()==0);valid=1;
 touch_status=HAL_ERROR;step();assert(ControllerUI_Buttons()==0);
 touches(100,250,0,0,1);tick+=251;ControllerUI_Update();assert(ControllerUI_Buttons()==0);
 puts("PASS: landscape transform, bounds, one-shot ZERO UI, recenter, simultaneous pads, pause, stale IMU and touch release");
}
