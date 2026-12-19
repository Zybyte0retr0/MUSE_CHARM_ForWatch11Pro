#include "../firmware/port/ble_link_mgr.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    charm m; charm_init(&m);
    ble_link_mgr b={.ui=&m};
    uint32_t t=UINT32_MAX-100;
    ble_poll(&b,t);
    assert(b.state==ADVERTISING_FAST && b.interval_ms==30);
    ble_poll(&b,t+=30000);
    assert(b.state==ADVERTISING_SLOW && b.interval_ms==500);
    for (unsigned i=1;i<=7;i++) {
        assert(ble_connected(&b,t));
        assert(!ble_mtu(&b,22) && ble_mtu(&b,23) && !ble_mtu(&b,518));
        assert(!ble_ready(&b,t) && ble_subscribe(&b,t));
        assert(!m.connected && ble_mtu(&b,185) && b.state==SUBSCRIBED);
        assert(ble_ready(&b,t) && m.s==S_IDLE);
        charm_step(&m,EV_PRESS,t,0);
        ble_lost(&b,t);
        assert(!m.connected && m.s==S_DISCONNECTED && !ble_ready(&b,t));
        uint32_t factor=1u<<(i>5?5:i);
        t+=500u*factor;
        ble_poll(&b,t-1);
        assert(b.state==RECONNECTING);
        ble_poll(&b,t);
        assert(b.state==ADVERTISING_FAST && b.interval_ms==30*factor);
    }
    puts("Link simulado: MTU, autorização, tempo circular e recuo exponencial OK");
}
