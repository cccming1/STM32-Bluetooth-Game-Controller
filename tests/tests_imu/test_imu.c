#include "imu.h"
#include "imu_bus.h"
#include "imu_math.h"
#include "lsm6dsv16x_reg.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
UART_HandleTypeDef huart1;
uint32_t SystemCoreClock=64000000U;
static uint32_t tick;
static unsigned fail_io,stuck_reset,pending,bus_stuck,weak_available,weak_enabled;
static uint8_t registers[256],rotation[6];
static uint8_t fifo_overflow;
static uint32_t boot_ms,silent_until; /* sensor gives no ACK while it reboots */
static uint8_t sensor_dead; /* answers, but SFLP lost its setup */
static char logs[64000];
static unsigned starts(void) {unsigned n=0;for(const char *p=logs;(p=strstr(p,"IMU OK:"));p++) n++;return n;}
uint32_t HAL_GetTick(void) {return tick;}
void HAL_Delay(uint32_t ms) {tick+=ms;}
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *u,uint8_t *p,uint16_t n,uint32_t timeout)
{
    (void)u;(void)timeout;assert(strlen(logs)+n<sizeof(logs));strncat(logs,(char *)p,n);return HAL_OK;
}
HAL_StatusTypeDef IMUBus_Init(void) {weak_enabled=0;return bus_stuck?HAL_ERROR:HAL_OK;}
uint8_t IMUBus_ReadLines(void) {return bus_stuck?(weak_available?1U:0U):3U;}
uint8_t IMUBus_ProbeSDA(void) {return bus_stuck?(weak_available?1U:0U):1U;}
HAL_StatusTypeDef IMUBus_EnableSDAWeakPullup(void) {weak_enabled=1;return weak_available?HAL_OK:HAL_ERROR;}
uint8_t IMUBus_UsingWeakPullup(void) {return (uint8_t)weak_enabled;}
int32_t IMUBus_Read(void *h,uint8_t reg,uint8_t *p,uint16_t n)
{
    (void)h;if(fail_io || (int32_t)(silent_until-tick)>0) return -1;
    memset(p,0,n);
    if(reg==LSM6DSV16X_WHO_AM_I) {p[0]=LSM6DSV16X_ID;return 0;}
    if(reg==LSM6DSV16X_CTRL3 && stuck_reset) {p[0]=1;return 0;}
    if(reg==LSM6DSV16X_FIFO_STATUS1) {
        if(sensor_dead) pending=0;
        p[0]=(uint8_t)pending;
        lsm6dsv16x_fifo_status2_t status={0};status.fifo_ovr_ia=fifo_overflow;
        memcpy(p+1,&status,1);p[1]|=(uint8_t)((pending>>8)&1U);return 0;
    }
    if(reg==LSM6DSV16X_FIFO_DATA_OUT_TAG) {
        p[0]=LSM6DSV16X_SFLP_GAME_ROTATION_VECTOR_TAG<<3;
        memcpy(p+1,rotation,6);
        if(pending) pending--;return 0;
    }
    for(unsigned i=0;i<n;i++) p[i]=registers[(uint8_t)(reg+i)];
    return 0;
}
int32_t IMUBus_Write(void *h,uint8_t reg,const uint8_t *p,uint16_t n)
{
    (void)h;if(fail_io || (int32_t)(silent_until-tick)>0) return -1;
    for(unsigned i=0;i<n;i++) registers[(uint8_t)(reg+i)]=p[i];
    if(reg==LSM6DSV16X_FIFO_CTRL4 && (p[0]&7U)==LSM6DSV16X_BYPASS_MODE) {pending=0;fifo_overflow=0;}
    if((reg==LSM6DSV16X_CTRL3 && (p[0]&0x81U)) || (reg==LSM6DSV16X_FUNC_CFG_ACCESS && (p[0]&4U))) {memset(registers,0,sizeof(registers));silent_until=tick+boot_ms;sensor_dead=0;}
    return 0;
}
static void check_angle(uint16_t x,uint16_t y,uint16_t z,float r,float p,float yaw,float tolerance)
{
    uint16_t parts[3]={x,y,z};uint8_t data[6];float q[4],a,b,c;
    for(unsigned i=0;i<3;i++) {data[2*i]=(uint8_t)parts[i];data[2*i+1]=(uint8_t)(parts[i]>>8);}
    assert(IMUMath_Decode(data,q,&a,&b,&c));
    assert(fabsf(a-r)<tolerance && fabsf(b-p)<tolerance && fabsf(c-yaw)<tolerance);
    assert(fabsf(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]-1.0f)<0.00001f);
}
int main(void)
{
    check_angle(0,0,0,0,0,0,0.001f);
    check_angle(0x3800,0,0,60,0,0,0.01f);
    check_angle(0xb800,0,0,-60,0,0,0.01f);
    check_angle(0,0x3800,0,0,60,0,0.01f);
    check_angle(0,0xb800,0,0,-60,0,0.01f);
    check_angle(0,0,0x3800,0,0,60,0.01f);
    check_angle(0,0,0xb800,0,0,-60,0.01f);
    check_angle(0x3c00,0,0,180,0,0,0.01f);
    check_angle(0x0001,0,0,0,0,0,0.001f); /* half subnormal */
    uint8_t raw[6]={0,0x7c,0,0,0,0};float q[4],r,p,y;
    assert(!IMUMath_Decode(raw,q,&r,&p,&y)); /* Infinity */
    raw[0]=1;assert(!IMUMath_Decode(raw,q,&r,&p,&y)); /* NaN */
    raw[0]=0;raw[1]=0x40;assert(!IMUMath_Decode(raw,q,&r,&p,&y)); /* x=2 */
    assert(!IMUMath_Decode(NULL,q,&r,&p,&y));
    /* Tilted reference and quaternion sign equivalence. */
    float ref[4]={0,0,0.70710678f,0.70710678f};
    float current[4]={0.35355339f,0.35355339f,0.61237244f,0.61237244f};
    float relative[4];
    assert(IMUMath_Relative(ref,ref,relative,&r,&p,&y));
    assert(fabsf(r)<0.001f && fabsf(p)<0.001f && fabsf(y)<0.001f);
    assert(IMUMath_Relative(current,ref,relative,&r,&p,&y));
    assert(fabsf(r-60)<0.001f && fabsf(p)<0.001f && fabsf(y)<0.001f);
    float negative_ref[4]={0,0,-0.70710678f,-0.70710678f};
    assert(IMUMath_Relative(negative_ref,ref,relative,&r,&p,&y));
    assert(fabsf(r)<0.001f && fabsf(p)<0.001f && fabsf(y)<0.001f);
    assert(IMU_Zero()==HAL_ERROR);
    /* Gravity tilt ignores yaw drift even with a 60-degree installation angle. */
    float mounted[4]={0.5f,0,0,0.8660254f};
    float yawed[4]={0.4330127f,0.25f,0.4330127f,0.75f};
    float tx,ty,tilt;
    assert(IMUMath_Tilt(yawed,mounted,&tx,&ty,&tilt));
    assert(fabsf(tx)<0.001f && fabsf(ty)<0.001f);
    float identity[4]={0,0,0,1};
    /* Compass of tilt follows every azimuth at 45-degree inclination. */
    for(unsigned i=0;i<360;i+=15) {
        float a=(float)i*0.01745329252f;
        float qtilt[4]={0.38268343f*cosf(a),0.38268343f*sinf(a),0,0.92387953f};
        assert(IMUMath_Tilt(qtilt,identity,&tx,&ty,&tilt));
        assert(fabsf(tilt-45)<0.001f);
        assert(fabsf(tx-45*cosf(a))<0.001f && fabsf(ty-45*sinf(a))<0.001f);
    }
    /* Larger turns continue to change the tilt, including beyond 90 degrees. */
    float turned[4]={0.96592583f,0,0,0.25881905f};
    assert(IMUMath_Tilt(turned,identity,&tx,&ty,&tilt) && fabsf(tilt-150)<0.001f);
    float back[4]={0,0,0,1};assert(IMUMath_Tilt(back,identity,&tx,&ty,&tilt) && tilt<0.001f);
    float smooth[4]={0,0,0,1},same_negative[4]={0,0,0,-1};
    assert(IMUMath_Smooth(same_negative,smooth,0.323f) && fabsf(smooth[3]-1)<0.001f);
    float flipped[4]={1,0,0,0};
    assert(IMUMath_Tilt(flipped,identity,&tx,&ty,&tilt) && fabsf(tilt-180)<0.001f);
    IMU_Sample sample;
    assert(IMU_GetSample(&sample)==HAL_ERROR && !sample.valid);
    {HAL_StatusTypeDef result=IMU_Init();if(result!=HAL_OK) {fprintf(stderr,"%s",logs);}assert(result==HAL_OK);}
    /* Seen on hardware: no ACK right after the global reset is not a fault. */
    for(boot_ms=0;boot_ms<290;boot_ms+=7) assert(IMU_Init()==HAL_OK);
    assert(!strstr(logs,"IMU FAIL"));
    /* Silent for too long: reported, then started later without an MCU reset. */
    boot_ms=1000;assert(IMU_Init()==HAL_ERROR && strstr(logs,"IMU FAIL: reset read"));
    boot_ms=10;logs[0]=0;tick+=1000;IMU_Update();assert(!logs[0]);
    tick+=1100;IMU_Update();assert(starts()==1);
    pending=1;tick+=100;IMU_Update();
    assert(IMU_GetSample(&sample)==HAL_OK && sample.valid && sample.sequence==1);
    assert(strstr(logs,"ROLL=0.00 PITCH=0.00 YAW=0.00"));
    assert(strstr(logs,"IMU BUS: PC6/SCL=1 PC7/SDA=1"));
    tick+=1001;IMU_Update();assert(IMU_GetSample(&sample)==HAL_ERROR && !sample.valid);
    assert(strstr(logs,"no fresh quaternion"));
    pending=1;tick+=100;IMU_Update();assert(IMU_GetSample(&sample)==HAL_OK);
    fail_io=1;tick+=100;IMU_Update();assert(IMU_GetSample(&sample)==HAL_ERROR);
    assert(strstr(logs,"FIFO status read"));
    assert(IMU_Init()==HAL_ERROR);fail_io=0;
    stuck_reset=1;uint32_t before=tick;assert(IMU_Init()==HAL_ERROR);
    assert(tick-before>=300 && tick-before<400);stuck_reset=0;
    assert(strstr(logs,"reset timeout"));
    bus_stuck=1;assert(IMU_Init()==HAL_ERROR);
    assert(strstr(logs,"SDA with weak pull-up=0"));bus_stuck=0;
    assert(IMU_Init()==HAL_OK);
    bus_stuck=weak_available=1;
    assert(IMU_Init()==HAL_OK && weak_enabled);
    assert(strstr(logs,"WHO_AM_I=0x70 verified"));
    fail_io=1;assert(IMU_Init()==HAL_ERROR && weak_enabled);fail_io=0;
    bus_stuck=weak_available=0;
    /* 60deg mounted tilt becomes zero; then 90deg reports +30deg. */
    assert(IMU_Init()==HAL_OK);
    rotation[0]=0;rotation[1]=0x38;pending=1;tick+=100;IMU_Update();
    assert(IMU_GetSample(&sample)==HAL_OK && fabsf(sample.roll_deg-60)<0.01f);
    assert(IMU_Zero()==HAL_BUSY && IMU_IsCalibrating());
    /* Deliberate motion cannot silently capture a neutral window. */
    for(unsigned i=0;i<62 && IMU_IsCalibrating();i++) {
        rotation[0]=(i&1U)?0xa8:0;rotation[1]=(i&1U)?0x39:0x38;
        pending=1;tick+=100;IMU_Update();
    }
    assert(!IMU_IsCalibrating() && !IMU_IsZeroed());
    rotation[0]=0;rotation[1]=0x38;
    for(unsigned i=0;i<30;i++) {pending=1;tick+=20;IMU_Update();}
    assert(IMU_Zero()==HAL_BUSY);
    pending=0;tick+=1001;IMU_Update();
    assert(!IMU_IsCalibrating() && !IMU_IsZeroed());
    pending=1;tick+=20;IMU_Update();
    assert(IMU_Zero()==HAL_BUSY && IMU_IsCalibrating());
    pending=48;tick+=100;IMU_Update();
    assert(IMU_IsCalibrating() && !IMU_IsZeroed()); /* FIFO gap restarts window, not request. */
    for(unsigned i=0;i<160 && IMU_IsCalibrating();i++) {pending=1;tick+=20;IMU_Update();}
    assert(IMU_IsZeroed() && !IMU_IsCalibrating());
    assert(IMU_GetSample(&sample)==HAL_OK && fabsf(sample.roll_deg)<0.001f);
    rotation[0]=0xa8;rotation[1]=0x39;
    for(unsigned i=0;i<30;i++) {pending=1;tick+=20;IMU_Update();}
    assert(IMU_GetSample(&sample)==HAL_OK && fabsf(sample.roll_deg-30)<0.05f);
    assert(IMU_IsZeroed());
    assert(IMU_Zero()==HAL_ERROR); /* One successful capture per hardware boot. */
    assert(IMU_Init()==HAL_ERROR); /* Reinit must not unlock or reset the reference. */
    pending=1;tick+=100;IMU_Update();
    assert(IMU_GetSample(&sample)==HAL_OK && fabsf(sample.roll_deg-30)<0.05f);
    /* Ten minutes of simulated 30Hz production + foreground stalls. This
     * tests recovery/state, not physical CPU/I2C throughput. */
    unsigned recoveries=0;
    for(unsigned i=0;i<6000;i++) {
        if(i%50==0) logs[0]=0;
        uint32_t before=sample.sequence;
        pending=3;fifo_overflow=0;
        if(i==500) pending=48; /* latency backlog without full overflow */
        if(i==1000) {pending=511;fifo_overflow=1;}
        tick+=100;IMU_Update();
        if(i==500 || i==1000) {
            recoveries++;assert(IMU_GetSample(&sample)==HAL_ERROR);
            assert(IMU_IsZeroed() && !fifo_overflow && pending==0);
            assert(strstr(logs,"FIFO resynced"));
        } else {
            assert(IMU_GetSample(&sample)==HAL_OK && sample.valid);
            assert(sample.sequence==before+3);
            assert(fabsf(sample.roll_deg-30)<0.05f && IMU_IsZeroed());
        }
    }
    assert(recoveries==2);
    /* Bus error and lost sensor setup while zeroed: both recover on their own
     * and keep the neutral pose, so the tilt reads the same as before. */
    logs[0]=0;pending=1;fail_io=1;tick+=100;IMU_Update();assert(IMU_GetSample(&sample)==HAL_ERROR);
    for(unsigned i=0;i<30;i++) {tick+=100;IMU_Update();}
    assert(starts()==0 && IMU_GetSample(&sample)==HAL_ERROR);
    fail_io=0;for(unsigned i=0;i<25;i++) {pending=1;tick+=100;IMU_Update();}
    assert(starts()==1 && IMU_IsZeroed() && IMU_GetSample(&sample)==HAL_OK && fabsf(sample.roll_deg-30)<0.05f);
    logs[0]=0;sensor_dead=1;
    for(unsigned i=0;i<28;i++) {tick+=100;IMU_Update();}
    assert(starts()==0 && strstr(logs,"no fresh quaternion") && IMU_GetSample(&sample)==HAL_ERROR);
    for(unsigned i=0;i<10;i++) {pending=1;tick+=100;IMU_Update();}
    assert(starts()==1 && IMU_IsZeroed() && IMU_GetSample(&sample)==HAL_OK && fabsf(sample.roll_deg-30)<0.05f);
    puts("PASS: quaternion axes/signs, binary16, invalid inputs, init, text output, stale/recovery, bus errors, slow sensor reset, automatic restart with neutral kept, reset timeout weak-pull-up ID verification, 360 tilt directions, yaw-independent return, smoothing, motion/stale calibration rejection, boot-only neutral lock, batched newest sample and 10min FIFO recovery simulation");
}
