#ifndef CEZ_RENDER_H
#define CEZ_RENDER_H
#include "../core/charm.h"
#include "../hal/hal.h"
#define STRIP_ROWS 4
typedef struct {
    uint16_t pixels[UI_W*STRIP_ROWS];
#if LCD_SWAP_XY
    uint16_t rotated[UI_W*STRIP_ROWS];
#endif
    int valid, screen, frame, shift, pressed;
    uint8_t battery, brightness, volume, dnd;
    uint16_t level, bw, bh;
    const uint8_t *bmp;
    uint32_t update, ramp;
} render_opt;
/* Zero inicial. Invalidar valid quando o conteúdo de um bitmap mudar in-place. */
int render_update(render_opt *,const charm_hal *,const charm *,uint32_t now,int intro);
#endif
