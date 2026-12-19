#include "../../firmware/core/events.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
int main(void) {
    charm m; charm_init(&m); charm_step(&m,EV_CONNECT,0,0);
    charm_step(&m,EV_PRESS,1,0);
    uint8_t p[255],frame[NJY_LIMIT],body[104]; size_t n,k;
    memset(body,'a',sizeof body); memcpy(body,"ç🙂",6);
    memcpy(body+96,"🙂",4); memcpy(body+100,"ç",2);
    for (uint8_t i=0;i<10;i++) {
        body[6]=(uint8_t)('0'+i);
        assert(!njy_alert_payload(3,(njy_bytes){(const uint8_t*)"Ação",6},
                                  (njy_bytes){body,102},p,sizeof p,&k) && p[2]==100);
        assert(!njy_encode((njy_frame){11,2,{p,k}},frame,sizeof frame,&n));
        assert(!charm_notification(&m,frame,n,10u+i));
        assert(m.s==S_LISTENING && m.pending);
    }
    memset(body,0,sizeof body);
    assert(m.alert.body[6]=='9' && strlen(m.alert.body)==100);
    charm_step(&m,EV_CANCEL,30,0); charm_step(&m,EV_TICK,40,0);
    assert(m.s==S_NOTIFICATION && m.last_alert==10);
    charm_step(&m,EV_TICK,5040,0); assert(!m.alert.body[0] && !m.pending);
    m.dnd=1;
    assert(charm_notification(&m,frame,n,5050)==NJY_STATE && m.last_alert==10);
    m.dnd=0; frame[n-1]^=1; assert(charm_notification(&m,frame,n,5060)==NJY_CHECKSUM);
    memset(body,'b',sizeof body);memcpy(body+98,"🙂",4);
    assert(!njy_alert_payload(1,(njy_bytes){0},(njy_bytes){body,102},p,sizeof p,&k) && p[2]==98);
    puts("Rajada: 10 notificações UTF-8, privacidade, limite e DND OK");
}
