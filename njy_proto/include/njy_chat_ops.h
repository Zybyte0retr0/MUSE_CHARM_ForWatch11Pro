#ifndef NJY_CHAT_OPS_H
#define NJY_CHAT_OPS_H
#include "njy_proto.h"
/* Eventos internos sem equivalência numérica com o protocolo do app. */
typedef enum {
  CHAT_OFF,
  CHAT_WAIT_QR,
  CHAT_WAIT_LINK,
  CHAT_LIST,
  CHAT_OPEN,
  CHAT_RECORD,
  CHAT_TRANSCRIBE,
  CHAT_PREVIEW,
  CHAT_SENDING,
  CHAT_ACCEPTED,
  CHAT_DELIVERED,
  CHAT_UNKNOWN,
  CHAT_ERROR
} chat_state;
typedef enum {
  LINK_REQUEST,
  QR_RECEIVED,
  CONNECTED,
  LIST_RECEIVED,
  SELECT_CHAT,
  MESSAGE_RECEIVED,
  RECORD_AUDIO,
  TRANSCRIBE,
  PREPARE_AUDIO,
  PREPARE_TEXT,
  CANCEL,
  CONFIRM_SEND,
  ACCEPTED,
  DELIVERED,
  FAILURE,
  LOST,
  CLOSE
} chat_action;
typedef struct {
  /* draft e destinatário pertencem ao adaptador. Somente CONFIRM_SEND autoriza
   * transmissão. */
  njy_status (*handle)(void *, chat_action, njy_bytes);
  void *user;
  chat_state state;
} njy_chat;
njy_status chat_step(njy_chat *, chat_action, njy_bytes);
#endif
