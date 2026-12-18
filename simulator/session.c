/* Simulador de host, sem rádio. Dados artificiais, ordem só para este teste. */
#include "njy_chat_ops.h"
#include "njy_proto.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define LIT(s) ((njy_bytes){(const uint8_t *)(s), sizeof(s) - 1})
#define NIL ((njy_bytes){0})
static njy_link link;
static unsigned writes, alerts, sends, texts;
static int fail_tx;
static const njy_bytes firmware = LIT("NJ-LFH-2.0.5"), product = LIT("SIM"),
                       caps = LIT("\xe0\x01\x9a\x01\x08\x00\x02\x00\x01");
static int same(njy_bytes a, njy_bytes b) {
  return a.size == b.size && !memcmp(a.data, b.data, a.size);
}
static int transmit(void *user, const uint8_t *p, size_t n) {
  (void)user;
  if (fail_tx)
    return -1;
  njy_frame f;
  assert(njy_decode(p, n, &f) == NJY_OK);
  if (f.cmd == 133)
    assert(f.ctrl == 3);
  else {
    assert(f.ctrl == 4);
    switch (f.cmd) {
    case 62:
      assert(same(f.payload, firmware));
      break;
    case 60:
      assert(same(f.payload, product));
      break;
    case 121:
      assert(same(f.payload, caps));
      break;
    case 72:
      assert(same(f.payload, LIT("\x4b")));
      break;
    default:
      assert(0);
    }
  }
  ++writes;
  printf("RX ");
  for (size_t i = 0; i < n; i++)
    printf("%02x", p[i]);
  puts("");
  return 0;
}
static void event(void *user, njy_event ev, uint32_t value, njy_bytes a,
                  njy_bytes b) {
  (void)user;
  switch (ev) {
  case NJY_CLOCK:
    assert(value == 0xf1234567u);
    break;
  case NJY_PHONE:
    assert(value == 2);
    break;
  case NJY_ALERT:
    assert(value == 6 && same(a, LIT("CZ")) && same(b, LIT("TESTE123")));
    ++alerts;
    break;
  case NJY_TEXT:
    assert(same(a, LIT("O\0i\0")));
    ++texts;
    break;
  case NJY_TRANSLATION:
    assert(same(a, LIT("A\0")));
    ++texts;
    break;
  case NJY_OPUS:
    assert(value == 1 && same(a, LIT("\xbc\xff")));
    break;
  case NJY_SESSION:
    assert(value == 1);
    break;
  default:
    assert(0);
  }
}

static njy_status input(uint8_t cmd, uint8_t ctrl, njy_bytes p) {
  uint8_t buf[260];
  size_t n;
  assert(njy_encode((njy_frame){cmd, ctrl, p}, buf, sizeof buf, &n) == NJY_OK);
  return njy_dispatch(&link, buf, n);
}

static njy_status chat_mock(void *ctx, chat_action a, njy_bytes data) {
  (void)ctx;
  (void)data;
  if (a == CONFIRM_SEND)
    ++sends;
  return NJY_OK;
}

static void chat_test(void) {
  njy_chat c = {0};
  assert(chat_step(&c, LINK_REQUEST, NIL) == NJY_UNIMPLEMENTED);
  c.handle = chat_mock;
  assert(!chat_step(&c, LINK_REQUEST, NIL));
  assert(!chat_step(&c, QR_RECEIVED, LIT("simulacao")));
  assert(!chat_step(&c, CONNECTED, NIL));
  assert(!chat_step(&c, LIST_RECEIVED, LIT("A")));
  assert(!chat_step(&c, SELECT_CHAT, LIT("A")));
  assert(!chat_step(&c, MESSAGE_RECEIVED, LIT("teste")));
  assert(!chat_step(&c, RECORD_AUDIO, NIL));
  assert(chat_step(&c, CONFIRM_SEND, NIL) == NJY_STATE);
  assert(!chat_step(&c, PREPARE_AUDIO, LIT("audio")));
  assert(!chat_step(&c, CANCEL, NIL));
  assert(chat_step(&c, CONFIRM_SEND, NIL) == NJY_STATE);
  assert(!chat_step(&c, TRANSCRIBE, NIL));
  assert(!chat_step(&c, PREPARE_TEXT, LIT("ola")));
  assert(sends == 0 && c.state == CHAT_PREVIEW);
  assert(!chat_step(&c, CONFIRM_SEND, NIL));
  assert(chat_step(&c, CONFIRM_SEND, NIL) == NJY_STATE);
  assert(!chat_step(&c, ACCEPTED, NIL) && c.state == CHAT_ACCEPTED);
  assert(!chat_step(&c, DELIVERED, NIL) && c.state == CHAT_DELIVERED);
  assert(!chat_step(&c, RECORD_AUDIO, NIL));
  assert(!chat_step(&c, PREPARE_AUDIO, LIT("audio")));
  assert(sends == 1);
  assert(!chat_step(&c, CONFIRM_SEND, NIL));
  assert(!chat_step(&c, LOST, NIL) && c.state == CHAT_UNKNOWN);
  assert(chat_step(&c, CONFIRM_SEND, NIL) == NJY_STATE);
  assert(!chat_step(&c, LINK_REQUEST, NIL) && sends == 2);
  assert(!chat_step(&c, CLOSE, NIL));
}

