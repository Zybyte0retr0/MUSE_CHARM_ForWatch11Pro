#include "controls.h"
/* Duas amostras separadas por 3 ms. Uma volta Gray completa por detente.
 * Transição impossível ou pausa longa desfaz a soma. Tempos para a bancada. */
int crown_step(crown *c,int ab,uint32_t now) {
    static const int8_t dir[16]={0,1,-1,0,-1,0,0,1,1,0,0,-1,0,-1,1,0};
    if (ab<0 || ab>3) { c->sum=0; return 0; }
    if (c->raw!=ab) { c->raw=(uint8_t)ab; c->changed=now; return 0; }
    if (c->last==ab || now-c->changed<3) return 0;
    int d=dir[(c->last<<2)|ab];
    if (!d || now-c->last_step>150) c->sum=0;
    c->last=(uint8_t)ab; c->last_step=now;
    c->sum=(int8_t)(c->sum+d);
    if (c->sum==4 || c->sum==-4) { c->sum=0; return d; }
    return 0;
}
int key_pressed(key *k, int down, uint32_t now)
{
    if (down != k->raw) { k->raw = (uint8_t)down; k->since = now; }
    if (now - k->since >= 20 && k->stable != k->raw) {
        k->stable = k->raw;
        return k->stable;
    }
    return 0;
}

void watchdog_step(watchdog *w,int reboot,uint32_t now) {
    if (w->phase==2) return;
    if (reboot && !w->phase) {
        w->phase=1; w->since=now;
        if (w->quiesce) w->quiesce(w->ctx);
    }
    if (w->phase && now-w->since>=1000) {
        w->phase=2;
        if (w->reset) w->reset(w->ctx);
    } else if (w->feed) w->feed(w->ctx);
}
