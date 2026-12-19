#include "../firmware/audio/audio_dsp.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
#include <string.h>

static int stalled;
static int mock(void *ctx,const uint8_t *p,size_t n) {
    (void)ctx;
    assert(n>7 && p[1]==0x85 && p[4]==2);
    return stalled;
}
int main(int argc,char **argv) {
    static njy_opus_ring q;
    static njy_link l;
    int16_t a[AUDIO_SAMPLES]={0};
    audio_dsp d; audio_begin(&d);
    assert(!audio_process(&d,a,0));
    for (int i=0;i<AUDIO_SAMPLES;i++) a[i]=1800;
    audio_begin(&d); assert(!audio_process(&d,a,1) && !d.heard);
    njy_bytes b={(const uint8_t*)"xy",2};
    assert(audio_queue(&q,&d,0,b)==AUDIO_BUSY && !q.count);
    for (int i=0;i<AUDIO_SAMPLES;i++) a[i]=(int16_t)(i%2?32767:-32768);
    audio_begin(&d); assert(audio_process(&d,a,1) && d.heard && !a[0] && !a[159]);
    l.connected=1;l.recording=1;l.config.write=mock;
    for(unsigned jitter=200;jitter<=500;jitter+=100) {
        unsigned drops=0;
        stalled=1;
        for (unsigned ms=0;ms<jitter;ms+=20) {
            if (audio_queue(&q,&d,(uint8_t)ms,b)==AUDIO_OVERRUN) drops++;
            assert(audio_pump(&q,&l,3)==AUDIO_BUSY);
        }
        assert(!drops && q.count==jitter/20);
        stalled=0;
        while (q.count) assert(audio_pump(&q,&l,3)==AUDIO_OK);
        assert(audio_pump(&q,&l,3)==AUDIO_UNDERRUN);
        printf("Jitter %u ms: %u excedentes sinalizados\n",jitter,drops);
    }
    audio_begin(&d);
    for(unsigned i=0;i<NJY_OPUS_SLOTS;i++) assert(!njy_opus_push(&q,(uint8_t)i,b));
    d.voiced=1; assert(audio_queue(&q,&d,0,b)==AUDIO_OVERRUN);
    njy_opus_clear(&q);
    int16_t tone[AUDIO_SAMPLES];
    for(int i=0;i<AUDIO_SAMPLES;i++) tone[i]=(int16_t)(1200+(i%32<16?7000:-7000));
    clock_t start=clock();
    unsigned voiced=0;
    for (int k=0;k<100000;k++) {
        memcpy(a,tone,sizeof a);
        voiced+=(unsigned)audio_process(&d,a,k==99999);
    }
    assert(voiced==100000);
    printf("DSP %zu B, %.3f us/bloco de 10 ms (100000 blocos)\n",sizeof d,
           10.0*(double)(clock()-start)/CLOCKS_PER_SEC);
    if (argc==2) {
        FILE *f=fopen(argv[1],"rb"); assert(f); audio_begin(&d);
        while(fread(a,sizeof a,1,f)) (void)audio_process(&d,a,0);
        fclose(f); puts(d.heard?"Voz provável":"Nada ouvido");
    }
}
