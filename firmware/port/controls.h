#ifndef CEZ_CONTROLS_H
#define CEZ_CONTROLS_H
#include <stdint.h>
typedef struct { uint8_t last, raw; int8_t sum; uint32_t changed, last_step; } crown;
typedef struct { uint8_t raw, stable; uint32_t since; } key;
int crown_step(crown *, int ab, uint32_t now);
int key_pressed(key *,int,uint32_t);
typedef struct {
    void *ctx;
    void (*feed)(void *);
    void (*quiesce)(void *);
    void (*reset)(void *);
    uint32_t since;
    uint8_t phase;
} watchdog;
void watchdog_step(watchdog *, int reboot, uint32_t now);
#endif
