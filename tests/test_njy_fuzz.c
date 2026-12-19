#include "njy_proto.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t seed=0x11cf;
static uint8_t byte(void) {
    seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
    return (uint8_t)seed;
}
static unsigned received, sent;
static njy_link link;
static void done(void *ctx,const uint8_t *b,size_t n) {
    (void)ctx;
    njy_frame f;
    assert(n<=NJY_LIMIT && njy_decode(b,n,&f)==NJY_OK);
    received++;
    (void)njy_dispatch(&link,b,n);
}
static int send(void *ctx,const uint8_t *b,size_t n) {
    (void)ctx;
    njy_frame f;
    assert(!njy_decode(b,n,&f) && f.cmd==133 && f.payload.data[0]==2);
    assert(f.payload.data[1]==sent%256);
    sent++;
    return 0;
}
static void rx(void *ctx,njy_event e,uint32_t v,njy_bytes a,njy_bytes b) {
    (void)ctx;(void)e;(void)v;(void)a;(void)b;
}
static void test_unicode(void) {
    const uint8_t text[]="Ação ☀🙂";
    uint8_t le[64],out[64];
    size_t len,n;
    assert(!njy_utf8_to_le((njy_bytes){text,sizeof text-1},le,sizeof le,&len));
    assert(!njy_le_to_utf8((njy_bytes){le,len},out,sizeof out,&n));
    assert(n==sizeof text-1 && !memcmp(out,text,n));
    for (size_t i=0;i<n;i++) {
        size_t k,t;
        assert(njy_le_to_utf8((njy_bytes){le,len},out,i,&k)==NJY_FULL);
        assert(njy_utf8_prefix((njy_bytes){text,n},i,&t)==NJY_FULL && t==k);
        assert(k<=i && !memcmp(out,text,k));
    }
    assert(njy_utf8_to_le((njy_bytes){text,sizeof text-1},le,len-1,&n)==NJY_FULL && n==len-4);
    assert(njy_le_to_utf8((njy_bytes){le,len-2},out,sizeof out,&n)==NJY_FRAME);
    assert(njy_utf8_prefix((njy_bytes){(const uint8_t*)"\xed\xa0\x80",3},3,&n)==NJY_FRAME);
}
int main(void) {
    static njy_stream s;
    static njy_opus_ring q;
    uint8_t p[255],frame[NJY_LIMIT],out[1024];
    uint32_t t=UINT32_MAX-200;
    link.connected=1; link.config.receive=rx;
    test_unicode();
    for (unsigned round=0;round<20000;round++) {
        size_t n=round%256u,k,count;
        for (size_t i=0;i<sizeof p;i++) p[i]=byte();
        p[n/2]=0xbc;
        (void)njy_utf8_to_le((njy_bytes){p,n},out,sizeof out,&k);
        (void)njy_le_to_utf8((njy_bytes){p,n},out,sizeof out,&k);
        for (unsigned i=0;i<30;i++) (void)njy_feed(&s,byte(),t++,done,NULL);
        t+=NJY_FRAME_MS; njy_expire(&s,t);
        uint8_t cmd=round%3==0?11:133;
        if (round%4==1) p[0]=3;
        assert(!njy_encode((njy_frame){cmd,2,{p,n}},frame,sizeof frame,&k));
        count=received;
        size_t stop=(size_t)byte()%(k-1)+1;
        for (size_t i=0;i<stop;i++) (void)njy_feed(&s,frame[i],t++,done,NULL);
        assert(njy_expire(&s,t+NJY_FRAME_MS) && received==count);
        t+=NJY_FRAME_MS;
        for (int bad=1;bad>=0;--bad) {
            if (bad) frame[k-1]^=1;
            for (size_t i=0;i<k;) {
                size_t end=i+1u+byte()%23u;
                for (;i<k && i<end;i++) {
                    njy_status rc=njy_feed(&s,frame[i],t,done,NULL);
                    assert(rc==((bad && i+1==k)?NJY_CHECKSUM:NJY_OK));
                }
                t++;
            }
            if (bad) frame[k-1]^=1;
            assert(received==count+(bad?0u:1u));
        }
    }
    link.recording=1; link.config.write=send;
    for (unsigned i=0;i<1024;i++) {
        assert(!njy_opus_push(&q,(uint8_t)i,(njy_bytes){p,253}));
        if (q.count==NJY_OPUS_SLOTS) {
            assert(njy_opus_push(&q,0,(njy_bytes){p,1})==NJY_FULL);
            assert(!njy_opus_drain_one(&q,&link,3));
        }
    }
    while(q.count) assert(!njy_opus_drain_one(&q,&link,3));
    assert(sent==1024);
    printf("NJY: 20000 fluxos, 1024 pacotes Opus sintéticos, fila %zu B\n",sizeof q);
}
