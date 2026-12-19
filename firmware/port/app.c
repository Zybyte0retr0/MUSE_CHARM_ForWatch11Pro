/* Uma instância e uma tarefa. Produtores externos devem serializar eventos.
 * A HAL não conhece protocolo e a UI não toca em registradores. */
#include "app.h"
#include "../core/events.h"
#include "../branding/cezbyte_splash.h"
#include "../storage/crash_log.h"
#include <string.h>

static const charm_hal *hal;
static const nv_store *store;
static ble_link_mgr *link;
static charm_setup *setup;
static charm m;
static render_opt display;
static crown cr;
static key ky;
static watchdog dog;
static nv_settings settings;
static uint32_t start, tick, sample, dirty_since, buzz;
static int running, intro, touching, dirty, blocked;
static uint8_t last_cmd;

charm *cezware_state(void) { return &m; }
int cezware_bind(const charm_hal *h,const nv_store *n,ble_link_mgr *b,charm_setup *s) {
    if (!h || !h->millis || !h->flush || !h->panel_init || !b || (s && !s->ready)) return -1;
    hal=h; store=n; link=b; setup=s; running=0;
    return 0;
}
static int confirm(void *ctx,int audio) {
    ble_link_mgr *b=ctx;
    if (!b->authorized || b->state!=SUBSCRIBED || !b->chat || b->chat->audio!=audio)
        return -1;
    return (int)chat_step(&b->chat->machine,CONFIRM_SEND,(njy_bytes){NULL,0});
}
void cezware_start(void) {
    running=0;
    if (!hal || hal->panel_init(hal->ctx)) return;
    charm_init(&m);
    settings=(nv_settings){m.brightness,m.volume,m.dnd,0,0};
    if (store && !nv_load(store,&settings)) {
        m.brightness=settings.brightness; m.volume=settings.volume; m.dnd=settings.dnd;
    }
    if (hal->volume) hal->volume(hal->ctx,m.volume);
    dog=hal->supervisor;
    link->ui=&m; link->state=BLE_DISCONNECTED; link->authorized=0;
    link->failures=0; link->mtu=0;
    if (link->stream) memset(link->stream,0,sizeof *link->stream);
    if (link->mic) memset(link->mic,0,sizeof *link->mic);
    njy_opus_clear(link->opus);
    njy_disconnect(link->njy);
    m.on_send=confirm; m.send_ctx=link;
    int ab=hal->quadrature?hal->quadrature(hal->ctx):0;
    cr=(crown){.last=(uint8_t)(ab&3),.raw=(uint8_t)(ab&3)};
    ky=(key){.raw=0};
    memset(&display,0,sizeof display);
    last_cmd=0; dirty=0; buzz=0; touching=0; blocked=0;
    start=tick=sample=hal->millis(hal->ctx);
    m.since=start;
    intro=1; running=1;
}
static int capturing(void) {
    return m.s==S_LISTENING || m.s==S_WA_REC || m.s==S_WA_TALK;
}
int cezware_pcm(int16_t block[AUDIO_SAMPLES],int last) {
    if (!running || !link->mic || !capturing() || !link->authorized) return 0;
    return audio_process(link->mic,block,last);
}
static void received(void *unused,const uint8_t *data,size_t len) {
    (void)unused;
    last_cmd=data[1];
    if (last_cmd==11) (void)charm_notification(&m,data,len,hal->millis(hal->ctx));
    /* Apenas retorno de transcrição para a porta do dono. Sem ACK. */
    if (last_cmd==133 && data[2]!=1 && len>5 && data[4]==3 && link->njy)
        (void)njy_dispatch(link->njy,data,len);
}
void cezware_byte(uint8_t b) {
    if (running && link->authorized && link->stream && !m.critical && m.s!=S_REBOOT)
        (void)njy_feed(link->stream,b,hal->millis(hal->ctx),received,NULL);
}
static void remember(uint32_t now) {
    if (settings.brightness!=m.brightness || settings.volume!=m.volume || settings.dnd!=m.dnd) {
        if (hal->volume && settings.volume!=m.volume) hal->volume(hal->ctx,m.volume);
        settings.brightness=m.brightness; settings.volume=m.volume; settings.dnd=m.dnd;
        dirty=1; dirty_since=now;
    }
    if (store && dirty && !m.critical && (now-dirty_since>=2000 || m.s==S_REBOOT)) {
        if (!nv_save(store,&settings)) dirty=0;
        dirty_since=now;
    }
}
static void touch(uint32_t now) {
    if (!hal->touch || now-sample<20) return;
    sample=now;
    int x=0,y=0;
    int down=hal->touch(hal->ctx,&x,&y);
    if (down<0) {
        m.touch=0;
        if (capturing()) charm_step(&m,EV_CANCEL,now,0);
        blocked=1;
        return;
    }
    if (intro || blocked) { blocked=down; touching=0; return; }
    if (down && !touching && x>=0 && x<LCD_WIDTH && y>=0 && y<LCD_HEIGHT) {
        int u=LCD_SWAP_XY?y:x, v=LCD_SWAP_XY?LCD_WIDTH-1-x:y;
        charm_step(&m,EV_DOWN,now,(u*100/UI_W)*1000+v*100/UI_H);
    }
    if (!down && touching) {
        if (capturing() && link->mic && !link->mic->heard) charm_silence(&m,now);
        charm_step(&m,EV_UP,now,0);
    }
    touching=down;
}
void cezware_loop(void) {
    if (!running || dog.phase==2) return;
    uint32_t now=hal->millis(hal->ctx);
    if (intro && now-start>=CEZBYTE_INTRO_MS) intro=0;
    if (m.s!=S_REBOOT) {
        ble_poll(link,now);
        if (setup) charm_setup_poll(setup,now);
        int active=capturing();
        if (hal->quadrature) {
            int turn=crown_step(&cr,hal->quadrature(hal->ctx),now);
            if (turn && !intro) charm_step(&m,EV_TURN,now,turn);
        }
        if (hal->key_down && key_pressed(&ky,hal->key_down(hal->ctx),now) && !intro) {
            m.touch=0;
            charm_step(&m,EV_CROWN,now,0);
        }
        touch(now);
        if (now-tick>=50) {
            tick=now;
            if (hal->battery) charm_battery(&m,hal->battery(hal->ctx),now);
            if (setup && m.touch==1 && now-m.touch_at>=300 &&
                (m.s==S_IDLE || m.s==S_DISCONNECTED || m.s==S_WAKE) &&
                charm_setup_talk_consumed(setup,now)) m.touch=0;
            charm_step(&m,EV_TICK,now,0);
        }
        if (link->mic && !active && capturing()) audio_begin(link->mic);
        if (link->mic && active && !capturing()) link->mic->active=0;
        if (m.critical && link->opus && link->opus->count) njy_opus_clear(link->opus);
        if (!intro && m.s==S_NOTIFICATION && !m.dnd && buzz!=m.last_alert) {
            buzz=m.last_alert;
            if (hal->vibrate) hal->vibrate(hal->ctx,60);
        }
        remember(now);
        if (m.s==S_REBOOT) {
            crash_record(&m,last_cmd,RESET_MENU,dirty?1u:0u);
            ble_lost(link,now);
            if (setup) charm_setup_drop(setup);
        }
    }
    if (!render_update(&display,hal,&m,now,intro) || m.s==S_REBOOT)
        watchdog_step(&dog,m.s==S_REBOOT,now);
}
