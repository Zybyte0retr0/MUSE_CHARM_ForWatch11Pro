#include "njy_chat_ops.h"
njy_status chat_step(njy_chat *c, chat_action a, njy_bytes data) {
  if (!c || (!data.data && data.size))
    return NJY_FRAME;
  chat_state prev = c->state, next = prev;
  switch (a) {
  case LINK_REQUEST:
    if (prev != CHAT_OFF && prev != CHAT_UNKNOWN && prev != CHAT_ERROR)
      return NJY_STATE;
    next = CHAT_WAIT_QR;
    break;
  case QR_RECEIVED:
    if (prev != CHAT_WAIT_QR || !data.size)
      return NJY_STATE;
    next = CHAT_WAIT_LINK;
    break;
  case CONNECTED:
    if (prev != CHAT_WAIT_LINK && prev != CHAT_WAIT_QR)
      return NJY_STATE;
    next = CHAT_LIST;
    break;
  case LIST_RECEIVED:
    if (prev != CHAT_LIST)
      return NJY_STATE;
    break;
  case SELECT_CHAT:
    if (prev != CHAT_LIST || !data.size)
      return NJY_STATE;
    next = CHAT_OPEN;
    break;
  case MESSAGE_RECEIVED:
    if (prev != CHAT_OPEN || !data.size)
      return NJY_STATE;
    break;
  case RECORD_AUDIO:
  case TRANSCRIBE:
    if (prev != CHAT_OPEN && prev != CHAT_DELIVERED)
      return NJY_STATE;
    next = a == TRANSCRIBE ? CHAT_TRANSCRIBE : CHAT_RECORD;
    break;
  case PREPARE_TEXT:
  case PREPARE_AUDIO:
    if (!data.size ||
        prev != (a == PREPARE_TEXT ? CHAT_TRANSCRIBE : CHAT_RECORD))
      return NJY_STATE;
    next = CHAT_PREVIEW;
    break;
  case CANCEL:
    if (prev != CHAT_PREVIEW && prev != CHAT_TRANSCRIBE && prev != CHAT_RECORD)
      return NJY_STATE;
    next = CHAT_OPEN;
    break;
  case CONFIRM_SEND:
    if (prev != CHAT_PREVIEW || data.size)
      return NJY_STATE;
    next = CHAT_SENDING;
    break;
  case ACCEPTED:
    if (prev != CHAT_SENDING)
      return NJY_STATE;
    next = CHAT_ACCEPTED;
    break;
  case DELIVERED:
    if (prev != CHAT_ACCEPTED && prev != CHAT_SENDING)
      return NJY_STATE;
    next = CHAT_DELIVERED;
    break;
  case LOST:
    next =
        (prev == CHAT_UNKNOWN || prev == CHAT_SENDING || prev == CHAT_ACCEPTED)
            ? CHAT_UNKNOWN
            : CHAT_OFF;
    break;
  case CLOSE:
    next = CHAT_OFF;
    break;
  case FAILURE:
    next = CHAT_ERROR;
    break;
  default:
    return NJY_UNSUPPORTED;
  }
  if (!c->handle)
    return NJY_UNIMPLEMENTED;
  c->state = next;
  njy_status status = c->handle(c->user, a, data);
  if (status != NJY_OK)
    c->state = a == CONFIRM_SEND ? CHAT_UNKNOWN : CHAT_ERROR;
  return status;
}

#include <string.h>
static njy_status dispatch(void *ctx,chat_action a,njy_bytes b) {
  chat_adapter *d=ctx;
  const njy_chat_ops *o=d->ops;
  if (!o) return NJY_UNIMPLEMENTED;
  njy_status rc=NJY_OK;
  switch (a) {
  case LINK_REQUEST:
    rc=o->request_qr?o->request_qr(d->user):NJY_UNIMPLEMENTED; break;
  case CONNECTED:
    rc=o->list_chats?o->list_chats(d->user):NJY_UNIMPLEMENTED; break;
  case PREPARE_AUDIO: case PREPARE_TEXT:
    if (b.size>sizeof d->draft) return NJY_FULL;
    memmove(d->draft,b.data,b.size);
    d->len=b.size;
    d->audio=a==PREPARE_AUDIO;
    break;
  case CONFIRM_SEND: {
    chat_send send=d->audio?o->send_audio:o->send_text;
    rc=(send && d->len)?send(d->user,(njy_bytes){d->draft,d->len}):NJY_UNIMPLEMENTED;
    break;
  }
  case ACCEPTED: case DELIVERED:
    if (o->on_delivery_status) o->on_delivery_status(d->user,d->machine.state);
    if (a!=DELIVERED) break;
    /* fall through */
  case CANCEL: case CLOSE:
    memset(d->draft,0,sizeof d->draft); d->len=0; break;
  case FAILURE:
    if (o->on_error) o->on_error(d->user,NJY_TRANSPORT);
    break;
  default: break;
  }
  if (rc && o->on_error) o->on_error(d->user,rc);
  return rc;
}
void chat_bind(chat_adapter *d,const njy_chat_ops *ops,void *user) {
  if (!d) return;
  memset(d,0,sizeof *d);
  d->ops=ops; d->user=user;
  d->machine.handle=dispatch; d->machine.user=d;
}
