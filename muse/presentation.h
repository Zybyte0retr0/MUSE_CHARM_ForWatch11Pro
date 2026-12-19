#ifndef CHARM_PRESENTATION_H
#define CHARM_PRESENTATION_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Nenhum quadro é alocado ou duplicado. O catálogo e os pixels pertencem à UI.
 */
typedef struct {
  uint16_t id, count;
  uint8_t fps, priority;
  bool loop;
  uint32_t duration_ms; /* zero usa a duração natural */
} charm_clip;
typedef struct {
  const charm_clip *catalog;
  size_t count, active;
  uint32_t start;
} charm_player;
bool charm_play(charm_player *, uint16_t id, uint32_t now);
bool charm_tick(charm_player *, uint32_t now, uint16_t *id, uint16_t *frame);

/* A camada de voz recebe a conexão autorizada pelo transporte, nunca o chat. */
typedef enum {
  MUSE_OFF,
  MUSE_VOICE_IDLE,
  MUSE_LISTEN,
  MUSE_THINK,
  MUSE_SPEAK,
  MUSE_FAILED
} charm_voice_state;
typedef enum {
  VOICE_READY,
  VOICE_HOLD,
  VOICE_AUDIO,
  VOICE_RELEASE,
  VOICE_REPLY,
  VOICE_END,
  VOICE_LOST
} charm_input;
typedef struct {
  charm_voice_state state;
  void *user;
  bool (*handle)(void *, charm_input, const uint8_t *, size_t);
} charm_voice;
bool charm_voice_event(charm_voice *, charm_input, const uint8_t *, size_t);
#endif
