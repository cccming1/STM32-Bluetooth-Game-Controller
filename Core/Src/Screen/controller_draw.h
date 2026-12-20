#ifndef CONTROLLER_DRAW_H
#define CONTROLLER_DRAW_H
#include <stdint.h>
#define UI_BG 0x0022U
#define UI_CYAN 0x07FFU
#define UI_PINK 0xF819U
#define UI_WHITE 0xFFFFU
#define UI_MUTED 0x8432U
void ControllerDraw_Text(int x,int y,const char *text,unsigned scale,uint16_t ink,uint16_t paper);
void ControllerDraw_Centered(int x,int y,int width,const char *text,unsigned scale,uint16_t ink,uint16_t paper);
void ControllerDraw_Round(int x,int y,int width,int height,int radius,uint16_t color);
#endif
