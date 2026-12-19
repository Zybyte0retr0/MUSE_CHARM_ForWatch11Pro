#include "muse.h"
#include "mgcommands.h" /* SDK: protocols/ */
#include "sbc.h"        /* SDK: xplat/libsbc */

/* falha na compilação se o SDK mudar os valores que o núcleo usa */
typedef char muse_values_match[(MUSE_IDLE == (int)mg_assistant_state_idle &&
                                MUSE_THINKING == (int)mg_assistant_state_thinking &&
                                MUSE_RESPONDING == (int)mg_assistant_state_responding &&
                                MUSE_DONE == (int)mg_assistant_state_done &&
                                MUSE_ERROR == (int)mg_assistant_state_error) ? 1 : -1];

int charm_muse_control(charm *m, const uint8_t *data, size_t len, uint32_t now)
{
    if (len < 2 || data[0] != mg_command_assistant_state) return 0;
    charm_step(m, EV_MUSE, now, data[1]); /* valor desconhecido é ignorado pelo núcleo */
    return 1;
}

int charm_muse_encode(const int16_t pcm[CHARM_SBC_SAMPLES], uint8_t out[CHARM_SBC_FRAME])
{
    static sbc_t sbc;
    static int ready;
    static const struct sbc_frame frame = { .freq = SBC_FREQ_16K, .mode = SBC_MODE_MONO,
        .bam = SBC_BAM_LOUDNESS, .nblocks = 16, .nsubbands = 8, .bitpool = 26 };
    if (!ready) { sbc_reset(&sbc); ready = 1; }
    return sbc_encode(&sbc, pcm, 1, 0, 0, &frame, out, CHARM_SBC_FRAME);
}
