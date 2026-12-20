#ifndef CONTROLLER_LAYOUT_H
#define CONTROLLER_LAYOUT_H
#include <stdint.h>
#define UI_WIDTH 800
#define UI_HEIGHT 480
/* Matches LCD DISP_DIR_90 / MV+MX. GT911 remains native 480x800. */
static inline int Controller_MapTouch(uint16_t raw_x,uint16_t raw_y,uint16_t *x,uint16_t *y)
{
    if(!x || !y || raw_x>=480U || raw_y>=800U) return 0;
    *x=raw_y;*y=(uint16_t)(479U-raw_x);return 1;
}
#endif
