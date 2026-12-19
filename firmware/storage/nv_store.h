#ifndef CEZ_NV_STORE_H
#define CEZ_NV_STORE_H
#include <stdint.h>
#include <stddef.h>
#define NV_RECORD 24u
typedef struct { uint8_t brightness,volume,dnd,calibration,language; } nv_settings;
typedef struct {
    void *ctx;
    int (*read)(void *,unsigned slot,uint8_t *out,size_t count);
    int (*erase)(void *,unsigned slot);
    int (*program)(void *,unsigned slot,size_t offset,const uint8_t *,size_t);
} nv_store;
uint32_t nv_crc32(const uint8_t *,size_t);
/* 0 sucesso, 1 sem registro, -1 falha. O chamador fornece os padrões. */
int nv_load(const nv_store *,nv_settings *);
int nv_save(const nv_store *,const nv_settings *);
#endif
