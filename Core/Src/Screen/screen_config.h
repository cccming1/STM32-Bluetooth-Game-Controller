#ifndef SCREEN_CONFIG_H
#define SCREEN_CONFIG_H
/* Landscape 800x480 motion controller. Rotation is owned by screen.c. */
/* Silence USART1 screen diagnostics while bringing up the IMU. */
#define SCREEN_UART_LOG_ENABLED 0
#define SCREEN_TOUCH_ENABLED 1
#define SCREEN_POLL_MS 1U
#define SCREEN_TILE_PAUSE_MS 80U
#endif
