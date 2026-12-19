#ifndef CHARM_SPRITE_ROW_H
#define CHARM_SPRITE_ROW_H
#include <stdint.h>
#ifdef CHARM_TEST_ASSETS
/* Fixture de CI de tamanho real. Nenhum pixel do proprietário. */
#define SPRITE_W 90
#define SPRITE_H 112
static void sprite_row(int frame, int v, uint16_t *row)
{
    for (int i=0;i<SPRITE_W;i++) row[i]=(uint16_t)(1+frame+v+i);
}
#else
#include "sprites.h"
/* Controle de 7 bits, bit alto indica repetição de uma única cor. */
static void sprite_row(int frame, int v, uint16_t *row)
{
    int r=frame*SPRITE_H+v, x=0;
    uint32_t i=SPRITE_ROW[r], end=SPRITE_ROW[r+1];
    while (i<end && end<=sizeof SPRITE_DATA) {
        unsigned ctrl=SPRITE_DATA[i++];
        int n=(int)(ctrl&127u);
        if (!n || n>SPRITE_W-x || (end-i)/2u < (ctrl&128u ? 1u : (unsigned)n)) break;
        do {
            row[x++]=(uint16_t)(SPRITE_DATA[i] | (unsigned)SPRITE_DATA[i+1]<<8);
            if (!(ctrl&128u)) i+=2;
        } while (--n);
        if (ctrl&128u) i+=2;
    }
    while (x<SPRITE_W) row[x++]=0;
}
#endif
#endif
