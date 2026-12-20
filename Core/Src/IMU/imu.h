#ifndef MOTIONPAD_IMU_H
#define MOTIONPAD_IMU_H
#include "stm32f1xx_hal.h"
typedef struct {
    /* Relative to captured neutral after IMU_Zero; sensor attitude before it. */
    float roll_deg,pitch_deg,yaw_deg;
    float quaternion_xyzw[4];
    /* Heading-independent gravity tilt in neutral tangent axes. */
    float tilt_x_deg,tilt_y_deg,tilt_deg;
    uint32_t timestamp_ms,sequence;
    uint8_t valid;
} IMU_Sample;
/* Call after GPIO/UART setup and blocking screen initialization, before BLE_Init.
 * Re-running Init is allowed before neutral capture only. SA0=GND, INT unused.
 */
HAL_StatusTypeDef IMU_Init(void);
void IMU_Update(void);
/* Foreground only. One successful neutral capture per hardware boot. */
HAL_StatusTypeDef IMU_Zero(void);
uint8_t IMU_IsZeroed(void);
uint8_t IMU_IsCalibrating(void);
/* Returns HAL_OK only if a sample arrived in the last 1000ms. */
HAL_StatusTypeDef IMU_GetSample(IMU_Sample *out);
#endif
