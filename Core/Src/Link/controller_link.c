#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize ("O2")
#endif
#include "controller_link.h"
#include "../BLE/ble.h"
#include "../IMU/imu.h"
#include "../Screen/controller_ui.h"
#include <string.h>
#define STREAM_PERIOD_MS 100U
#define RETRY_MS 50U
#define STATE_PAUSED 4U
#define STATE_READY 8U
#define STATE_UNKNOWN 0xFFU
static ControllerLink_Mode mode;
static uint8_t last_state,retry_wait;
static uint32_t stream_at,retry_at;

/* Whole degrees, rounded. Values come from the sample shown on the screen. */
static int whole_degrees(float value)
{
    if(!(value>=-999.0f && value<=999.0f)) return 0; /* also rejects NaN */
    return (int)(value<0.0f?value-0.5f:value+0.5f);
}
static void put_angle(char *out,char axis,int value)
{
    unsigned n=(unsigned)(value<0?-value:value);
    out[0]=axis;out[1]=value<0?'-':'+';
    out[2]=(char)('0'+n/100U%10U);out[3]=(char)('0'+n/10U%10U);out[4]=(char)('0'+n%10U);
}
static uint8_t read_state(int *x,int *y)
{
    IMU_Sample sample;
    uint8_t valid=IMU_GetSample(&sample)==HAL_OK;
    uint8_t state=ControllerUI_Buttons()&(CONTROLLER_JUMP|CONTROLLER_FIRE);
    *x=valid?whole_degrees(sample.tilt_x_deg):0;
    *y=valid?whole_degrees(sample.tilt_y_deg):0;
    if(ControllerUI_IsPaused()) state|=STATE_PAUSED;
    if(valid && IMU_IsZeroed()) state|=STATE_READY;
    return state;
}
/* X+012Y-005J1F0P0R1<CR><LF> */
static HAL_StatusTypeDef send_state(uint8_t state,int x,int y)
{
    char line[CONTROLLER_LINK_LINE];
    put_angle(line,'X',x);put_angle(line+5,'Y',y);
    line[10]='J';line[11]=(state&CONTROLLER_JUMP)?'1':'0';
    line[12]='F';line[13]=(state&CONTROLLER_FIRE)?'1':'0';
    line[14]='P';line[15]=(state&STATE_PAUSED)?'1':'0';
    line[16]='R';line[17]=(state&STATE_READY)?'1':'0';
    line[18]='\r';line[19]='\n';
    return BLE_Send((const uint8_t *)line,sizeof(line));
}
/* Space padded so a reply cannot shift later state lines across packets. */
static void send_reply(const char *text)
{
    char line[CONTROLLER_LINK_LINE];
    size_t n=strlen(text);
    if(n>sizeof(line)-2U) n=sizeof(line)-2U;
    memset(line,' ',sizeof(line));memcpy(line,text,n);
    line[sizeof(line)-2U]='\r';line[sizeof(line)-1U]='\n';
    (void)BLE_Send((const uint8_t *)line,sizeof(line));
}
static void set_mode(ControllerLink_Mode next)
{
    mode=next;retry_wait=0;
    last_state=STATE_UNKNOWN; /* first Update reports the current state */
    stream_at=HAL_GetTick();
}
static void command(const char *text)
{
    if(!strcmp(text,"STATUS")) {
        int x,y;uint8_t state=read_state(&x,&y);
        (void)send_state(state,x,y);
    } else if(!strcmp(text,"EVENT")) {send_reply("OK EVENT");set_mode(CONTROLLER_LINK_EVENT);}
    else if(!strcmp(text,"STREAM")) {send_reply("OK STREAM");set_mode(CONTROLLER_LINK_STREAM);}
    else if(!strcmp(text,"STOP")) {set_mode(CONTROLLER_LINK_OFF);send_reply("OK STOP");}
    else send_reply("ERR UNKNOWN CMD");
}
void ControllerLink_Init(void)
{
    set_mode(CONTROLLER_LINK_OFF);
    BLE_SetCommandHandler(command);
}
ControllerLink_Mode ControllerLink_GetMode(void) {return mode;}
void ControllerLink_Update(void)
{
    if(mode==CONTROLLER_LINK_OFF) return;
    /* A new connection always starts silent and must ask for output again. */
    if(!BLE_IsConnected()) {set_mode(CONTROLLER_LINK_OFF);return;}
    uint32_t now=HAL_GetTick();
    if(retry_wait && (uint32_t)(now-retry_at)<RETRY_MS) return;
    int x,y;uint8_t state=read_state(&x,&y);
    uint8_t due=mode==CONTROLLER_LINK_STREAM && (int32_t)(now-stream_at)>=0;
    /* Button, pause and ready changes go out at once in both modes. */
    if(state==last_state && !due) return;
    if(send_state(state,x,y)!=HAL_OK) {retry_wait=1;retry_at=now;return;}
    retry_wait=0;last_state=state;
    if(due) {
        stream_at+=STREAM_PERIOD_MS;
        if((int32_t)(now-stream_at)>=0) stream_at=now+STREAM_PERIOD_MS;
    }
}
