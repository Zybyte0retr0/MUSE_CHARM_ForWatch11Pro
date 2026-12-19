#include "njy_proto.h"
#include <string.h>

/* Um escalar por iteração. Rejeita NUL, overlong e substitutos isolados. */
static size_t read8(const uint8_t *p, size_t n, uint32_t *cp) {
    uint8_t c=p[0];
    if (!c || c>=245 || (c>=128 && c<194)) return 0;
    size_t k=c<128?1u:c<224?2u:c<240?3u:4u;
    if (k>n) return 0;
    uint32_t x=k==1?c:(uint32_t)c & (127u >> k);
    for (size_t i=1;i<k;i++) {
        if ((p[i]&192)!=128) return 0;
        x=(x<<6)|(p[i]&63u);
    }
    if ((k==3 && x<2048) || (k==4 && x<65536) ||
        (x>=0xd800 && x<=0xdfff) || x>0x10ffff) return 0;
    *cp=x;
    return k;
}
static uint32_t word(const uint8_t *p) { return p[0]+256u*p[1]; }
static size_t read16(const uint8_t *p, size_t n, uint32_t *cp) {
    if (n<2) return 0;
    uint32_t a=word(p);
    if (!a || (a>=0xdc00 && a<=0xdfff)) return 0;
    if (a<0xd800 || a>0xdbff) { *cp=a; return 2; }
    if (n<4 || word(p+2)<0xdc00 || word(p+2)>0xdfff) return 0;
    *cp=65536u+((a-0xd800)<<10)+word(p+2)-0xdc00;
    return 4;
}
static void put16(uint8_t *p,uint32_t x) {
    p[0]=(uint8_t)x; p[1]=(uint8_t)(x>>8);
}
static size_t emit(uint32_t x,uint8_t *p,int le) {
    if (le) {
        if (x<65536) { put16(p,x); return 2; }
        x-=65536;
        put16(p,0xd800+(x>>10)); put16(p+2,0xdc00+(x&1023)); return 4;
    }
    if (x<128) { p[0]=(uint8_t)x; return 1; }
    size_t k=x<2048?2u:x<65536?3u:4u;
    for (size_t i=k-1;i;i--) { p[i]=(uint8_t)(128|(x&63)); x>>=6; }
    p[0]=(uint8_t)((k==2?192u:k==3?224u:240u)|x);
    return k;
}
static njy_status convert(njy_bytes b,uint8_t *out,size_t cap,size_t *written,int mode) {
    if (!written) return NJY_FRAME;
    *written=0;
    if ((!b.data && b.size) || (!out && cap && mode!=0)) return NJY_FRAME;
    size_t used=0;
    int full=0;
    while (b.size) {
        uint32_t x;
        uint8_t tmp[4];
        size_t n=mode==2?read16(b.data,b.size,&x):read8(b.data,b.size,&x);
        if (!n) return NJY_FRAME;
        size_t k=emit(x,tmp,mode==1);
        if (k>cap-used) full=1;
        if (!full) {
            if (out) memcpy(out+used,tmp,k);
            used+=k;
        }
        b.data+=n; b.size-=n;
    }
    *written=used;
    return full?NJY_FULL:NJY_OK;
}
njy_status njy_utf8_to_le(njy_bytes b,uint8_t *o,size_t n,size_t *w) { return convert(b,o,n,w,1); }
njy_status njy_le_to_utf8(njy_bytes b,uint8_t *o,size_t n,size_t *w) { return convert(b,o,n,w,2); }
njy_status njy_utf8_prefix(njy_bytes b,size_t n,size_t *w) { return convert(b,NULL,n,w,0); }
njy_status njy_alert_payload(uint8_t kind,njy_bytes title,njy_bytes body,
                             uint8_t *out,size_t cap,size_t *written) {
    size_t a,b;
    if (!written) return NJY_FRAME;
    *written=0;
    if (!out || njy_utf8_prefix(title,98,&a)==NJY_FRAME ||
        njy_utf8_prefix(body,100,&b)==NJY_FRAME || !b) return NJY_FRAME;
    if (cap<5+a+b) return NJY_FULL;
    out[0]=kind; out[1]=(uint8_t)a; out[2]=(uint8_t)b;
    if (a) memcpy(out+3,title.data,a);
    out[3+a]=':'; out[4+a]=' ';
    memcpy(out+5+a,body.data,b); *written=5+a+b;
    return NJY_OK;
}
