#include "presentation.h"

static bool valid(const charm_clip *c) { return c->count && c->fps; }
bool charm_play(charm_player *p, uint16_t id, uint32_t now) {
  if (!p || !p->catalog || p->active >= p->count || !valid(p->catalog))
    return false;
  for (size_t i = 0; i < p->count; i++) {
    const charm_clip *c = &p->catalog[i];
    if (c->id != id)
      continue;
    if (!valid(c) || p->catalog[p->active].priority > c->priority)
      return false;
    p->active = i;
    p->start = now;
    return true;
  }
  return false;
}
bool charm_tick(charm_player *p, uint32_t now, uint16_t *id, uint16_t *frame) {
  if (!p || !id || !frame || !p->catalog || p->active >= p->count ||
      !valid(p->catalog))
    return false;
  const charm_clip *c = &p->catalog[p->active];
  if (!valid(c))
    return false;
  uint32_t elapsed = now - p->start;
  uint64_t index = (uint64_t)elapsed * c->fps / 1000;
  if ((!c->loop && index >= c->count) ||
      (c->duration_ms && elapsed >= c->duration_ms)) {
    p->active = 0;
    p->start = now;
    c = p->catalog;
    index = 0;
  }
  *id = c->id;
  *frame = (uint16_t)(index % c->count);
  return true;
}
bool charm_voice_event(charm_voice *v, charm_input in, const uint8_t *buf,
                       size_t size) {
  if (!v || !v->handle || (size && !buf))
    return false;
  charm_voice_state next = v->state;
  switch (in) {
  case VOICE_READY:
    if (v->state != MUSE_OFF && v->state != MUSE_FAILED)
      return false;
    next = MUSE_VOICE_IDLE;
    break;
  case VOICE_HOLD:
    if (v->state != MUSE_VOICE_IDLE)
      return false;
    next = MUSE_LISTEN;
    break;
  case VOICE_AUDIO:
    if (v->state != MUSE_LISTEN || !size)
      return false;
    break;
  case VOICE_RELEASE:
    if (v->state != MUSE_LISTEN)
      return false;
    next = MUSE_THINK;
    break;
  case VOICE_REPLY:
    if ((v->state != MUSE_THINK && v->state != MUSE_SPEAK) || !size)
      return false;
    next = MUSE_SPEAK;
    break;
  case VOICE_END:
    if (v->state != MUSE_SPEAK && v->state != MUSE_THINK)
      return false;
    next = MUSE_VOICE_IDLE;
    break;
  case VOICE_LOST:
    next = MUSE_OFF;
    break;
  default:
    return false;
  }
  bool success = v->handle(v->user, in, buf, size);
  v->state = (success || in == VOICE_LOST) ? next : MUSE_FAILED;
  return success;
}
