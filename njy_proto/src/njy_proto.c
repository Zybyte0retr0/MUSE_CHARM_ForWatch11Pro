#include "njy_proto.h"
#include <string.h>

static uint8_t sum(njy_bytes b) {
  uint8_t s = 0;
  for (size_t i = 0; i < b.size; i++)
    s = (uint8_t)(s + b.data[i]);
  return s;
}
njy_status njy_encode(njy_frame f, uint8_t *out, size_t cap, size_t *written) {
  if (!written)
    return NJY_FRAME;
  *written = 0;
  if (!out || f.ctrl < 1 || f.ctrl > 4 || f.payload.size > 255 ||
      (f.payload.size && !f.payload.data))
    return NJY_FRAME;
  size_t n = f.payload.size;
  if (cap < n + 5)
    return NJY_FULL;
  if (n)
    memmove(out + 4, f.payload.data, n);
  out[0] = 188;
  out[1] = f.cmd;
  out[2] = f.ctrl;
  out[3] = (uint8_t)n;
  out[4 + n] = sum((njy_bytes){out + 4, n});
  *written = n + 5;
  return NJY_OK;
}
njy_status njy_decode(const uint8_t *data, size_t n, njy_frame *out) {
  if (!out || !data || n < 5 || data[0] != 188 || data[2] < 1 || data[2] > 4 ||
      n != 5u + data[3])
    return NJY_FRAME;
  njy_bytes p = {data + 4, n - 5};
  if (sum(p) != data[n - 1])
    return NJY_CHECKSUM;
  *out = (njy_frame){data[1], data[2], p};
  return NJY_OK;
}
static int ident(njy_bytes b) {
  if (!b.data || !b.size || b.size > 255)
    return 0;
  for (size_t i = 0; i < b.size; i++)
    if (b.data[i] < 32 || b.data[i] > 126)
      return 0;
  return 1;
}
njy_status njy_connect(njy_link *l, const njy_config *c) {
  if (!l || !c || c->index_base > 1 || c->battery > 100 || !ident(c->version) ||
      !ident(c->product) || !c->capabilities.data || c->capabilities.size < 9 ||
      c->capabilities.size > 255)
    return NJY_FRAME;
  njy_config cfg = *c;
  memset(l, 0, sizeof *l);
  l->config = cfg;
  l->connected = 1;
  return NJY_OK;
}
void njy_disconnect(njy_link *l) {
  if (l)
    memset(l, 0, sizeof *l);
}

static njy_status send_frame(njy_link *l, uint8_t cmd, uint8_t ctrl,
                             njy_bytes b) {
  size_t n;
  if (!l->config.write)
    return NJY_UNIMPLEMENTED;
  njy_status e = njy_encode((njy_frame){cmd, ctrl, b}, l->tx, sizeof l->tx, &n);
  if (e)
    return e;
  return l->config.write(l->config.user, l->tx, n) == 0 ? NJY_OK
                                                        : NJY_TRANSPORT;
}

