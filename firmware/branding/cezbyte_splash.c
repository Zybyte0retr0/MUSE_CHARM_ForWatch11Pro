#include "cezbyte_splash.h"
#ifdef CHARM_TEST_ASSETS
#define CEZBYTE_W 2
#define CEZBYTE_H 1
static const uint8_t cezbyte_pixels[] = {0xAB,0xCD,0x12,0x34};
#else
#include "cezbyte_pixels.h"
#endif /* privado, 336 x 189, RGB565 com byte alto primeiro */

_Static_assert(sizeof cezbyte_pixels == (uint32_t)CEZBYTE_W * CEZBYTE_H * 2u,
               "Dimensoes incompativeis com os bytes RGB565");

void cezbyte_splash_band(uint16_t *band, int w, int h, int y0, int rows)
{
    /* Sem quadro intermediário. Reduz apenas se não couber no painel. */
    int width = w < CEZBYTE_W ? w : CEZBYTE_W;
    if (width * CEZBYTE_H > h * CEZBYTE_W) width = h * CEZBYTE_W / CEZBYTE_H;
    int height = width * CEZBYTE_H / CEZBYTE_W;
    int left = (w - width) / 2, top = (h - height) / 2;
    for (int y = y0; y < y0 + rows; ++y, band += w) {
        for (int x = 0; x < w; ++x) band[x] = 0xffff;
        if (y < top || y >= top + height) continue;
        int row = (y - top) * CEZBYTE_H / height;
        const uint8_t *p = cezbyte_pixels + row * CEZBYTE_W * 2;
        for (int x = 0; x < width; ++x) {
            int i = 2 * (x * CEZBYTE_W / width);
            band[left + x] = (uint16_t)((uint16_t)p[i] << 8 | p[i + 1]);
        }
    }
}