int main(void) {
  njy_config cfg = {NULL, transmit, event, firmware, product, caps, 75, 1};
  njy_bytes read = LIT("\0");
  assert(input(62, 1, read) == NJY_STATE);
  assert(!njy_connect(&link, &cfg));
  assert(!input(62, 1, read));
  assert(!input(60, 1, read));
  assert(!input(121, 1, read));
  assert(!input(72, 1, read));
  assert(!input(67, 2, LIT("\x67\x45\x23\xf1")));
  assert(!input(103, 2, LIT("\2")));
  assert(!input(11, 2,
                LIT("\x06\x02\x08"
                    "CZ: TESTE123")));
  assert(writes == 4 && alerts == 1);
  assert(!njy_voice(&link, 3, LIT("\1\0\1")));
  assert(!njy_voice(&link, 3, LIT("\2\1\xbc\xff")));
  assert(!njy_voice(&link, 3, LIT("\1\1\1")));
  assert(!input(133, 2, LIT("\3\2\1O\0")));
  assert(!input(133, 2, LIT("\3\2\2i\0")));
  assert(texts == 1);
  njy_disconnect(&link);
  assert(link.connected == 0 && link.used == 0);
  assert(!njy_connect(&link, &cfg));
  assert(input(11, 2, LIT("\6\1\1A: \xc0")) == NJY_FRAME);
  assert(input(11, 2, LIT("\6\2\1A: b")) == NJY_FRAME);
  assert(alerts == 1);
  assert(input(133, 2, LIT("\2\1\xbc\xff")) == NJY_STATE);
  assert(input(133, 2, LIT("\3\3\2i\0")) == NJY_STATE);
  assert(!input(133, 2, LIT("\3\3\1O\0")));
  assert(input(133, 2, LIT("\3\3\3i\0")) == NJY_STATE);
  assert(!input(133, 2, LIT("\3\2\1O\0")));
  assert(input(133, 2, LIT("\3\2\1O\0")) == NJY_STATE);
  assert(input(133, 2, LIT("\3\1\1\0\xd8")) == NJY_FRAME);
  assert(!input(133, 2, LIT("\4\1\1\xfe\xff\0A")));
  assert(texts == 2);
  assert(input(254, 2, NIL) == NJY_UNSUPPORTED);
  uint8_t bad[] = {188, 62, 1, 1, 0, 1};
  assert(njy_dispatch(&link, bad, 6) == NJY_CHECKSUM);
  assert(njy_dispatch(&link, bad, 5) == NJY_FRAME);
  bad[0] = 0;
  assert(njy_dispatch(&link, bad, 6) == NJY_FRAME);
  size_t n;
  assert(njy_encode((njy_frame){62, 4, firmware}, bad, 6, &n) == NJY_FULL &&
         n == 0);
  fail_tx = 1;
  assert(njy_voice(&link, 3, LIT("\1\0\1")) == NJY_TRANSPORT &&
         !link.recording);
  fail_tx = 0;
  assert(!input(133, 2, LIT("\1\0\1")));
  assert(!input(133, 2, LIT("\2\1\xbc\xff")));
  njy_disconnect(&link);
  assert(!link.recording);
  cfg.index_base = 0;
  assert(!njy_connect(&link, &cfg));
  assert(!input(133, 2, LIT("\3\1\0O\0i\0")));
  assert(texts == 3);
  njy_disconnect(&link);
  chat_test();
  fprintf(stderr, "Simulação NJY e chat OK, contexto NJY %zu bytes no host\n",
          sizeof link);
}
