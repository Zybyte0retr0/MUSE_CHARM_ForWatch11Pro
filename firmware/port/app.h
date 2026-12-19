#ifndef CHARM_APP_H
#define CHARM_APP_H
#include "render_opt.h"
#include "ble_link_mgr.h"
#include "../storage/nv_store.h"
#include "../../muse/setup_port.h"
/* A placa mantém os contextos vivos. setup é opcional e já inicializado. */
int cezware_bind(const charm_hal *,const nv_store *,ble_link_mgr *,charm_setup *);
void cezware_start(void);
void cezware_loop(void);
charm *cezware_state(void);
void cezware_byte(uint8_t);
int cezware_pcm(int16_t block[AUDIO_SAMPLES],int last);
#endif