static int utf8(njy_bytes b) {
  size_t len;
  return njy_utf8_prefix(b,b.size,&len)==NJY_OK;
}
static void clear_parts(njy_link *l) {
  l->used = 0;
  l->next = 0;
  l->total = 0;
  l->subtype = 0;
  memset(l->text, 0, sizeof l->text);
}
/* Aceita pares substitutos que atravessam a fronteira entre blocos. */
static int unicode_ok(const uint8_t *p, size_t n) {
  int high = 0;
  for (size_t i = 1; i < n; i += 2) {
    int low = p[i] >= 0xdc && p[i] <= 0xdf;
    if (high != low)
      return 0;
    high = p[i] >= 0xd8 && p[i] <= 0xdb;
  }
  return !high;
}
static njy_status text_part(njy_link *l, const uint8_t *p, size_t n) {
  if (n < 5 || n > 203 || !(n & 1) || !p[1] || p[1] > 3) {
    clear_parts(l);
    return NJY_FRAME;
  }
  if (p[2] != l->next + l->config.index_base ||
      (l->next && (l->total != p[1] || l->subtype != p[0]))) {
    clear_parts(l);
    return NJY_STATE;
  }
  if (n - 3 > sizeof l->text - l->used) {
    clear_parts(l);
    return NJY_FULL;
  }
  l->total = p[1];
  l->subtype = p[0];
  memcpy(l->text + l->used, p + 3, n - 3);
  l->used += n - 3;
  if (++l->next < l->total)
    return NJY_OK;
  uint8_t *s = l->text;
  size_t size = l->used;
  if (s[0] == 254 && s[1] == 255) {
    for (size_t i = 0; i < size; i += 2) {
      uint8_t v = s[i];
      s[i] = s[i + 1];
      s[i + 1] = v;
    }
  }
  if (s[0] == 255 && s[1] == 254) {
    s += 2;
    size -= 2;
  }
  int valid = size && unicode_ok(s, size);
  if (valid)
    l->config.receive(l->config.user, p[0] == 3 ? NJY_TEXT : NJY_TRANSLATION, 0,
                      (njy_bytes){s, size}, (njy_bytes){NULL, 0});
  clear_parts(l);
  return valid ? NJY_OK : NJY_FRAME;
}
static njy_status voice(njy_link *l, const uint8_t *p, size_t n, int outgoing,
                        uint8_t ctrl) {
  if (!n || !p || n > 255)
    return NJY_FRAME;
  njy_event ev;
  unsigned id = 0;
  size_t offset = 1;
  switch (p[0]) {
  case 0:
    if (n > 2)
      return NJY_FRAME;
    ev = NJY_VOICE_SUPPORT;
    break;
  case 1:
    if (n != 3 || p[1] > 1)
      return NJY_FRAME;
    if (l->recording != p[1])
      return NJY_STATE;
    ev = NJY_SESSION;
    id = p[2];
    break;
  case 2:
    if (n < 3)
      return NJY_FRAME;
    if (!l->recording)
      return NJY_STATE;
    ev = NJY_OPUS;
    id = p[1];
    offset = 2;
    break;
  case 3:
  case 4:
    if (outgoing || l->recording)
      return NJY_STATE;
    return text_part(l, p, n);
  default:
    return NJY_UNSUPPORTED;
  }
  if (outgoing) {
    njy_status status = send_frame(l, 133, ctrl, (njy_bytes){p, n});
    if (status)
      return status;
  }
  if (ev == NJY_SESSION) {
    l->recording = (uint8_t)!p[1];
    clear_parts(l);
  }
  if (!outgoing)
    l->config.receive(l->config.user, ev, id,
                      (njy_bytes){p + offset, n - offset}, (njy_bytes){NULL, 0});
  return NJY_OK;
}
njy_status njy_voice(njy_link *l, uint8_t ctrl, njy_bytes b) {
  if (!l || !l->connected)
    return NJY_STATE;
  if (ctrl != 2 && ctrl != 3 && ctrl != 4)
    return NJY_FRAME;
  return voice(l, b.data, b.size, 1, ctrl);
}
njy_status njy_dispatch(njy_link *l, const uint8_t *data, size_t length) {
  if (!l || !l->connected)
    return NJY_STATE;
  njy_frame f;
  njy_status status = njy_decode(data, length, &f);
  if (status) {
    clear_parts(l);
    return status;
  }
  const uint8_t *p = f.payload.data;
  size_t n = f.payload.size;
  njy_config *c = &l->config;
  if (f.ctrl == 1) {
    if (n != 1 || p[0] != 0)
      return NJY_FRAME;
    njy_bytes reply;
    switch (f.cmd) {
    case 60:
      reply = c->product;
      break;
    case 62:
      reply = c->version;
      break;
    case 121:
      reply = c->capabilities;
      break;
    case 72:
      reply = (njy_bytes){&c->battery, 1};
      break;
    default:
      return NJY_UNSUPPORTED;
    }
    return send_frame(l, f.cmd, 4, reply);
  }
  if (!c->receive)
    return NJY_UNIMPLEMENTED;
  if (f.cmd == 133)
    return voice(l, p, n, 0, f.ctrl);
  if (f.ctrl != 2)
    return NJY_UNSUPPORTED;
  njy_bytes empty = {NULL, 0};
  switch (f.cmd) {
  case 67:
    if (n != 4)
      return NJY_FRAME;
    c->receive(c->user, NJY_CLOCK,
               (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
                   (uint32_t)p[3] << 24,
               empty, empty);
    break;
  case 103:
    if (n != 1)
      return NJY_FRAME;
    c->receive(c->user, NJY_PHONE, p[0], empty, empty);
    break;
  case 11: {
    njy_bytes title, body;
    if (njy_alert_fields(f.payload,&title,&body)) return NJY_FRAME;
    c->receive(c->user, NJY_ALERT, p[0], title, body);
    break;
  }
  default:
    return NJY_UNSUPPORTED;
  }
  return NJY_OK;
}

int njy_expire(njy_stream *s, uint32_t now) {
  if (!s || !s->used || now-s->start < NJY_FRAME_MS) return 0;
  s->used = 0;
  return 1;
}

njy_status njy_feed(njy_stream *s, uint8_t b, uint32_t now,
                    njy_complete done, void *ctx) {
  if (!s || !done) return NJY_FRAME;
  njy_expire(s, now);
  if (!s->used) {
    if (b != 0xbc) return NJY_OK;
    s->start = now;
  }
  if (s->used == 2 && (b < 1 || b > 4)) {
    s->used = 0;
    if (b == 0xbc) { s->frame[s->used++] = b; s->start = now; }
    return NJY_FRAME;
  }
  /* Uma vez conhecido N, todo byte até o checksum pertence ao quadro. */
  s->frame[s->used++] = b;
  if (s->used >= 5 && s->used == 5u+s->frame[3]) {
    njy_frame f;
    size_t n = s->used;
    s->used = 0;
    njy_status rc = njy_decode(s->frame, n, &f);
    if (rc == NJY_OK) done(ctx, s->frame, n);
    return rc;
  }
  return NJY_OK;
}

njy_status njy_opus_push(njy_opus_ring *q, uint8_t seq, njy_bytes b) {
  if (!q || !b.data || !b.size || b.size > 253) return NJY_FRAME;
  if (q->count == NJY_OPUS_SLOTS) return NJY_FULL;
  unsigned i = (q->head + q->count) % NJY_OPUS_SLOTS;
  q->packet[i][0]=2;
  q->packet[i][1]=seq;
  memcpy(q->packet[i]+2,b.data,b.size);
  q->size[i]=(uint8_t)(b.size+2);
  ++q->count;
  return NJY_OK;
}
njy_status njy_opus_drain_one(njy_opus_ring *q, njy_link *l, uint8_t ctrl) {
  if (!q || !q->count) return NJY_STATE;
  unsigned i=q->head;
  njy_status rc=njy_voice(l,ctrl,(njy_bytes){q->packet[i],q->size[i]});
  if (rc == NJY_OK) {
    memset(q->packet[i],0,q->size[i]);
    q->head=(i+1)%NJY_OPUS_SLOTS;
    --q->count;
  }
  return rc;
}
void njy_opus_clear(njy_opus_ring *q) {
  if (q) memset(q,0,sizeof *q);
}

njy_status njy_alert_fields(njy_bytes b,njy_bytes *title,njy_bytes *body) {
    const uint8_t *p=b.data;
    size_t n=b.size;
    if (!p || !title || !body || n < 5 || p[1] > 98 || !p[2] || p[2] > 100 ||
        n != 5u + p[1] + p[2] || p[3+p[1]]!=':' || p[4+p[1]]!=' ') return NJY_FRAME;
    *title=(njy_bytes){p+3,p[1]};
    *body=(njy_bytes){p+5+p[1],p[2]};
    return utf8(*title) && utf8(*body) ? NJY_OK : NJY_FRAME;
}
