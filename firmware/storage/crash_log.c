#include "crash_log.h"
#include "nv_store.h"
#include <stddef.h>

#if defined(__GNUC__)
__attribute__((section(".noinit")))
#endif
static crash_log retained;
static uint32_t checksum(const crash_log *r) {
    return nv_crc32((const uint8_t *)r,offsetof(crash_log,crc));
}
void crash_record(const charm *m,uint8_t command,reset_reason reason,uint32_t code) {
    crash_log r={code,(uint8_t)m->s,command,(uint8_t)reason,1,0};
    r.crc=checksum(&r);
    retained=r;
}
int crash_diagnostic(const charm *m,uint32_t now,crash_log *out) {
    if (!out || m->s!=S_ABOUT || !m->touch || now-m->touch_at<1500 ||
        retained.version!=1 || retained.crc!=checksum(&retained)) return 0;
    *out=retained;
    return 1;
}
