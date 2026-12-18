#ifndef CHARM_SETUP_PORT_H
#define CHARM_SETUP_PORT_H
#include "mg_link_setup.h"
/* Uma única conexão BLE. A placa fornece todos os hooks e o relógio monotônico.
 */
typedef struct {
  mgls_t core;
  bool ready;
  bool online;
} charm_setup;
int charm_setup_init(charm_setup *, const mgls_config_t *);
bool charm_setup_connect(charm_setup *, uint16_t mtu, uint32_t now);
bool charm_setup_rx(charm_setup *, const uint8_t *, size_t, uint32_t now);
bool charm_setup_talk_consumed(charm_setup *, uint32_t now);
void charm_setup_poll(charm_setup *, uint32_t now);
void charm_setup_drop(charm_setup *);
#endif
