#include "ble_link_mgr.h"
#include <string.h>

void ble_poll(ble_link_mgr *b,uint32_t now) {
    if (b->stream) njy_expire(b->stream,now);
    uint32_t age=now-b->since;
    unsigned factor=1u<<b->failures;
    if (b->state==BLE_DISCONNECTED || (b->state==RECONNECTING && age>=500u*factor)) {
        b->state=ADVERTISING_FAST;
        b->since=now;
        b->interval_ms=(uint16_t)(30u*factor);
    } else if (b->state==ADVERTISING_FAST && age>=30000) {
        b->state=ADVERTISING_SLOW;
        b->interval_ms=(uint16_t)(factor>8?4000u:500u*factor);
    } else if (b->state==SUBSCRIBED && b->authorized && age>=60000) {
        b->failures=0;
    }
}
int ble_connected(ble_link_mgr *b,uint32_t now) {
    if (b->state!=ADVERTISING_FAST && b->state!=ADVERTISING_SLOW) return 0;
    b->state=BLE_CONNECTED; b->interval_ms=0; b->since=now; b->mtu=23;
    return 1;
}
int ble_mtu(ble_link_mgr *b,uint16_t mtu) {
    if (mtu<23 || mtu>517 || b->state<BLE_CONNECTED || b->state>SUBSCRIBED) return 0;
    if (b->state==BLE_CONNECTED) b->state=MTU_READY;
    b->mtu=mtu;
    return 1;
}
int ble_subscribe(ble_link_mgr *b,uint32_t now) {
    if (b->state!=MTU_READY) return 0;
    b->state=SUBSCRIBED; b->since=now;
    return 1;
}
/* Só o adaptador de serviço pode informar autorização. CCCD e MTU não bastam. */
int ble_ready(ble_link_mgr *b,uint32_t now) {
    if (b->state!=SUBSCRIBED || b->authorized || !b->ui) return 0;
    b->authorized=1; b->since=now;
    charm_step(b->ui,EV_CONNECT,now,0);
    return 1;
}
void ble_lost(ble_link_mgr *b,uint32_t now) {
    if (b->state<BLE_CONNECTED || b->state>SUBSCRIBED) return;
    b->state=RECONNECTING; b->since=now; b->mtu=0; b->authorized=0;
    if (b->failures<5) b->failures++;
    if (b->ui) charm_step(b->ui,EV_DISCONNECT,now,0);
    if (b->mic) memset(b->mic,0,sizeof *b->mic);
    if (b->stream) memset(b->stream,0,sizeof *b->stream);
    njy_disconnect(b->njy);
    njy_opus_clear(b->opus);
    /* Rascunho e destinatário pertencem ao chat. Nunca repetir uma tentativa. */
    if (b->chat) (void)chat_step(&b->chat->machine,LOST,(njy_bytes){NULL,0});
}
