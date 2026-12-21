# BGC IMU Module Notes: ATK-MS6DSV

Date: 2026-12-20.

## Verified behavior

The ALIENTEK STM32F103ZET6 Elite board reads the ATK-MS6DSV (LSM6DSV16X) over
software I2C. Roll/Pitch/Yaw appear on USART1; the screen indicator and Chrome test
page follow tilt. STABLE8-R4 passed 10 consecutive MCU resets and a two-minute
continuous run at approximately 14.5 attitude samples/second without interruption.

## Wiring

Disconnect power before wiring according to the module labels.

| ATK-MS6DSV | Elite board |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SCL | PC6 |
| SDA | PC7 |
| SA0 | GND; I2C address 0x6A |
| INT | Unconnected |

The module includes I2C pull-ups. Configure PC6/PC7 as open-drain outputs,
initially High, with no internal pulls. Reserve these pins in the IOC configuration.
The vendor example uses PB10/PB11, which conflict with BLE here; do not copy its
pin configuration unchanged.

## Operation

The sensor's internal SFLP computes attitude. STM32 reads quaternion FIFO entries;
no custom fusion algorithm is required.

| Parameter | Setting |
|---|---|
| WHO_AM_I | 0x70 |
| Accelerometer / gyroscope | +/-4g / +/-2000dps, 30Hz |
| SFLP attitude | 15Hz |
| Acquisition | Foreground FIFO polling, no IMU interrupt |
| Serial logs | USART1, 115200 8N1, at most one line per 100ms |

The screen and game use gravity-based TILT X/Y, so heading drift is not interpreted
as tilt. Six-axis yaw has no magnetometer correction and can drift; it is only
shown in serial logs.

## Source and APIs

| Source | Responsibility |
|---|---|
| `Core/Src/IMU/imu.c`, `.h` | Startup, acquisition, calibration, automatic recovery |
| `imu_bus.c`, `.h` | PC6/PC7 software I2C |
| `imu_math.c`, `.h` | Quaternion conversion, filtering, gravity tilt |
| `lsm6dsv16x_reg.c`, `.h` | Original ST register driver |

Include `IMU/imu.h` in the user include section of `main.c`.

| API | Purpose |
|---|---|
| `IMU_Init()` | Verify ID, reset, and configure the sensor |
| `IMU_Update()` | Poll in the main loop; retry after faults |
| `IMU_GetSample(&sample)` | Latest valid pose; HAL_ERROR after over 1 second without fresh data |
| `IMU_Zero()` | Request calibration; hold still about 1-3 seconds |
| `IMU_IsZeroed()` | Check the successful calibration lock |

After global reset, the sensor temporarily stops acknowledging. Leave the bus
alone for `RESET_BOOT_MS=30U` and allow `RESET_TIMEOUT_MS=300U` for startup.
Measured reset completion was about 35ms. R3 treated the first missing ACK as fatal
and failed all 10 reset trials with `IMU FAIL: reset read`; R4 fixes this.

## Integration

Initialize the display first, then the IMU, then BLE:

```c
(void)Screen_Init();
(void)IMU_Init();
(void)BLE_Init();
```

Call `IMU_Update()` repeatedly in the main loop. Always check sample validity:

```c
IMU_Sample sample;
if (IMU_GetSample(&sample) == HAL_OK) {
    float x = sample.tilt_x_deg;
    float y = sample.tilt_y_deg;
    (void)x; (void)y;
}
```

## Calibration

1. After boot, hold a natural neutral grip and tap ZERO.
2. Stay still for about 1-3 seconds while a stable window is averaged.
3. On success ZERO disappears and cannot be used again until MCU restart.
4. Excess motion restarts collection; failure within the six-second request
   timeout cancels the request and allows another attempt.

Neutral is stored only in RAM. Power loss or MCU reset requires a new capture.

## Expected serial output

```text
IMU FW: STABLE8-R4 CPU=8MHz
IMU: MS6DSV PC6=SCL PC7=SDA SA0=GND addr=0x6A
IMU BUS: PC6/SCL=1 PC7/SDA=1 (idle expected 1/1)
IMU: WHO_AM_I=0x70 verified
IMU: sensor reset done in 35ms, retries=0
IMU OK: id=0x70 SFLP=15Hz CPU=8MHz accel=4g gyro=2000dps
IMU t=4172 seq=2 ROLL=82.16 PITCH=5.31 YAW=4.60 FIFO=1 REC=0
```

REC counts FIFO resynchronizations and should stay at zero or rise only rarely.

## Troubleshooting

1. Check VCC=3.3V, common ground, PC6=SCL, PC7=SDA, and grounded SA0.
2. Check the STABLE8-R4 marker; R3 has the known post-reset failure.
3. If IMU BUS is not 1/1, check wiring and power before changing code. An early
   SDA-low fault in this project was ultimately a wiring problem.
4. For no ACK at 0x6A, check power, swapped SDA/SCL, and SA0.
5. Startup/bus faults retry every 2 seconds; 3 seconds without data restarts the
   sensor. Repeated failures indicate the physical fault remains.
6. A screen value of `--.-` means no valid pose; inspect the serial startup stage.
7. Rising REC means the foreground loop is falling behind. Do not immediately
   raise sample rates; the 60Hz experiment previously stopped output.

Angle accuracy, long-duration drift, and recovery after a physical sensor
connection loss have not been measured on hardware.
