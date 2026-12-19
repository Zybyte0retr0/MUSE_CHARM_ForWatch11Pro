#include "render_opt.h"
#include "../branding/cezbyte_splash.h"
#include <string.h>
typedef struct { int x,y,w,h; } rect;

static rect damage(const render_opt *r,const charm *m,int screen,int frame,int shift,
                   int pressed,uint32_t update) {
    rect full={0,0,UI_W,UI_H}, empty={0,0,0,0};
    if (!r->valid || r->screen!=screen) return full;
    if (screen<0) return empty;
    if (m->s==S_SETTINGS) {
        unsigned changed=(unsigned)(m->battery!=r->battery)+(unsigned)(m->brightness!=r->brightness)
                       +(unsigned)(m->volume!=r->volume)+(unsigned)(m->dnd!=r->dnd);
        if (changed!=1) return changed?full:empty;
        int row=m->battery!=r->battery?0:m->brightness!=r->brightness?1:m->volume!=r->volume?2:3;
        int x=UI_W/2, y=row*77*UI_H/480;
        return (rect){x,y,UI_W-x,84*UI_H/480+1};
    }
    if (m->s==S_WA_CONFIRM || m->s==S_WA_QR) {
        if (m->bmp!=r->bmp || m->bmp_w!=r->bw || m->bmp_h!=r->bh) return full;
        if (m->s==S_WA_CONFIRM && r->pressed!=pressed)
            return (rect){0,UI_H*3/4,UI_W,UI_H-UI_H*3/4};
        return empty;
    }
    if (m->s==S_WA || m->s==S_SLEEPING || m->s>=S_ABOUT) return empty;
    if (m->s==S_MAKING) return update!=r->update?full:empty;
    if (m->s==S_NOTIFICATION && r->update!=update) return full;
    if (r->frame==frame && r->shift==shift) return empty;
    int side=UI_W<UI_H?UI_W:UI_H;
    int small=m->s==S_NOTIFICATION && m->alert.body[0];
    int w=small?side/3:side*360/410,h=w*112/90;
    int x=UI_W/2-w/2-2,y=(small?UI_H/4:UI_H*47/100)-h/2;
    if (y<0) {h+=y;y=0;}
    if (h>UI_H-y) h=UI_H-y;
    return (rect){x,y,w+4,h};
}

static void dim(render_opt *r,const charm_hal *hal,const charm *m,uint32_t now) {
    static const uint16_t gamma[]={0,30,136,333,626,1023};
    uint16_t target=gamma[m->s==S_SLEEPING?0:m->critical?1:m->brightness<=5?m->brightness:5];
    if (!hal->brightness || target==r->level || now-r->ramp<10) return;
    int delta=target-r->level;
    r->level=(uint16_t)(r->level+(delta>48?48:delta< -48?-48:delta));
    r->ramp=now;
    hal->brightness(hal->ctx,r->level);
}

static int transfer(render_opt *r,const charm_hal *hal,rect d,int y,int n) {
#if LCD_SWAP_XY
    for (int i=0;i<n;i++) for (int j=0;j<d.w;j++)
        r->rotated[j*n+n-1-i]=r->pixels[i*UI_W+d.x+j];
    return hal->flush(hal->ctx,LCD_OFFSET_X+LCD_WIDTH-y-n,LCD_OFFSET_Y+d.x,
                      n,d.w,r->rotated);
#else
    if (d.x || d.w!=UI_W)
        for (int i=0;i<n;i++) memmove(r->pixels+i*d.w,r->pixels+i*UI_W+d.x,
                                      (size_t)d.w*sizeof(uint16_t));
    return hal->flush(hal->ctx,LCD_OFFSET_X+d.x,LCD_OFFSET_Y+y,d.w,n,r->pixels);
#endif
}

int render_update(render_opt *r,const charm_hal *hal,const charm *m,uint32_t now,int intro) {
    if (!r || !hal || !hal->flush || !m) return -1;
    dim(r,hal,m,now);
    int screen=intro?-1:(int)m->s;
    int frame=charm_frame(m,now),shift=charm_shift(m,now);
    int pressed=m->touch==1 && m->touch_y>=75;
    uint32_t update=m->s==S_MAKING?now/50:m->last_alert;
    rect d=damage(r,m,screen,frame,shift,pressed,update);
    for (int y=d.y;y<d.y+d.h;y+=STRIP_ROWS) {
        int n=d.y+d.h-y;
        if (n>STRIP_ROWS) n=STRIP_ROWS;
        if (intro) cezbyte_splash_band(r->pixels,UI_W,UI_H,y,n);
        else charm_render(m,now,r->pixels,UI_W,UI_H,y,n);
        if (transfer(r,hal,d,y,n)) { r->valid=0; return -1; }
    }
    r->screen=screen; r->valid=1; r->frame=frame; r->shift=shift; r->pressed=pressed;
    r->update=update; r->battery=m->battery; r->brightness=m->brightness;
    r->volume=m->volume; r->dnd=m->dnd;
    r->bmp=m->bmp; r->bw=m->bmp_w; r->bh=m->bmp_h;
    return 0;
}
