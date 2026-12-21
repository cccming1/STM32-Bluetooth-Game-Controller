# ATK-MS6DSV: current STABLE8-R4 configuration

VCC=3.3V, GND common, SCL=PC6, SDA=PC7, SA0=GND (0x6A), INT unconnected.
No wiring or CubeMX changes. Runtime remains generated HSI 8MHz; the AppClock_Init
experiment is disabled. Hot project-owned C files request GCC O2 optimization
locally even when the IDE Debug configuration is O0. Host Clang ignores that pragma.

## Acquisition and processing

WHO_AM_I must be 0x70. Accel/gyro ODR=30Hz, SFLP=15Hz, accel +/-4g, gyro +/-2000dps.
FIFO is polled in foreground and cheap raw reads drain a bounded queue, with only
the newest quaternion receiving expensive conversion/filter/projection. seq counts
received quaternion frames. Display and serial each target at most 10 updates/sec.

A FIFO overrun or >32 queued entries triggers BYPASS -> STREAM resync. It invalidates
the cached sample/filter but does not reset SFLP, neutral or the boot calibration lock.
A pending ZERO request survives a FIFO gap: its stable window restarts within the
original request timeout. This is distinct from stale data or I2C failure, which
still cancels the request. REC counts resyncs and should not climb continually.
Resync is a recovery mechanism, not proof the real-time throughput is adequate.

## Start and automatic recovery (STABLE8-R4)

After the global reset the sensor does not ACK for a while. The driver leaves the bus
alone for 30ms, then keeps polling until 300ms; a missing ACK before that is normal.
USART1 prints `IMU: sensor reset done in ..ms, retries=..`. Up to R3 the first missing
ACK was fatal (`IMU FAIL: reset read`) and nothing tried again until an MCU reset.
A failed start or a bus error is retried every 2s; 3s without data restarts the sensor
too. The captured neutral and its lock are kept. Tilt is gravity based and stays valid;
yaw (serial log only) starts again from zero.
Bus recovery always gives 9 clocks: an MCU-only reset can stop the sensor mid-byte,
where SDA high may be just a data bit. `tests/tests_imu_bus` checks every such point.

## One neutral capture per boot

Tap ZERO while holding a natural neutral grip. The button says HOLD STILL; 1-3s
is usual when still, including initial settling. It averages at least a 1s window
and 20 fresh quaternion outputs. >2 degrees motion restarts the window. The request
cancels after 6s without success, or on stale data; failed attempts may be retried.
Successful capture hides ZERO and locks it until MCU restart. No automatic
re-centering or flash persistence occurs. IMU_Init cannot bypass an existing lock.

Quaternion filtering is normalized/sign-aligned with alpha=dt/(35+dt), in milliseconds.
Relative XYZW quaternion/Euler angles use inverse(neutral)*current. The screen's
TILT X/Y instead use gravity inclination in a fixed tangent basis at neutral, so
heading drift is not treated as tilt. This does not remove physical gyro bias or
six-axis yaw drift. It does not show every three-dimensional rotation as dot motion.
Gravity tilt azimuth is undefined when exactly inverted; UI shows FLIPPED near it.
There is a 1 degree visual center dead zone; raw reported tilt angles are preserved.

ST register driver files retain original licenses. The chip's internal SFLP bias
handling is used; the supplied unbounded gbias_set helper is not called. ST says
bias is estimated while stationary and used for game rotation:
https://community.st.com/mems-sensors-48/lsm6dsv16x-gyroscope-bias-139080

## Evidence

Current connection, sustained throughput and zero UI behavior require hardware
verification. Host tests verify math, average capture, FIFO-gap continuation,
boot lock and recovery under simulated production/stalls, not real bus timing.
Previous 60Hz/64MHz experiments failed real-world checks; they are not current settings.
