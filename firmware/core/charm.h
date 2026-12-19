/* Núcleo do CEZBYTE CHARM: estados e desenho. C99, sem alocação, sem ponto flutuante.
 * Independe do chip. Espelha simulator/machine.js; os dois rodam tests/vectors.txt. */
#ifndef CHARM_H
#define CHARM_H
#include "../hal/board_config.h"
#include <stdint.h>

typedef enum { S_DISCONNECTED, S_IDLE, S_SLEEPING, S_WAKE, S_LISTENING, S_THINKING,
               S_MAKING, S_SPEAKING, S_DONE, S_NOTIFICATION, S_ERROR,
               S_WA, S_WA_TALK, S_WA_REC, S_WA_TRANSCRIBING, S_WA_CONFIRM, S_WA_SENDING, S_WA_QR,
               S_SETTINGS, S_ABOUT, S_LOW, S_SILENT, S_REBOOT /* o porte chama hal_reboot() ao ver S_REBOOT */ } charm_state;
typedef enum { EV_CONNECT, EV_DISCONNECT, EV_RETRY, EV_TAP, EV_PRESS, EV_RELEASE,
               EV_CANCEL, EV_MUSE, EV_MAKING, EV_NOTIFY, EV_TICK,
               EV_WA, EV_WA_TALK, EV_WA_REC, EV_WA_READY, EV_WA_SEND, EV_WA_SENT, EV_WA_QR,
               EV_DOWN, EV_UP, EV_CROWN, EV_TURN } /* EV_DOWN: value = x%*1000 + y%; botão lateral */ charm_event;
/* valores de assistant_state (protocols/mgcommands.h) */
enum { MUSE_IDLE = 0, MUSE_THINKING = 2, MUSE_RESPONDING = 3, MUSE_DONE = 4, MUSE_ERROR = 5 };
#define CHARM_MAX_RETRIES 6

typedef struct { char title[99], body[101]; } charm_alert;
typedef struct {
    charm_state s;
    uint32_t sleep_ms, last_alert;
    charm_alert alert;
    uint8_t critical, recording_audio;
    /* O chamador guarda o rascunho. Retorno zero indica tentativa aceita localmente. */
    int (*on_send)(void *ctx, int audio);
    void *send_ctx;
    uint32_t since;
    uint8_t connected, attempts, pending;
    uint8_t brightness; /* 1..5; o porte aplica na luz da tela */
    uint8_t volume;     /* 0..5; o porte aplica no som */
    uint8_t dnd;        /* 1 = Não perturbe: notificações são descartadas */
    uint8_t touch_x;
    uint8_t battery; /* 0..100 lido pelo porte; 255 = desconhecida */
    uint8_t touch, touch_y; /* touch: 0 solto, 1 encostou, 2 segurando */
    uint32_t touch_at;
    /* imagem 1 bit/pixel enviada pela ponte: QR do WhatsApp ou o texto transcrito */
    const uint8_t *bmp;
    uint16_t bmp_w, bmp_h;
} charm;

void charm_init(charm *m);
void charm_battery(charm *m, uint8_t percent, uint32_t now);
void charm_silence(charm *m, uint32_t now);
void charm_step(charm *m, charm_event ev, uint32_t now_ms, int value);
/* Uso: segurar a tela fala com o Muse; girar o botão abre o WhatsApp (única entrada) (cima TRANSCREVER, baixo GRAVAR,
 * segurar e soltar; na confirmação, tocar embaixo envia); apertar o botão volta ou cancela. Girar ao contrário (EV_TURN com value < 0) abre Configurações.
 * O porte precisa mandar EV_TICK pelo menos a cada 50 ms. */
/* Quadro da animação (0 a 63: 8 animações x 8) no instante dado. */
int charm_shift(const charm *m, uint32_t now_ms);
int charm_frame(const charm *m, uint32_t now_ms);
/* Desenha as linhas [y0, y0+rows) de uma tela w x h em RGB565. */
void charm_render(const charm *m, uint32_t now_ms, uint16_t *band, int w, int h, int y0, int rows);
#endif
