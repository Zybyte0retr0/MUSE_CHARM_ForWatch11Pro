#include "presentation.h"
#include <assert.h>
#include <stdio.h>
static bool mock(void *ctx, charm_input i, const uint8_t *p, size_t n) {
  (void)ctx;
  (void)i;
  return n == 0 || p[0] == 1;
}
int main(void) {
  charm_clip clips[] = {{10, 8, 8, 0, true, 0},
                        {11, 8, 10, 2, false, 0},
                        {12, 4, 6, 1, true, 500}};
  charm_player player = {clips, 3, 0, 0};
  uint16_t id, frame;
  assert(!charm_play(&player, 99, 0));
  assert(charm_play(&player, 11, 200));
  assert(!charm_play(&player, 12, 300));
  assert(charm_tick(&player, 900, &id, &frame) && id == 11 && frame == 7);
  assert(charm_tick(&player, 1000, &id, &frame) && id == 10 && frame == 0);
  assert(charm_tick(&player, 2125, &id, &frame) && id == 10 && frame == 1);
  assert(charm_play(&player, 12, UINT32_MAX - 100));
  assert(charm_tick(&player, 400, &id, &frame) && id == 10);
  charm_voice v = {MUSE_OFF, NULL, mock};
  const uint8_t bytes[] = {1, 2};
  assert(!charm_voice_event(&v, VOICE_HOLD, NULL, 0));
  assert(charm_voice_event(&v, VOICE_READY, NULL, 0));
  assert(charm_voice_event(&v, VOICE_HOLD, NULL, 0));
  assert(charm_voice_event(&v, VOICE_AUDIO, bytes, 2));
  assert(charm_voice_event(&v, VOICE_RELEASE, NULL, 0));
  assert(!charm_voice_event(&v, VOICE_RELEASE, NULL, 0));
  assert(charm_voice_event(&v, VOICE_REPLY, bytes, 2));
  assert(charm_voice_event(&v, VOICE_END, NULL, 0) && v.state == MUSE_VOICE_IDLE);
  assert(charm_voice_event(&v, VOICE_HOLD, NULL, 0));
  assert(!charm_voice_event(&v, VOICE_AUDIO, bytes + 1, 1) &&
         v.state == MUSE_FAILED);
  assert(charm_voice_event(&v, VOICE_LOST, NULL, 0) && v.state == MUSE_OFF);
  puts("Catálogo sintético e voz simulada OK");
}
