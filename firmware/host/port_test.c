/* Placa simulada. Executa o mesmo laço da porta do CezWare. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../port/app.h"
#include "../branding/cezbyte_splash.h"
static uint32_t ms=UINT32_MAX-800;
static int finger,fx,fy,ab,down,resets,bright,buzz,stopped;
static unsigned flushed;
static uint32_t millis(void *ctx) { (void)ctx; return ms; }
static int init(void *ctx) { (void)ctx; return 0; }
static int flush(void *ctx,int x,int y,int w,int h,const uint16_t *p) {
    (void)ctx; (void)p;
    assert(x>=0 && y>=0 && x+w<=LCD_WIDTH && y+h<=LCD_HEIGHT);
    flushed+=(unsigned)(w*h); return 0;
}
static int touch(void *ctx,int *x,int *y) { (void)ctx; *x=fx; *y=fy; return finger; }
static int crown_ab(void *ctx) { (void)ctx;return ab; }
static int key_down(void *ctx) { (void)ctx;return down; }
static uint8_t battery(void *ctx) { (void)ctx;return 81; }
static void light(void *ctx,uint16_t v) { (void)ctx; bright=v; }
static void reset(void *ctx) { (void)ctx; resets++; }
static void stop(void *ctx) { (void)ctx; stopped++; }
static void vibrate(void *ctx,uint16_t v) { (void)ctx; (void)v; buzz++; }
static void run(int dt) { for(int i=0;i<dt;i+=5){ ms+=5; cezware_loop(); } }
static void turn(int dir) {
    static const int CW[]={1,3,2,0},CCW[]={2,3,1,0};
    for(int i=0;i<4;i++) { ab=dir>0?CW[i]:CCW[i];run(10); }
}
static void tap(int x,int y) { fx=x;fy=y;finger=1;run(40);finger=0;run(40); }
static void press(void) { down=1;run(50);down=0;run(50); }
static bool deny(void *ctx) { (void)ctx; return false; }
static bool no_prompt(void *ctx,uint32_t now) { (void)ctx; (void)now; return false; }
int main(void) {
    static njy_stream stream;
    static audio_dsp mic;
    static charm_setup setup;
    static const uint8_t id[6]={2,0,0,0,0,1};
    static const mgls_config_t cfg={.bd_addr=id,.set_up=deny,.may_prompt=no_prompt};
    assert(charm_setup_init(&setup,&cfg)==MGLS_OK);
    ble_link_mgr b={.stream=&stream,.mic=&mic};
    charm_hal hal={.panel_init=init,.millis=millis,.flush=flush,.touch=touch,.battery=battery,
        .key_down=key_down,.quadrature=crown_ab,.vibrate=vibrate,.brightness=light,
        .supervisor={.quiesce=stop,.reset=reset}};
    assert(!cezware_bind(&hal,NULL,&b,&setup)); cezware_start();
    charm *m=cezware_state();
    run(1395);
    assert(m->battery==81 && flushed==UI_W*UI_H);
    run(5); assert(m->s==S_DISCONNECTED && flushed==2*UI_W*UI_H);
    turn(-1); assert(m->s==S_SETTINGS);
    tap(360,122); run(100); assert(m->brightness==5 && bright==1023);
    press(); assert(m->s==S_DISCONNECTED);
    assert(ble_connected(&b,ms) && ble_mtu(&b,185) && ble_subscribe(&b,ms));
    assert(charm_setup_connect(&setup,185,ms) && !m->connected);
    assert(ble_ready(&b,ms));
    fx=200;fy=200;finger=1;run(500);assert(m->s==S_LISTENING);
    int16_t pcm[AUDIO_SAMPLES]={0};
    assert(!cezware_pcm(pcm,1));finger=0;run(40);assert(m->s==S_SILENT);
    run(2100);finger=1;run(500);
    for (int i=0;i<AUDIO_SAMPLES;i++) pcm[i]=(int16_t)(i%2?6000:-6000);
    assert(cezware_pcm(pcm,1));finger=0;run(40);assert(m->s==S_THINKING);
    press();turn(1);assert(m->s==S_WA);press();
    static const uint8_t packet[]={0xbc,11,2,14,3,4,5,'T','e','s','t',':',' ','h','e','l','l','o',0x1a};
    for(size_t i=0;i<sizeof packet;i++) cezware_byte(packet[i]);
    run(10);
    assert(m->s==S_NOTIFICATION && !strcmp(m->alert.body,"hello") && buzz==1);
    press(); m->dnd=1; for(size_t i=0;i<sizeof packet;i++) cezware_byte(packet[i]);
    run(10); assert(buzz==1 && !m->alert.body[0]);
    turn(-1);tap(200,362);run(1100);assert(resets==1 && stopped==1 && !setup.online);
    puts("Laço integrado: abertura, placa simulada, Muse, voz, NJY e reset OK");
}
