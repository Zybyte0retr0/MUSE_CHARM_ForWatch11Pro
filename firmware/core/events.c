#include "events.h"
#include <string.h>

void charm_voice_apply(charm *m,charm_voice_state s,uint32_t now) {
    switch(s) {
    case MUSE_OFF: charm_step(m,EV_DISCONNECT,now,0); break;
    case MUSE_VOICE_IDLE: charm_step(m,m->connected?EV_MUSE:EV_CONNECT,now,MUSE_IDLE); break;
    case MUSE_LISTEN: charm_step(m,EV_PRESS,now,0); break;
    case MUSE_THINK: charm_step(m,EV_MUSE,now,MUSE_THINKING); break;
    case MUSE_SPEAK: charm_step(m,EV_MUSE,now,MUSE_RESPONDING); break;
    case MUSE_FAILED: charm_step(m,EV_MUSE,now,MUSE_ERROR); break;
    }
}

njy_status charm_notification(charm *m,const uint8_t *data,size_t len,uint32_t now) {
    if (!m || !m->connected || m->dnd || m->critical || m->s==S_REBOOT) return NJY_STATE;
    njy_frame f;
    njy_status rc=njy_decode(data,len,&f);
    if (rc) return rc;
    if (f.cmd!=11 || f.ctrl!=2) return NJY_UNSUPPORTED;
    njy_bytes title,body;
    rc=njy_alert_fields(f.payload,&title,&body);
    if (rc) return rc;
    m->alert=(charm_alert){.title="",.body=""};
    memcpy(m->alert.title,title.data,title.size);
    memcpy(m->alert.body,body.data,body.size);
    m->last_alert++;
    charm_step(m,EV_NOTIFY,now,0);
    return NJY_OK;
}
