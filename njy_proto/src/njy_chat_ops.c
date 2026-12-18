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
