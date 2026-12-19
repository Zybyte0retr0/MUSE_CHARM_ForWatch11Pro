#include "nv_store.h"
#include <string.h>

uint32_t nv_crc32(const uint8_t *p,size_t n) {
    uint32_t c=UINT32_MAX;
    while(n--) {
        c^=*p++;
        for (int k=0;k<8;k++) c=(c>>1)^((c&1u)?0xedb88320u:0u);
    }
    return ~c;
}
static void store32(uint8_t *p,uint32_t v) {
    for (unsigned i=0;i<4;i++) p[i]=(uint8_t)(v>>(8*i));
}
static uint32_t load32(const uint8_t *p) {
    return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static int valid(const uint8_t *p) {
    return p[8]>=1 && p[8]<=5 && p[9]<=5 && p[10]<=1 && p[12]<=1;
}
static int latest(const nv_store *dev,uint8_t *best) {
    uint8_t p[NV_RECORD];
    int index=2;
    if (!dev || !dev->read) return -1;
    for (unsigned i=0;i<2;i++) {
        if (dev->read(dev->ctx,i,p,sizeof p)) return -1;
        if (memcmp(p,"CZ01",4) || memcmp(p+20,"DONE",4) || !valid(p) ||
            load32(p+16)!=nv_crc32(p,16)) continue;
        if (index==2 || load32(p+4)-load32(best+4)<0x80000000u) {
            memcpy(best,p,NV_RECORD); index=(int)i;
        }
    }
    return index;
}
int nv_load(const nv_store *dev,nv_settings *s) {
    uint8_t p[NV_RECORD];
    int i=latest(dev,p);
    if (!s || i<0) return -1;
    if (i==2) return 1;
    *s=(nv_settings){p[8],p[9],p[10],p[11],p[12]};
    return 0;
}
int nv_save(const nv_store *dev,const nv_settings *s) {
    if (!dev || !dev->erase || !dev->program || !s) return -1;
    uint8_t old[NV_RECORD],p[NV_RECORD]={'C','Z','0','1'};
    p[8]=s->brightness;p[9]=s->volume;p[10]=s->dnd;p[11]=s->calibration;p[12]=s->language;
    if (!valid(p)) return -1;
    int i=latest(dev,old);
    if (i<0) return -1;
    if (i<2 && !memcmp(old+8,p+8,5)) return 0;
    store32(p+4,i==2?1u:load32(old+4)+1u);
    store32(p+16,nv_crc32(p,16));
    memcpy(p+20,"DONE",4);
    unsigned dst=i==0?1u:0u;
    if (dev->erase(dev->ctx,dst) || dev->program(dev->ctx,dst,0,p,20) ||
        dev->read(dev->ctx,dst,old,NV_RECORD) || memcmp(p,old,20) ||
        dev->program(dev->ctx,dst,20,p+20,4) ||
        dev->read(dev->ctx,dst,old,NV_RECORD) || memcmp(p,old,NV_RECORD)) return -1;
    return 0;
}
