#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("O2")
#endif
/* ATK-MS6DSV bring-up based on the supplied ALIENTEK SFLP demo and ST driver.
 * Polls hardware-fused quaternion FIFO; no floating-point printf dependency.
 */
#include "imu.h"
#include "imu_bus.h"
#include "imu_math.h"
#include "lsm6dsv16x_reg.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
extern UART_HandleTypeDef huart1;
static stmdev_ctx_t sensor={.write_reg=IMUBus_Write,.read_reg=IMUBus_Read};
static IMU_Sample sample;
static float raw_quaternion[4],neutral[4];
static uint8_t neutral_set,filter_ready,calibrating;
static uint32_t fifo_recoveries;
static uint32_t capture_at,window_at;
static unsigned window_count;
static float window_anchor[4],window_sum[4];
static uint8_t online,stale_reported;
static uint32_t poll_at,print_at,started_at,sensor_boot_at,retry_at;
#define RESET_BOOT_MS 30U    /* no bus traffic while the sensor reboots itself */
#define RESET_TIMEOUT_MS 300U
#define RETRY_MS 2000U       /* after a failed start or a bus error */
#define RESTART_STALE_MS 3000U /* sensor answers but sends no data, e.g. it lost power */
static void log_line(const char *s)
{(void)HAL_UART_Transmit(&huart1,(uint8_t *)s,(uint16_t)strlen(s),100);}
static HAL_StatusTypeDef fault(const char *reason)
{
    online=0;sample.valid=0;calibrating=0;filter_ready=0;retry_at=HAL_GetTick();
    log_line("IMU FAIL: ");log_line(reason);
    log_line("; retrying every 2s, check wiring/power if it persists\r\n");
    return HAL_ERROR;
}
/* The sensor does not acknowledge its address for a while after a global reset.
 * That is normal, so only a missing answer at the deadline is a failure. */
static const char *wait_reset(void)
{
    uint32_t begin=HAL_GetTick();unsigned silent=0;
    HAL_Delay(RESET_BOOT_MS);
    for(;;) {
        lsm6dsv16x_reset_t state=LSM6DSV16X_GLOBAL_RST;
        int32_t result=lsm6dsv16x_reset_get(&sensor,&state);
        uint32_t elapsed=HAL_GetTick()-begin;
        if(result==0 && state==LSM6DSV16X_READY) {
            char s[64];snprintf(s,sizeof(s),"IMU: sensor reset done in %lums, retries=%u\r\n",(unsigned long)elapsed,silent);
            log_line(s);return NULL;
        }
        if(elapsed>=RESET_TIMEOUT_MS) return result!=0?"reset read":"reset timeout";
        silent++;HAL_Delay(2);
    }
}
/* Bus, reset and configuration. Keeps the captured neutral pose, so it is also
 * used to recover a running controller. Tilt is gravity based and stays valid;
 * only the free-running yaw starts again from zero. */
