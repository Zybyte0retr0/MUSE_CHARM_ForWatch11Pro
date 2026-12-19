#include "audio_dsp.h"
#include <limits.h>

void audio_begin(audio_dsp *d) {
    *d=(audio_dsp){.gain_q8=256,.active=1};
}
int audio_process(audio_dsp *d,int16_t pcm[AUDIO_SAMPLES],int last) {
    if (!d || !pcm || !d->active) return 0;
    int first=!d->heard;
    if (!d->initialized) {
        d->dc_q8=(int32_t)pcm[0]*256;
        d->initialized=1;
    }
    int32_t peak=0;
    uint64_t energy=0;
    for (int i=0;i<AUDIO_SAMPLES;i++) {
        int32_t v=(int32_t)pcm[i]*256-d->dc_q8;
        d->dc_q8+=v/64;
        int32_t x=v/256;
        if (x>INT16_MAX) x=INT16_MAX;
        if (x<INT16_MIN) x=INT16_MIN;
        pcm[i]=(int16_t)x;
        energy+=(uint32_t)(x*x);
        if (x<0) x=-x;
        if (x>peak) peak=x;
    }
    d->voiced=energy>=(uint64_t)AUDIO_SAMPLES*180*180;
    d->active=(uint8_t)!last;
    if (!d->voiced) return 0;
    d->heard=1;
    /* Ganho de 0,5x a 2x, ataque rápido e recuperação lenta. Rampa de 5 ms. */
    int32_t target=18000*256/peak;
    if (target>512) target=512;
    if (target<128) target=128;
    d->gain_q8+=(target-d->gain_q8)/(target<d->gain_q8?2:8);
    for (int i=0;i<AUDIO_SAMPLES;i++) {
        int32_t x=pcm[i]*d->gain_q8/256;
        if (first && i<80) x=x*i/80;
        if (last && i>=80) x=x*(159-i)/80;
        if (x>INT16_MAX) x=INT16_MAX;
        if (x<INT16_MIN) x=INT16_MIN;
        pcm[i]=(int16_t)x;
    }
    return 1;
}
audio_status audio_queue(njy_opus_ring *q,const audio_dsp *d,uint8_t seq,njy_bytes b) {
    if (!d || !d->voiced) return AUDIO_BUSY;
    njy_status rc=njy_opus_push(q,seq,b);
    return rc==NJY_FULL?AUDIO_OVERRUN:rc==NJY_OK?AUDIO_OK:AUDIO_BUSY;
}
audio_status audio_pump(njy_opus_ring *q,njy_link *l,uint8_t ctrl) {
    if (!q || !q->count) return AUDIO_UNDERRUN;
    return njy_opus_drain_one(q,l,ctrl)==NJY_OK?AUDIO_OK:AUDIO_BUSY;
}
