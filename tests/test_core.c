#include "../firmware/core/events.h"
#include "../firmware/port/controls.h"
#include "njy_chat_ops.h"
#include <assert.h>
#include <stdio.h>
static unsigned sent,stop,reset;
static int submit(void *p,int audio) { (void)p; sent++; return audio; }
static void quiet(void *p) { (void)p; stop++; }
static void reboot(void *p) { (void)p; reset++; }
static njy_status accept(void *p) { (void)p; return NJY_OK; }
static njy_status send(void *p,njy_bytes b) { (void)p; assert(b.size); sent++; return NJY_OK; }
int main(void) {
    charm m;
    /* Verifica todos os pares de estado e evento, inclusive confirmação por toque. */
    for (int s=0;s<=S_REBOOT;s++) for(int e=0;e<=EV_TURN;e++) for(int mode=0;mode<8;mode++) {
        charm_init(&m);
        m.s=(charm_state)s; m.connected=(uint8_t)(mode&1); m.on_send=submit;
        m.touch=(mode&2)?1:0; m.touch_y=90;
        unsigned prev=sent;
        charm_step(&m,(charm_event)e,(mode&4)?60000u:100u,0);
        int allowed=s==S_WA_CONFIRM && (mode&1) && !(mode&4) &&
                    (e==EV_WA_SEND || (e==EV_UP && (mode&2)));
        assert(sent-prev==(unsigned)allowed);
    }
    static chat_adapter a;
    static const njy_chat_ops ops={accept,accept,send,send,NULL,NULL};
    njy_bytes nil={0},data={(const uint8_t*)"a",1};
    for(int i=0;i<2;i++) {
        chat_bind(&a,&ops,NULL);
        njy_chat *c=&a.machine;
        unsigned before=sent;
        assert(!chat_step(c,LINK_REQUEST,nil) && !chat_step(c,CONNECTED,nil));
        assert(!chat_step(c,SELECT_CHAT,data));
        assert(!chat_step(c,i?RECORD_AUDIO:TRANSCRIBE,nil));
        assert(!chat_step(c,i?PREPARE_AUDIO:PREPARE_TEXT,data));
        assert(sent==before && !chat_step(c,CONFIRM_SEND,nil) && sent==before+1);
        assert(chat_step(c,CONFIRM_SEND,nil)==NJY_STATE);
        assert(!chat_step(c,LOST,nil) && !chat_step(c,LINK_REQUEST,nil));
        assert(!chat_step(c,CONNECTED,nil) && sent==before+1);
    }
    charm_init(&m);
    charm_voice_apply(&m,MUSE_VOICE_IDLE,1);
    charm_voice_apply(&m,MUSE_LISTEN,2); assert(charm_frame(&m,2)==8);
    charm_voice_apply(&m,MUSE_THINK,3); assert(charm_frame(&m,3)==16);
    charm_voice_apply(&m,MUSE_SPEAK,4); assert(charm_frame(&m,4)==24);
    charm_voice_apply(&m,MUSE_FAILED,5); assert(charm_frame(&m,5)==40);
    charm_voice_apply(&m,MUSE_OFF,6); assert(!m.connected);
    crown c={0};
    const int seq[]={1,0,1,3,1,3,2,0};
    int turns=0;
    for (unsigned i=0;i<8;i++) {
        assert(!crown_step(&c,seq[i],10*i));
        turns+=crown_step(&c,seq[i],10*i+5);
    }
    assert(turns==1);
    watchdog w={.quiesce=quiet,.reset=reboot};
    for(unsigned i=0;i<2000;i++) watchdog_step(&w,1,i);
    assert(stop==1 && reset==1);
    puts("Invariantes de envio, voz, coroa e reinício OK");
}
