#ifndef MOTIONPAD_IMU_MATH_H
#define MOTIONPAD_IMU_MATH_H
#include <stdint.h>
/* ST SFLP FIFO stores little-endian binary16 x/y/z, with nonnegative w. */
int IMUMath_Decode(const uint8_t raw[6], float xyzw[4], float *roll, float *pitch, float *yaw);
/* Output is conjugate(reference) * current, normalized; XYZW convention. */
int IMUMath_Relative(const float current[4],const float reference[4],float out[4],float *roll,float *pitch,float *yaw);
/* Normalize/sign-align a quaternion low-pass step; alpha in (0,1]. */
int IMUMath_Smooth(const float current[4],float state[4],float alpha);
/* Gravity-based tilt around neutral: heading/yaw about world gravity cancels. */
int IMUMath_Tilt(const float current[4],const float reference[4],float *x,float *y,float *angle);
#endif
