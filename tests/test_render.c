#include "../firmware/port/render_opt.h"
#include "../firmware/branding/cezbyte_splash.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint16_t panel[UI_H][UI_W],ref[UI_H][UI_W];
static render_opt r;
static unsigned total;
static int fail;
static int submit(void *ctx,int x,int y,int w,int h,const uint16_t *p) {
    (void)ctx;
    if(fail) return -1;
    x-=LCD_OFFSET_X; y-=LCD_OFFSET_Y;
    assert(x>=0 && y>=0 && x+w<=LCD_WIDTH && y+h<=LCD_HEIGHT);
    total+=(unsigned)(w*h);
    for(int i=0;i<h;i++) for(int j=0;j<w;j++) {
#if LCD_SWAP_XY
        panel[LCD_WIDTH-1-x-j][y+i]=*p++;
#else
        panel[y+i][x+j]=*p++;
#endif
    }
    return 0;
}
static const charm_hal hal={.flush=submit};
static unsigned paint(charm *m,uint32_t t,int intro) {
    total=0;
    assert(!render_update(&r,&hal,m,t,intro));
    if (intro) cezbyte_splash_band(*ref,UI_W,UI_H,0,UI_H);
    else charm_render(m,t,*ref,UI_W,UI_H,0,UI_H);
    assert(!memcmp(panel,ref,sizeof ref));
    return total;
}
static void save(const char *path) {
    FILE *f=fopen(path,"wb"); assert(f);
    fprintf(f,"P6\n%d %d\n255\n",UI_W,UI_H);
    for(int y=0;y<UI_H;y++) for(int x=0;x<UI_W;x++){
        int c=panel[y][x]; fputc((c>>11)*255/31,f);
        fputc(((c>>5)&63)*255/63,f); fputc((c&31)*255/31,f);
    }
    fclose(f);
}
int main(void) {
    charm m; charm_init(&m);
    unsigned full=paint(&m,0,1); save("build/intro.ppm");
    assert(!paint(&m,1000,1));
    charm_step(&m,EV_CONNECT,1400,0);
    assert(paint(&m,1400,0)==full); save("build/idle.ppm");
    unsigned avatar=paint(&m,1600,0); assert(avatar<full && !paint(&m,1601,0));
    paint(&m,6410,0);
    m.s=S_SETTINGS; paint(&m,7000,0); m.battery=73;
    unsigned battery=paint(&m,7010,0); assert(battery<full/5);
    m.volume=0; paint(&m,7100,0); m.dnd=1; paint(&m,7200,0);
    m.s=S_WA_CONFIRM; paint(&m,8000,0); m.touch=1; m.touch_y=80;
    unsigned send=paint(&m,8010,0); assert(send<full/3);
    fail=1; m.s=S_SLEEPING; assert(render_update(&r,&hal,&m,9000,0));
    fail=0; assert(paint(&m,9005,0)==full);
    printf("Rotação %d, buffer %zu B, contexto %zu B. Pixels total %u, avatar %u, bateria %u, enviar %u\n",
           LCD_SWAP_XY,sizeof r.pixels* (1u+LCD_SWAP_XY),sizeof r,full,avatar,battery,send);
}
