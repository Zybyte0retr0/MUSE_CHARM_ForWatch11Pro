#include "../../firmware/port/ble_link_mgr.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned sends, texts;
static njy_status ok(void *p) { (void)p; return NJY_OK; }
static njy_status send(void *p,njy_bytes b) {
    (void)p; assert(b.size==4); sends++; return NJY_OK;
}
static void rx(void *p,njy_event e,uint32_t id,njy_bytes a,njy_bytes b) {
    (void)p;(void)id;(void)b;
    assert(e==NJY_TEXT && a.size==600);
    uint8_t utf[900];size_t len;
    assert(!njy_le_to_utf8(a,utf,sizeof utf,&len) && len==302);
    texts++;
}
static void online(ble_link_mgr *b,uint32_t t) {
    ble_poll(b,t); assert(ble_connected(b,t));
    assert(ble_mtu(b,185) && ble_subscribe(b,t) && ble_ready(b,t));
    b->njy->connected=1; b->njy->config.receive=rx;
}
static njy_status part(njy_link *l,uint8_t index) {
    uint8_t p[203]={3,3,index},f[NJY_LIMIT]; size_t n;
    for(int i=3;i<203;i+=2) p[i]='A';
    if (!index) { p[201]=0x3d; p[202]=0xd8; }
    if (index==1) { p[3]=0x42; p[4]=0xde; }
    assert(!njy_encode((njy_frame){133,2,{p,sizeof p}},f,sizeof f,&n));
    return njy_dispatch(l,f,n);
}
int main(void) {
    static njy_link l;
    static njy_stream stream;
    static njy_opus_ring q;
    static audio_dsp mic;
    static chat_adapter chat;
    static const njy_chat_ops ops={ok,ok,send,send,NULL,NULL};
    charm m; charm_init(&m);
    ble_link_mgr b={.ui=&m,.njy=&l,.stream=&stream,.opus=&q,.chat=&chat,.mic=&mic};
    chat_bind(&chat,&ops,NULL);
    njy_chat *c=&chat.machine;
    njy_bytes empty={0},draft={(const uint8_t*)"olá!",4};
    online(&b,0); audio_begin(&mic); charm_step(&m,EV_PRESS,10,0);
    assert(!njy_opus_push(&q,0,draft)); ble_lost(&b,20);
    assert(!q.count && !mic.active && !m.connected && m.s==S_DISCONNECTED);
    online(&b,2000);
    assert(!part(&l,0) && l.used==200);
    stream.used=3; ble_lost(&b,2010); assert(!stream.used && !l.used);
    online(&b,5000);
    assert(part(&l,1)==NJY_STATE && !texts);
    assert(!part(&l,0) && !part(&l,1) && !part(&l,2) && texts==1);
    for(int i=0;i<2;i++) {
        assert(!chat_step(c,LINK_REQUEST,empty) && !chat_step(c,CONNECTED,empty));
        assert(!chat_step(c,SELECT_CHAT,draft) && !chat_step(c,TRANSCRIBE,empty));
        assert(!chat_step(c,PREPARE_TEXT,draft));
        if (i) assert(!chat_step(c,CONFIRM_SEND,empty));
        ble_lost(&b,6000u+10000u*(unsigned)i);
        assert(chat.len==4 && !memcmp(chat.draft,draft.data,4));
        online(&b,15000u+10000u*(unsigned)i);
        assert(chat_step(c,CONFIRM_SEND,empty)==NJY_STATE && sends==(unsigned)i);
    }
    puts("Queda BLE: voz, UTF-16 em 3 blocos, rascunho e envio sem repetição OK");
}
