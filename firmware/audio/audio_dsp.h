#ifndef CEZ_DSP_H
#define CEZ_DSP_H
#include <stdint.h>
#include "njy_proto.h"
/* PCM mono, 16 kHz. Uso serial half-duplex, um contexto por canal. */
#define AUDIO_SAMPLES 160
typedef enum { AUDIO_OK, AUDIO_UNDERRUN, AUDIO_OVERRUN, AUDIO_BUSY } audio_status;
typedef struct {
    int32_t dc_q8, gain_q8;
    uint8_t initialized, heard, active, voiced;
} audio_dsp;
void audio_begin(audio_dsp *);
int audio_process(audio_dsp *, int16_t pcm[AUDIO_SAMPLES], int last);
audio_status audio_queue(njy_opus_ring *, const audio_dsp *, uint8_t seq, njy_bytes encoded);
audio_status audio_pump(njy_opus_ring *, njy_link *, uint8_t ctrl);
#endif
