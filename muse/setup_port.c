#include "setup_port.h"
#include <string.h>

int charm_setup_init(charm_setup *p, const mgls_config_t *cfg) {
  if (!p)
    return MGLS_E_CONFIG;
  memset(p, 0, sizeof *p);
  if (!cfg)
    return MGLS_E_CONFIG;
  int code = mgls_init(&p->core, cfg);
  p->ready = code == MGLS_OK;
  return code;
}
bool charm_setup_connect(charm_setup *p, uint16_t mtu, uint32_t now) {
  if (!p || !p->ready || p->online || mtu < 23 || mtu > 517)
    return false;
  mgls_connected(&p->core, now);
  mgls_mtu_changed(&p->core, mtu);
  p->online = true;
  return true;
}
void charm_setup_poll(charm_setup *p, uint32_t now) {
  if (p && p->ready && p->online)
    mgls_poll(&p->core, now);
}
bool charm_setup_rx(charm_setup *p, const uint8_t *data, size_t n,
                    uint32_t now) {
  if (!p || !p->online || !data || !n || n > 512)
    return false;
  mgls_rx(&p->core, data, n);
  charm_setup_poll(p, now);
  return true;
}
bool charm_setup_talk_consumed(charm_setup *p, uint32_t now) {
  if (!p || !p->online)
    return false;
  enum mgls_press result = mgls_press_key(&p->core, MGLS_KEY_TALK);
  charm_setup_poll(p, now);
  return result != MGLS_PRESS_NONE;
}
void charm_setup_drop(charm_setup *p) {
  if (p && p->online) {
    mgls_disconnected(&p->core);
    p->online = false;
  }
}
