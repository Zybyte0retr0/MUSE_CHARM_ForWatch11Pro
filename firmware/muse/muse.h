/* Ligação do núcleo com o protocolo musegadgets, usando o SDK oficial (nada de constantes copiadas). */
#ifndef CHARM_MUSE_H
#define CHARM_MUSE_H
#include <stddef.h>
#include "../core/charm.h"

#define CHARM_SBC_SAMPLES 128 /* 16 blocos x 8 sub-bandas: 8 ms a 16 kHz */
#define CHARM_SBC_FRAME 60    /* 60 kb/s, o padrão do protocolo */

/* Uma escrita do app na característica Control. Devolve 1 se foi tratada. */
int charm_muse_control(charm *m, const uint8_t *data, size_t len, uint32_t now_ms);
/* Codifica 8 ms de microfone para a característica Data. Devolve 0 se ok. */
int charm_muse_encode(const int16_t pcm[CHARM_SBC_SAMPLES], uint8_t out[CHARM_SBC_FRAME]);
#endif
