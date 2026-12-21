/**
 ****************************************************************************************************
 * @file        atk_md0430.h
 * @author      ALIENTEK team
 * @version     V1.0
 * @date        2022-06-21
 * @brief       ATK-MD0430 module driver implementation
 * @license     Copyright (c) 2020-2032, Guangzhou Xingyi Electronic Technology Co., Ltd.
 ****************************************************************************************************
 * @attention
 *
 * Target platform: ALIENTEK STM32F103 development board
 * Video tutorials:www.yuanzige.com
 * Technical forum:www.openedv.com
 * Company website:www.alientek.com
 * Store:openedv.taobao.com
 *
 ****************************************************************************************************
 */

#ifndef __ATK_MD0430_H
#define __ATK_MD0430_H

#include "screen_port.h"

/* Define ATK-MD0430 module LCD dimensions */
#define ATK_MD0430_LCD_WIDTH            480
#define ATK_MD0430_LCD_HEIGHT           800

/* Enable or disable ATK-MD0430 module touch */
#define ATK_MD0430_USING_TOUCH          0

/* Define ATK-MD0430 module enabled fonts */
#define ATK_MD0430_FONT_12              1
#define ATK_MD0430_FONT_16              1
#define ATK_MD0430_FONT_24              1
#define ATK_MD0430_FONT_32              1

/* Touch enabled by default */
#ifndef ATK_MD0430_USING_TOUCH
#define ATK_MD0430_USING_TOUCH 1
#endif

/* 12-pixel font enabled by default */
#if ((ATK_MD0430_FONT_12 == 0) && (ATK_MD0430_FONT_16 == 0) && (ATK_MD0430_FONT_24 == 0) && (ATK_MD0430_FONT_32 == 0))
#undef ATK_MD0430_FONT_12
#defien ATK_MD0430_FONT_12 1
#endif

/* Include headers */
#if (ATK_MD0430_USING_TOUCH != 0)
#include "atk_md0430_touch.h"
#endif

/* Pin definitions */
#define ATK_MD0430_BL_GPIO_PORT         GPIOB
#define ATK_MD0430_BL_GPIO_PIN          GPIO_PIN_0
#define ATK_MD0430_BL_GPIO_CLK_ENABLE() do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)

/* GPIO operations */
#define ATK_MD0430_BL(x)                do{ x ?                                                                                 \
                                            HAL_GPIO_WritePin(ATK_MD0430_BL_GPIO_PORT, ATK_MD0430_BL_GPIO_PIN, GPIO_PIN_SET) :  \
                                            HAL_GPIO_WritePin(ATK_MD0430_BL_GPIO_PORT, ATK_MD0430_BL_GPIO_PIN, GPIO_PIN_RESET); \
                                        }while(0)

/* ATK-MD0430 module LCD scan direction enumeration */
typedef enum
{
    ATK_MD0430_LCD_SCAN_DIR_L2R_U2D = 0x0000,   /* left to right, top to bottom */
    ATK_MD0430_LCD_SCAN_DIR_L2R_D2U = 0x0080,   /* left to right, bottom to top */
    ATK_MD0430_LCD_SCAN_DIR_R2L_U2D = 0x0040,   /* right to left, top to bottom */
    ATK_MD0430_LCD_SCAN_DIR_R2L_D2U = 0x00C0,   /* right to left, bottom to top */
    ATK_MD0430_LCD_SCAN_DIR_U2D_L2R = 0x0020,   /* top to bottom, left to right */
    ATK_MD0430_LCD_SCAN_DIR_U2D_R2L = 0x0060,   /* top to bottom, right to left */
    ATK_MD0430_LCD_SCAN_DIR_D2U_L2R = 0x00A0,   /* bottom to top, left to right */
    ATK_MD0430_LCD_SCAN_DIR_D2U_R2L = 0x00E0,   /* bottom to top, right to left */
} atk_md0430_lcd_scan_dir_t;

/* ATK-MD0430 module LCD rotation enumeration */
typedef enum
{
    ATK_MD0430_LCD_DISP_DIR_0 = 0x00,           /* Rotate LCD clockwise by 0 degrees */
    ATK_MD0430_LCD_DISP_DIR_90,                 /* Rotate LCD clockwise by 90 degrees */
    ATK_MD0430_LCD_DISP_DIR_180,                /* Rotate LCD clockwise by 180 degrees */
    ATK_MD0430_LCD_DISP_DIR_270,                /* Rotate LCD clockwise by 270 degrees */
} atk_md0430_lcd_disp_dir_t;

/* ATK-MD0430 module LCD font enumeration */
typedef enum
{
#if (ATK_MD0430_FONT_12 != 0)
    ATK_MD0430_LCD_FONT_12,             /* 12-pixel font */
#endif
#if (ATK_MD0430_FONT_16 != 0)
    ATK_MD0430_LCD_FONT_16,             /* 16-pixel font */
#endif
#if (ATK_MD0430_FONT_24 != 0)
    ATK_MD0430_LCD_FONT_24,             /* 24-pixel font */
#endif
#if (ATK_MD0430_FONT_32 != 0)
    ATK_MD0430_LCD_FONT_32,             /* 32-pixel font */
#endif
} atk_md0430_lcd_font_t;

