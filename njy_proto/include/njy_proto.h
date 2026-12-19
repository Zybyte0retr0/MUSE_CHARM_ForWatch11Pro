#ifndef NJY_PROTO_H
#define NJY_PROTO_H
#include <stddef.h>
#include <stdint.h>
#define NJY_LIMIT 260
#define NJY_TEXT_LIMIT 600

typedef enum {
  NJY_OK,
  NJY_FRAME,
  NJY_CHECKSUM,
  NJY_UNSUPPORTED,
  NJY_STATE,
  NJY_FULL,
  NJY_UNIMPLEMENTED,
  NJY_TRANSPORT
} njy_status;
typedef struct {
  const uint8_t *data;
  size_t size;
} njy_bytes;
typedef struct {
  uint8_t cmd, ctrl;
  njy_bytes payload;
} njy_frame;
typedef enum {
  NJY_ALERT,
  NJY_CLOCK,
  NJY_PHONE,
  NJY_VOICE_SUPPORT,
  NJY_SESSION,
  NJY_OPUS,
  NJY_TEXT,
  NJY_TRANSLATION
} njy_event;

/* Callbacks síncronos, sem reentrada. Copie os dados antes de retornar.
 * ALERT recebe tipo, título e corpo. TEXT recebe UTF-16LE sem BOM.
 * Nenhum callback é instalado implicitamente. */
typedef int (*njy_write)(void *, const uint8_t *, size_t);
typedef void (*njy_receive)(void *, njy_event, uint32_t, njy_bytes, njy_bytes);
typedef struct {
  void *user;
  njy_write write;
  njy_receive receive;
  njy_bytes version, product, capabilities;
  uint8_t battery, index_base;
} njy_config;

typedef struct {
  njy_config config;
  uint8_t connected, recording, total, next, subtype;
  size_t used;
  uint8_t tx[NJY_LIMIT], text[NJY_TEXT_LIMIT];
} njy_link;

/* Um link e seus dados de configuração por conexão, buffers persistentes do
 * chamador. */
njy_status njy_connect(njy_link *, const njy_config *);
void njy_disconnect(njy_link *);
njy_status njy_encode(njy_frame frame, uint8_t *out, size_t capacity,
                      size_t *written);
njy_status njy_decode(const uint8_t *data, size_t length, njy_frame *out);
njy_status njy_dispatch(njy_link *, const uint8_t *data, size_t length);
/* Controle do canal de voz definido pelo adaptador, sem inferir opcodes de
 * chat. */
njy_status njy_voice(njy_link *, uint8_t ctrl, njy_bytes payload);
/* Um fluxo por conexão. 500 ms é uma política de bancada ajustável. */
#define NJY_FRAME_MS 500u
typedef struct {
    uint8_t frame[NJY_LIMIT];
    uint16_t used;
    uint32_t start;
} njy_stream;
typedef void (*njy_complete)(void *, const uint8_t *, size_t);
int njy_expire(njy_stream *, uint32_t now);
njy_status njy_feed(njy_stream *, uint8_t byte, uint32_t now, njy_complete, void *);
/* Tamanhos em bytes, sem NUL. NJY_FULL entrega o prefixo completo que coube. */
njy_status njy_utf8_to_le(njy_bytes, uint8_t *, size_t, size_t *);
njy_status njy_le_to_utf8(njy_bytes, uint8_t *, size_t, size_t *);
njy_status njy_utf8_prefix(njy_bytes, size_t, size_t *);
njy_status njy_alert_fields(njy_bytes, njy_bytes *, njy_bytes *);
njy_status njy_alert_payload(uint8_t, njy_bytes, njy_bytes, uint8_t *, size_t, size_t *);
#define NJY_OPUS_SLOTS 26 /* 520 ms a 20 ms por pacote */
typedef struct {
    uint8_t packet[NJY_OPUS_SLOTS][255], size[NJY_OPUS_SLOTS];
    unsigned head, count;
} njy_opus_ring;
njy_status njy_opus_push(njy_opus_ring *, uint8_t seq, njy_bytes encoded);
njy_status njy_opus_drain_one(njy_opus_ring *, njy_link *, uint8_t ctrl);
void njy_opus_clear(njy_opus_ring *);
#endif
