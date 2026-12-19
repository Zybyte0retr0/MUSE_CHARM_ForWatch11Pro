#ifndef CHARM_EVENTS_H
#define CHARM_EVENTS_H
#include "charm.h"
#include "njy_proto.h"
#include "../../muse/presentation.h"
/* Chamadas apenas pela tarefa dona da UI. */
void charm_voice_apply(charm *, charm_voice_state, uint32_t);
njy_status charm_notification(charm *, const uint8_t *, size_t, uint32_t);
#endif