/* ATK-MD0430 module LCD number display mode enumeration */
typedef enum
{
    ATK_MD0430_NUM_SHOW_NOZERO = 0x00,  /* Hide leading zeros */
    ATK_MD0430_NUM_SHOW_ZERO,           /* Show leading zeros */
} atk_md0430_num_mode_t;

/* Common colors (RGB565) */
#define ATK_MD0430_WHITE        0xFFFF
#define ATK_MD0430_BLACK        0x0000
#define ATK_MD0430_BLUE         0x001F
#define ATK_MD0430_BRED         0XF81F
#define ATK_MD0430_GRED         0XFFE0
#define ATK_MD0430_GBLUE        0X07FF
#define ATK_MD0430_RED          0xF800
#define ATK_MD0430_MAGENTA      0xF81F
#define ATK_MD0430_GREEN        0x07E0
#define ATK_MD0430_CYAN         0x7FFF
#define ATK_MD0430_YELLOW       0xFFE0
#define ATK_MD0430_BROWN        0XBC40
#define ATK_MD0430_BRRED        0XFC07
#define ATK_MD0430_GRAY         0X8430

/* Error codes */
#define ATK_MD0430_EOK          0   /* No error */
#define ATK_MD0430_ERROR        1   /* Error */
#define ATK_MD0430_EINVAL       2   /* Invalid argument */

/* API functions */
uint16_t Screen_LCD_ChipID(void);
uint8_t atk_md0430_init(void);                                                                                                                          /* ATK-MD0430 module initialization */
uint16_t atk_md0430_get_lcd_width(void);                                                                                                                /* Get ATK-MD0430 module LCD width */
uint16_t atk_md0430_get_lcd_height(void);                                                                                                               /* Get ATK-MD0430 module LCD height */
void atk_md0430_backlight_on(void);                                                                                                                     /* Enable ATK-MD0430 module LCD backlight */
void atk_md0430_backlight_off(void);                                                                                                                    /* Disable ATK-MD0430 module LCD backlight */
void atk_md0430_display_on(void);                                                                                                                       /* Enable ATK-MD0430 module LCD display */
void atk_md0430_display_off(void);                                                                                                                      /* Disable ATK-MD0430 module LCD display */
uint8_t atk_md0430_set_scan_dir(atk_md0430_lcd_scan_dir_t scan_dir);                                                                                    /* Set ATK-MD0430 module LCD scan direction */
uint8_t atk_md0430_set_disp_dir(atk_md0430_lcd_disp_dir_t disp_dir);                                                                                    /* Set ATK-MD0430 module LCD display orientation */
atk_md0430_lcd_scan_dir_t atk_md0430_get_scan_dir(void);                                                                                                /* Get ATK-MD0430 module LCD scan direction */
atk_md0430_lcd_disp_dir_t atk_md0430_get_disp_dir(void);                                                                                                /* Get ATK-MD0430 module LCD display orientation */
void atk_md0430_fill(uint16_t xs, uint16_t ys, uint16_t xe, uint16_t ye, uint16_t color);                                                               /* ATK-MD0430 module fill an LCD region */
void atk_md0430_clear(uint16_t color);                                                                                                                  /* ATK-MD0430 module clear the LCD */
void atk_md0430_draw_point(uint16_t x, uint16_t y, uint16_t color);                                                                                     /* ATK-MD0430 module draw an LCD pixel */
uint16_t atk_md0430_read_point(uint16_t x, uint16_t y);                                                                                                 /* ATK-MD0430 module read an LCD pixel */
void atk_md0430_draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);                                                          /* ATK-MD0430 module draw an LCD line */
void atk_md0430_draw_rect(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);                                                          /* ATK-MD0430 module draw an LCD rectangle outline */
void atk_md0430_draw_circle(uint16_t x, uint16_t y, uint16_t r, uint16_t color);                                                                        /* ATK-MD0430 module draw an LCD circle outline */
void atk_md0430_show_char(uint16_t x, uint16_t y, char ch, atk_md0430_lcd_font_t font, uint16_t color);                                                 /* ATK-MD0430 module display one character */
void atk_md0430_show_string(uint16_t x, uint16_t y, uint16_t width, uint16_t height, char *str, atk_md0430_lcd_font_t font, uint16_t color);            /* ATK-MD0430 module display a string */
void atk_md0430_show_xnum(uint16_t x, uint16_t y, uint32_t num, uint8_t len, atk_md0430_num_mode_t mode, atk_md0430_lcd_font_t font, uint16_t color);   /* ATK-MD0430 module display a number with optional leading zeros */
void atk_md0430_show_num(uint16_t x, uint16_t y, uint32_t num, uint8_t len, atk_md0430_lcd_font_t font, uint16_t color);                                /* ATK-MD0430 module display a number without leading zeros */
void atk_md0430_show_pic(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t *pic);                                                        /* ATK-MD0430 module display an LCD image */

void Screen_LCD_WriteRow(uint16_t x,uint16_t y,const uint16_t *pixels,uint16_t count);

void Screen_LCD_FastFill(uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint16_t color);

#endif
