#include "../../firmware/storage/nv_store.h"
#include "../../firmware/storage/crash_log.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t media[2][NV_RECORD];
static int remaining;
static int read_slot(void *ctx,unsigned slot,uint8_t *p,size_t n) {
    (void)ctx; assert(slot<2 && n<=NV_RECORD); memcpy(p,media[slot],n); return 0;
}
static int erase(void *ctx,unsigned slot) {
    (void)ctx;
    for(size_t i=0;i<NV_RECORD;i++) {
        if (!remaining--) return -1;
        media[slot][i]=255;
    }
    return 0;
}
static int program(void *ctx,unsigned slot,size_t pos,const uint8_t *p,size_t n) {
    (void)ctx;
    assert(pos+n<=NV_RECORD && slot<2);
    for(size_t i=0;i<n;i++) {
        if (!remaining--) return -1;
        media[slot][pos+i]&=p[i];
    }
    return 0;
}
int main(void) {
    nv_store dev={NULL,read_slot,erase,program};
    nv_settings a={4,2,1,12,1},b={1,5,0,33,0},v;
    assert(nv_crc32((const uint8_t*)"123456789",9)==0xcbf43926u);
    for(int cut=0;cut<=48;cut++) {
        memset(media,255,sizeof media); remaining=200;
        assert(nv_load(&dev,&v)==1 && !nv_save(&dev,&b) && !nv_save(&dev,&a));
        remaining=cut;
        assert(nv_save(&dev,&b)==(cut==48?0:-1));
        assert(!nv_load(&dev,&v) && !memcmp(&v,cut==48?&b:&a,sizeof v));
    }
    assert(!nv_save(&dev,&b) && remaining==0);
    media[0][9]^=1;
    assert(!nv_load(&dev,&v) && v.volume==2);
    charm m={.s=S_LISTENING};
    crash_log r;
    crash_record(&m,11,RESET_FAULT,0x42);
    assert(!crash_diagnostic(&m,3000,&r));
    m.s=S_ABOUT; m.touch=1; m.touch_at=100;
    assert(!crash_diagnostic(&m,1599,&r) && crash_diagnostic(&m,1600,&r));
    assert(r.state==S_LISTENING && r.reason==RESET_FAULT && r.command==11 && r.code==0x42);
    printf("Energia: 49 pontos, 2 x %u B lógicos, dados %zu B, crash %zu B\n",
           NV_RECORD,sizeof v,sizeof r);
}
