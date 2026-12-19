#include "../firmware/core/sprite_row.h"
#include <stdio.h>
#include <assert.h>
int main(void) {
    FILE *f=fopen("build/expected.rgb565","rb");
    assert(f);
    for(int i=0;i<64;i++) for(int y=0;y<SPRITE_H;y++) {
        uint16_t row[SPRITE_W];
        sprite_row(i,y,row);
        for(int x=0;x<SPRITE_W;x++){
            int lo=fgetc(f), hi=fgetc(f);
            assert(lo>=0 && hi>=0 && row[x]==lo+256*hi);
        }
    }
    assert(fgetc(f)==EOF);
    fclose(f);
    puts("645120 pixels RGB565 idênticos");
}
