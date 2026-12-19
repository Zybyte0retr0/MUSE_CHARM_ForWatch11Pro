#ifndef CEZ_HAL_H
#define CEZ_HAL_H
#include "board_config.h"
#include "../port/controls.h"
/* A tabela e seu contexto pertencem à placa. flush consome RGB565 antes
 * de retornar. touch usa coordenadas físicas do painel, sem os offsets de RAM. */
typedef struct {
    void *ctx;
    uint32_t (*millis)(void *);
    int (*panel_init)(void *);
    int (*flush)(void *,int x,int y,int width,int height,const uint16_t *);
    void (*brightness)(void *,uint16_t level);
    int (*touch)(void *,int *x,int *y);
    int (*quadrature)(void *);
    int (*key_down)(void *);
    uint8_t (*battery)(void *);
    void (*volume)(void *,uint8_t);
    void (*vibrate)(void *,uint16_t);
    watchdog supervisor;
} charm_hal;
#endif
