#ifndef CEZBYTE_SPLASH_H
#define CEZBYTE_SPLASH_H
#include <stdint.h>

#define CEZBYTE_INTRO_MS 1400u
/* Mesma convenção de charm_render. O chamador fornece w * rows pixels. */
void cezbyte_splash_band(uint16_t *band, int w, int h, int y0, int rows);
#endif
