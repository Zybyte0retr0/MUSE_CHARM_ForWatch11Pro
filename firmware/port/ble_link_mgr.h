#ifndef CEZ_BLE_LINK_H
#define CEZ_BLE_LINK_H
#include "../core/charm.h"
#include "../audio/audio_dsp.h"
#include "njy_chat_ops.h"
typedef enum { BLE_DISCONNECTED, ADVERTISING_FAST, ADVERTISING_SLOW,
               BLE_CONNECTED, MTU_READY, SUBSCRIBED, RECONNECTING } ble_state;
typedef struct {
    ble_state state;
    uint32_t since;
    uint16_t mtu, interval_ms;
    uint8_t failures, authorized;
    charm *ui;
    njy_link *njy;
    njy_stream *stream;
    njy_opus_ring *opus;
    audio_dsp *mic;
    chat_adapter *chat;
} ble_link_mgr;
void ble_poll(ble_link_mgr *,uint32_t);
int ble_connected(ble_link_mgr *,uint32_t);
int ble_mtu(ble_link_mgr *,uint16_t);
int ble_subscribe(ble_link_mgr *,uint32_t);
int ble_ready(ble_link_mgr *,uint32_t);
void ble_lost(ble_link_mgr *,uint32_t);
#endif