static HAL_StatusTypeDef sensor_start(void)
{
    uint8_t id=0;
    online=stale_reported=filter_ready=calibrating=0;sample.valid=0;
    log_line("IMU: MS6DSV PC6=SCL PC7=SDA SA0=GND addr=0x6A\r\n");
    HAL_StatusTypeDef bus_status=IMUBus_Init();
    uint8_t lines=IMUBus_ReadLines();
    char bus_message[96];
    snprintf(bus_message,sizeof(bus_message),"IMU BUS: PC6/SCL=%u PC7/SDA=%u (idle expected 1/1)\r\n",
             (unsigned)(lines&1U),(unsigned)((lines>>1)&1U));
    log_line(bus_message);
    if(bus_status!=HAL_OK) {
        unsigned pulled=IMUBus_ProbeSDA();
        snprintf(bus_message,sizeof(bus_message),"IMU DIAG: SDA with weak pull-up=%u (0=held LOW, 1=can rise)\r\n",pulled);
        log_line(bus_message);
        if(!(lines&1U) || !pulled || IMUBus_EnableSDAWeakPullup()!=HAL_OK)
            return fault("I2C bus stuck LOW");
        log_line("IMU DIAG: slow SDA weak-pull-up mode; verifying device ID\r\n");
    }
    fifo_recoveries=0;
    HAL_Delay(20);
    /* An MCU-only reset can leave the sensor on its embedded register page. */
    if(lsm6dsv16x_mem_bank_set(&sensor,LSM6DSV16X_MAIN_MEM_BANK)!=0) return fault("I2C no ACK/read failed at 0x6A");
    if(lsm6dsv16x_device_id_get(&sensor,&id)!=0) return fault("I2C no ACK/read failed at 0x6A");
    if(id!=LSM6DSV16X_ID) {
        char s[64];snprintf(s,sizeof(s),"WHO_AM_I=0x%02X expected=0x70",id);
        return fault(s);
    }
    log_line("IMU: WHO_AM_I=0x70 verified\r\n");
    if(lsm6dsv16x_reset_set(&sensor,LSM6DSV16X_GLOBAL_RST)!=0) return fault("reset write");
    const char *reset_error=wait_reset();
    if(reset_error) return fault(reset_error);
#define CONFIG(call) do { if((call)!=0) return fault(#call); } while(0)
    CONFIG(lsm6dsv16x_block_data_update_set(&sensor,PROPERTY_ENABLE));
    CONFIG(lsm6dsv16x_auto_increment_set(&sensor,PROPERTY_ENABLE));
    CONFIG(lsm6dsv16x_fifo_mode_set(&sensor,LSM6DSV16X_BYPASS_MODE));
    CONFIG(lsm6dsv16x_sflp_game_rotation_set(&sensor,PROPERTY_DISABLE));
    CONFIG(lsm6dsv16x_xl_data_rate_set(&sensor,LSM6DSV16X_ODR_AT_30Hz));
    CONFIG(lsm6dsv16x_gy_data_rate_set(&sensor,LSM6DSV16X_ODR_AT_30Hz));
    CONFIG(lsm6dsv16x_xl_full_scale_set(&sensor,LSM6DSV16X_4g));
    CONFIG(lsm6dsv16x_gy_full_scale_set(&sensor,LSM6DSV16X_2000dps));
    CONFIG(lsm6dsv16x_fifo_watermark_set(&sensor,1));
    lsm6dsv16x_fifo_sflp_raw_t batch={0};batch.game_rotation=1;
    CONFIG(lsm6dsv16x_fifo_sflp_batch_set(&sensor,batch));
    CONFIG(lsm6dsv16x_fifo_mode_set(&sensor,LSM6DSV16X_STREAM_MODE));
    CONFIG(lsm6dsv16x_sflp_data_rate_set(&sensor,LSM6DSV16X_SFLP_15Hz));
    /* Use reset/default bias handling; explicit gbias_set has unbounded waits
     * in this supplied ST driver and is unnecessary for first bring-up. */
    CONFIG(lsm6dsv16x_sflp_game_rotation_set(&sensor,PROPERTY_ENABLE));
#undef CONFIG
    online=1;poll_at=print_at=started_at=HAL_GetTick();sensor_boot_at=started_at;
    char boot[96];
    snprintf(boot,sizeof(boot),"IMU OK: id=0x70 SFLP=15Hz CPU=%luMHz accel=4g gyro=2000dps\r\n",(unsigned long)(SystemCoreClock/1000000U));
    log_line(boot);
    log_line("IMU: ROLL=X PITCH=Y YAW=Z (degrees); yaw is relative and may drift\r\n");
    return HAL_OK;
}
HAL_StatusTypeDef IMU_Init(void)
{
    if(neutral_set) {log_line("IMU: neutral locked; reboot to reinitialize\r\n");return HAL_ERROR;}
    memset(&sample,0,sizeof(sample));
    return sensor_start();
}
/* Integer formatting avoids requiring newlib-nano's optional printf float. */
static void angle_text(char out[16],float degrees)
{
    int32_t centi=(int32_t)(degrees*100.0f+(degrees>=0?0.5f:-0.5f));
    uint32_t magnitude=(uint32_t)(centi<0?-centi:centi);
    snprintf(out,16,"%s%lu.%02lu",centi<0?"-":"",(unsigned long)(magnitude/100U),(unsigned long)(magnitude%100U));
}
HAL_StatusTypeDef IMU_GetSample(IMU_Sample *out)
{
    if(!out) return HAL_ERROR;
    *out=sample;
    if(!online || !sample.valid || (uint32_t)(HAL_GetTick()-sample.timestamp_ms)>1000U) {
        out->valid=0;return HAL_ERROR;
    }
    return HAL_OK;
}
uint8_t IMU_IsZeroed(void) {return neutral_set;}
uint8_t IMU_IsCalibrating(void) {return calibrating;}
static void capture_step(const float q[4],uint32_t now)
{
    if(!calibrating) return;
    if((uint32_t)(now-capture_at)>6000U) {
        calibrating=0;log_line("IMU ZERO: motion/settling timeout; retry while still\r\n");return;
    }
    if((uint32_t)(now-sensor_boot_at)<1500U) return;
    float dot=0;
    for(unsigned i=0;i<4;i++) dot+=q[i]*window_anchor[i];
    /* 2 degrees around the window anchor. Significant motion restarts the window. */
    if(!window_count || fabsf(dot)<0.999847695f) {
        memcpy(window_anchor,q,sizeof(window_anchor));memset(window_sum,0,sizeof(window_sum));
        window_count=0;window_at=now;dot=1;
    }
    for(unsigned i=0;i<4;i++) window_sum[i]+=(dot<0?-q[i]:q[i]);
    window_count++;
    if((uint32_t)(now-window_at)<1000U || window_count<20U) return;
    float norm=0;
    for(unsigned i=0;i<4;i++) norm+=window_sum[i]*window_sum[i];
    norm=sqrtf(norm);
    if(norm<0.000001f) {window_count=0;return;}
    for(unsigned i=0;i<4;i++) neutral[i]=window_sum[i]/norm;
    neutral_set=1;calibrating=0;
    log_line("IMU ZERO: OK, stable average captured; locked until reboot\r\n");
}
HAL_StatusTypeDef IMU_Zero(void)
{
    if(neutral_set) {log_line("IMU ZERO: locked until reboot\r\n");return HAL_ERROR;}
    if(!online || !sample.valid || (uint32_t)(HAL_GetTick()-sample.timestamp_ms)>200U) {
        log_line("IMU ZERO: rejected, no fresh sample\r\n");return HAL_ERROR;
    }
    if(calibrating) return HAL_BUSY;
    calibrating=1;window_count=0;capture_at=HAL_GetTick();
    log_line("IMU ZERO: hold still for 1-3s; collecting neutral pose\r\n");
    return HAL_BUSY;
}
static HAL_StatusTypeDef fifo_resync(uint16_t level,uint8_t overflow)
{
    /* Flush queued OLD samples only; do not reset SFLP or change neutral. */
    sample.valid=0;filter_ready=0;
    if(calibrating) {window_count=0;log_line("IMU ZERO: FIFO gap, restarting stable window\r\n");}
    if(lsm6dsv16x_fifo_mode_set(&sensor,LSM6DSV16X_BYPASS_MODE)!=0 ||
       lsm6dsv16x_fifo_mode_set(&sensor,LSM6DSV16X_STREAM_MODE)!=0)
        return fault("FIFO resync I2C failure");
    fifo_recoveries++;started_at=HAL_GetTick();
    char message[112];
    snprintf(message,sizeof(message),"IMU WARN: FIFO resynced level=%u overrun=%u count=%lu; neutral preserved\r\n",(unsigned)level,(unsigned)overflow,(unsigned long)fifo_recoveries);
    log_line(message);
    return HAL_OK;
}
void IMU_Update(void)
{
    uint32_t now=HAL_GetTick();
    if(!online) {
        if((uint32_t)(now-retry_at)>=RETRY_MS) (void)sensor_start();
        return;
    }
    if((uint32_t)(now-poll_at)<10U) return;
    poll_at=now;
    lsm6dsv16x_fifo_status_t status={0};
    if(lsm6dsv16x_fifo_status_get(&sensor,&status)!=0) {(void)fault("FIFO status read");return;}
    if(status.fifo_ovr || status.fifo_level>32U) {
        (void)fifo_resync(status.fifo_level,status.fifo_ovr);return;
    }
    /* Drain a bounded queue cheaply. Decode/trig only the newest quaternion. */
    unsigned count=status.fifo_level,received=0;uint8_t latest[6]={0};
    for(unsigned i=0;i<count;i++) {
        lsm6dsv16x_fifo_out_raw_t frame={0};
        if(lsm6dsv16x_fifo_out_raw_get(&sensor,&frame)!=0) {(void)fault("FIFO data read");return;}
        if(frame.tag==LSM6DSV16X_SFLP_GAME_ROTATION_VECTOR_TAG) {memcpy(latest,frame.data,6);received++;}
    }
    if(received) {
        float decoded[4],r,p,y;
        if(!IMUMath_Decode(latest,decoded,&r,&p,&y)) {(void)fault("invalid quaternion");return;}
        uint32_t timestamp=HAL_GetTick(),elapsed=timestamp-sample.timestamp_ms;
        if(!filter_ready || elapsed>200U) {
            memcpy(raw_quaternion,decoded,sizeof(raw_quaternion));filter_ready=1;
        } else {
            /* Match real output interval when intermediate FIFO samples are dropped. */
            float alpha=(float)(elapsed?elapsed:1U)/(35.0f+(float)(elapsed?elapsed:1U));
            if(!IMUMath_Smooth(decoded,raw_quaternion,alpha)) {(void)fault("quaternion filter");return;}
        }
        capture_step(decoded,timestamp);
        const float identity[4]={0,0,0,1};
        const float *reference=neutral_set?neutral:identity;
        if(!IMUMath_Relative(raw_quaternion,reference,sample.quaternion_xyzw,&sample.roll_deg,&sample.pitch_deg,&sample.yaw_deg) ||
           !IMUMath_Tilt(raw_quaternion,reference,&sample.tilt_x_deg,&sample.tilt_y_deg,&sample.tilt_deg)) {
            (void)fault("invalid relative attitude");return;
        }
        sample.timestamp_ms=timestamp;sample.sequence+=received;sample.valid=1;stale_reported=0;
    }
    now=HAL_GetTick();
    /* Last data or last (re)start, whichever is later. */
    uint32_t reference=started_at;
    if(sample.sequence && (int32_t)(sample.timestamp_ms-started_at)>0) reference=sample.timestamp_ms;
    if((uint32_t)(now-reference)>1000U) {
        if(!stale_reported) log_line("IMU WARN: no fresh quaternion for 1s; check module, restarting sensor if persistent\r\n");
        stale_reported=1;sample.valid=0;filter_ready=0;
        if(calibrating) {calibrating=0;log_line("IMU ZERO: canceled, stale sensor data\r\n");}
        if((uint32_t)(now-reference)>=RESTART_STALE_MS) (void)sensor_start();
        return;
    }
    if(sample.valid && (uint32_t)(now-print_at)>=100U) {
        char r[16],p[16],y[16],message[144];
        print_at=now;
        angle_text(r,sample.roll_deg);angle_text(p,sample.pitch_deg);angle_text(y,sample.yaw_deg);
        snprintf(message,sizeof(message),"IMU t=%lu seq=%lu ROLL=%s PITCH=%s YAW=%s FIFO=%u REC=%lu\r\n",(unsigned long)sample.timestamp_ms,(unsigned long)sample.sequence,r,p,y,(unsigned)status.fifo_level,(unsigned long)fifo_recoveries);
        log_line(message);
    }
}
