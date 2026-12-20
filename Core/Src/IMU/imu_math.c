#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("O2")
#endif
#include "imu_math.h"
#include <math.h>
/* Convert IEEE binary16 without aliasing or unaligned uint16_t accesses. */
static float half_value(uint16_t h)
{
    unsigned exp=(h>>10)&31U, frac=h&1023U;
    float value;
    if(exp==31U) return frac ? NAN : ((h&0x8000U) ? -INFINITY : INFINITY);
    value=exp ? ldexpf(1.0f+(float)frac/1024.0f,(int)exp-15)
              : ldexpf((float)frac,-24);
    return (h&0x8000U) ? -value : value;
}
static int euler(const float q[4],float *roll,float *pitch,float *yaw)
{
    float x=q[0],y=q[1],z=q[2],w=q[3];
    float sin_pitch=2.0f*(w*y-z*x);
    if(sin_pitch>1.0f) sin_pitch=1.0f;
    if(sin_pitch< -1.0f) sin_pitch=-1.0f;
    const float deg=57.29577951308232f;
    *roll=atan2f(2.0f*(w*x+y*z),1.0f-2.0f*(x*x+y*y))*deg;
    *pitch=asinf(sin_pitch)*deg;
    *yaw=atan2f(2.0f*(w*z+x*y),1.0f-2.0f*(y*y+z*z))*deg;
    return 1;
}

int IMUMath_Decode(const uint8_t raw[6], float q[4], float *roll, float *pitch, float *yaw)
{
    if(!raw || !q || !roll || !pitch || !yaw) return 0;
    float sum=0.0f;
    for(unsigned i=0;i<3;i++) {
        q[i]=half_value((uint16_t)raw[i*2U]|((uint16_t)raw[i*2U+1U]<<8));
        if(!isfinite(q[i])) return 0;
        sum+=q[i]*q[i];
    }
    /* Binary16 rounding may put a valid vector just beyond the unit sphere. */
    if(sum>1.01f) return 0;
    if(sum>1.0f) {
        float norm=sqrtf(sum);
        for(unsigned i=0;i<3;i++) q[i]/=norm;
        sum=1.0f;
    }
    q[3]=sqrtf(1.0f-sum);
    return euler(q,roll,pitch,yaw);
}

int IMUMath_Relative(const float current[4],const float reference[4],float out[4],float *roll,float *pitch,float *yaw)
{
    if(!current || !reference || !out || !roll || !pitch || !yaw) return 0;
    for(unsigned i=0;i<4;i++) if(!isfinite(current[i]) || !isfinite(reference[i])) return 0;
    float x=current[0],y=current[1],z=current[2],w=current[3];
    float a=reference[0],b=reference[1],c=reference[2],d=reference[3];
    float q[4]={d*x-a*w-b*z+c*y,d*y+a*z-b*w-c*x,d*z-a*y+b*x-c*w,d*w+a*x+b*y+c*z};
    float norm=sqrtf(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);
    if(!isfinite(norm) || norm<0.000001f) return 0;
    for(unsigned i=0;i<4;i++) out[i]=q[i]/norm;
    return euler(out,roll,pitch,yaw);
}

int IMUMath_Smooth(const float current[4],float state[4],float alpha)
{
    if(!current || !state || alpha<=0 || alpha>1) return 0;
    float dot=0,norm=0;
    for(unsigned i=0;i<4;i++) {if(!isfinite(current[i]) || !isfinite(state[i])) return 0;dot+=current[i]*state[i];}
    float sign=dot<0?-1.0f:1.0f;
    for(unsigned i=0;i<4;i++) {state[i]+=alpha*(sign*current[i]-state[i]);norm+=state[i]*state[i];}
    norm=sqrtf(norm);if(norm<0.000001f || !isfinite(norm)) return 0;
    for(unsigned i=0;i<4;i++) state[i]/=norm;
    return 1;
}
static void gravity(const float q[4],float g[3])
{
    float x=q[0],y=q[1],z=q[2],w=q[3];
    g[0]=2*(x*z-w*y);g[1]=2*(y*z+w*x);g[2]=1-2*(x*x+y*y);
}
int IMUMath_Tilt(const float current[4],const float reference[4],float *x,float *y,float *angle)
{
    if(!current || !reference || !x || !y || !angle) return 0;
    for(unsigned i=0;i<4;i++) if(!isfinite(current[i]) || !isfinite(reference[i])) return 0;
    float g[3],n[3];gravity(current,g);gravity(reference,n);
    /* Tangent X is neutral gravity crossed with sensor X. Fall back near parallel. */
    float bx[3]={0,n[2],-n[1]};
    float length=sqrtf(bx[1]*bx[1]+bx[2]*bx[2]);
    if(length<0.15f) {bx[0]=-n[2];bx[1]=0;bx[2]=n[0];length=sqrtf(bx[0]*bx[0]+bx[2]*bx[2]);}
    if(length<0.000001f) return 0;
    for(unsigned i=0;i<3;i++) bx[i]/=length;
    float by[3]={n[1]*bx[2]-n[2]*bx[1],n[2]*bx[0]-n[0]*bx[2],n[0]*bx[1]-n[1]*bx[0]};
    float d=g[0]*n[0]+g[1]*n[1]+g[2]*n[2];if(d>1)d=1;if(d< -1)d=-1;
    float px=g[0]*bx[0]+g[1]*bx[1]+g[2]*bx[2],py=g[0]*by[0]+g[1]*by[1]+g[2]*by[2];
    float tang=sqrtf(px*px+py*py);
    *angle=atan2f(tang,d)*57.29577951308232f;
    if(tang<0.00001f) {*x=*y=0;return 1;} /* Zero/inverted pole has no azimuth. */
    *x=*angle*px/tang;*y=*angle*py/tang;
    return 1;
}
