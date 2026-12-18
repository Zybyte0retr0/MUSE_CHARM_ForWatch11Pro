#include "setup_port.h"
#include <assert.h>
#include <stdio.h>
static bool holds(void *ctx) {
  (void)ctx;
  return false;
}
static bool prompt(void *ctx, uint32_t ms) {
  (void)ctx;
  (void)ms;
  return false;
}
int main(void) {
  static charm_setup port;
  static const uint8_t id[6] = {2, 0, 0, 0, 0, 1};
  static const mgls_config_t incomplete = {.bd_addr = id};
  static const mgls_config_t fixture = {
      .bd_addr = id, .set_up = holds, .may_prompt = prompt};
  assert(charm_setup_init(&port, &incomplete) == MGLS_E_CONFIG);
  assert(!charm_setup_connect(&port, 23, 1));
  assert(charm_setup_init(&port, &fixture) == MGLS_OK);
  assert(!charm_setup_connect(&port, 22, 1));
  assert(charm_setup_connect(&port, 23, 2));
  assert(!charm_setup_connect(&port, 23, 3));
  assert(!charm_setup_rx(&port, NULL, 0, 4));
  assert(!charm_setup_talk_consumed(&port, 5));
  charm_setup_drop(&port);
  assert(charm_setup_connect(&port, 185, 100));
  charm_setup_drop(&port);
  assert(!port.online);
  puts("Adaptador Muse validado sem pareamento físico");
}
