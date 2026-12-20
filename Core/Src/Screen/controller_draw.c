#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("O2")
#endif
#include "controller_draw.h"
#include "controller_layout.h"
#include "atk_md0430.h"
#include <math.h>
#include <string.h>
/* Compact bold ASCII atlas; original font license is preserved. */
extern const uint8_t controller_font[95][16];
static uint16_t row[UI_WIDTH];
void ControllerDraw_Text(int x,int y,const char *s,unsigned scale,uint16_t ink,uint16_t paper)
{
    if(!s || !scale || x<0 || y<0) return;
    unsigned chars=(unsigned)strlen(s),width=chars*8U*scale,height=16U*scale;
    if(x>=UI_WIDTH || y>=UI_HEIGHT) return;
    if(width>(unsigned)(UI_WIDTH-x)) width=(unsigned)(UI_WIDTH-x);
    if(height>(unsigned)(UI_HEIGHT-y)) height=(unsigned)(UI_HEIGHT-y);
    for(unsigned iy=0;iy<height;iy++) {
        unsigned gy=iy/scale;
        for(unsigned ix=0;ix<width;ix++) {
            unsigned gx=ix/scale,index=gx/8U,col=gx%8U;
            unsigned ch=(unsigned char)s[index];
            uint8_t byte=(ch>=32 && ch<=126)?controller_font[ch-32][gy]:0;
            row[ix]=(byte&(0x80U>>col))?ink:paper;
        }
        Screen_LCD_WriteRow((uint16_t)x,(uint16_t)(y+iy),row,(uint16_t)width);
    }
}
void ControllerDraw_Centered(int x,int y,int width,const char *s,unsigned scale,uint16_t ink,uint16_t paper)
{
    int text_width=(int)(strlen(s)*8U*scale);
    ControllerDraw_Text(x+(width-text_width)/2,y,s,scale,ink,paper);
}
void ControllerDraw_Round(int x,int y,int w,int h,int r,uint16_t color)
{
    if(r<0 || w<2*r || h<2*r) return;
    Screen_LCD_FastFill(x,y+r,w,h-2*r,color);
    for(int i=0;i<r;i++) {
        int dy=r-i-1,dx=(int)sqrtf((float)(r*r-dy*dy));
        Screen_LCD_FastFill(x+r-dx,y+i,w-2*r+2*dx,1,color);
        Screen_LCD_FastFill(x+r-dx,y+h-1-i,w-2*r+2*dx,1,color);
    }
}
