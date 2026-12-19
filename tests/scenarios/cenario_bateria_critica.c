#include "../../firmware/core/charm.h"
#include <assert.h>
#include <stdio.h>
static int forbidden(void *p,int audio) { (void)p;(void)audio;assert(0);return 1; }
int main(void) {
    for (int wa=0;wa<2;wa++) {
        charm m; charm_init(&m);
        m.on_send=forbidden;
        charm_battery(&m,100,0);
        charm_step(&m,EV_CONNECT,10,0);
        if (wa) charm_step(&m,EV_TURN,11,1);
        charm_step(&m,wa?EV_WA_REC:EV_PRESS,12,0);
        charm_battery(&m,15,20);
        assert(!m.critical && m.s==(wa?S_WA_REC:S_LISTENING));
        charm_battery(&m,5,30);
        assert(m.critical && m.s==S_LOW);
        charm_step(&m,EV_RELEASE,31,0); charm_step(&m,EV_WA_SEND,32,0);
        charm_step(&m,EV_TICK,3030,0); assert(m.s==S_SLEEPING);
        charm_battery(&m,255,3031); charm_battery(&m,9,3032);
        assert(m.critical); charm_battery(&m,10,3033);
        assert(m.s==S_IDLE && !m.critical);
        m.sleep_ms=400; charm_step(&m,EV_TICK,3433,0); assert(m.s==S_SLEEPING);
    }
    puts("Bateria: Muse e WhatsApp interrompidos em 5%, histerese OK");
}
