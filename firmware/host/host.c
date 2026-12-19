/* Somente no PC: roda tests/vectors.txt e desenha uma prévia em PPM. Não é binário do relógio. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../core/charm.h"
#include "../muse/muse.h"
#include "sbc.h"
#include "mgcommands.h"

#define W 410 /* resolução ainda é hipótese */
#define H 480
#define BAND 16

static int find(const char *name, const char *const *list, int n)
{
    for (int i = 0; i < n; i++)
        if (!strcmp(name, list[i])) return i;
    fprintf(stderr, "nome desconhecido: %s\n", name);
    return -1;
}

static int run_vectors(const char *path)
{
    static const char *const EV[] = { "connect", "disconnect", "retry", "tap", "press", "release",
                                      "cancel", "muse", "making", "notify", "tick",
                                      "wa", "wa_talk", "wa_rec", "wa_ready", "wa_send", "wa_sent", "wa_qr",
                                      "down", "up", "crown", "turn" };
    static const char *const ST[] = { "disconnected", "idle", "sleeping", "wake", "listening", "thinking",
                                      "making", "speaking", "done", "notification", "error",
                                      "wa", "wa_talk", "wa_rec", "wa_transcribing", "wa_confirm", "wa_sending", "wa_qr",
                                      "settings", "about", "low", "silent", "reboot" };
    FILE *f = fopen(path, "r");
    assert(f);
    char text[128], ev[20], st[20];
    charm m;
    charm_init(&m);
    int lines = 0, fails = 0, value;
    unsigned now;
    while (fgets(text, sizeof text, f)) {
        if (!strncmp(text, "case", 4)) { charm_init(&m); continue; }
        if (sscanf(text, "%19s %u %d %19s", ev, &now, &value, st) != 4) continue;
        int e = find(ev, EV, sizeof EV / sizeof *EV);
        assert(e >= 0);
        charm_step(&m, (charm_event)e, now, value);
        lines++;
        if (strcmp(st, "-") && (int)m.s != find(st, ST, sizeof ST / sizeof *ST)) { printf("FALHA linha: %s", text); fails++; }
    }
    fclose(f);
    printf("vetores: %d passos, %d falhas\n", lines, fails);
    return fails || !lines;
}

/* comandos como o app Muse os envia, e áudio codificado com a libsbc do SDK */
static void test_muse(void)
{
    charm m;
    charm_init(&m);
    charm_step(&m, EV_CONNECT, 0, 0);
    uint8_t cmd[2] = { mg_command_assistant_state, MUSE_THINKING };
    assert(charm_muse_control(&m, cmd, 2, 1) && m.s == S_THINKING);
    cmd[1] = MUSE_RESPONDING;
    assert(charm_muse_control(&m, cmd, 2, 2) && m.s == S_SPEAKING);
    cmd[1] = 99;
    charm_muse_control(&m, cmd, 2, 3);
    assert(m.s == S_SPEAKING);
    assert(!charm_muse_control(&m, cmd, 1, 4));

    int16_t pcm[CHARM_SBC_SAMPLES], back[CHARM_SBC_SAMPLES];
    uint8_t enc[CHARM_SBC_FRAME];
    sbc_t dec;
    struct sbc_frame info;
    sbc_reset(&dec);
    long energy = 0;
    for (int f = 0; f < 4; f++) {
        for (int i = 0; i < CHARM_SBC_SAMPLES; i++) pcm[i] = (i / 8) % 2 ? 8000 : -8000;
        assert(charm_muse_encode(pcm, enc) == 0 && enc[0] == 0x9C);
        assert(sbc_decode(&dec, enc, sizeof enc, &info, back, 1, 0, 0) == 0);
        assert(sbc_get_frame_size(&info) == CHARM_SBC_FRAME);
    }
    for (int i = 0; i < CHARM_SBC_SAMPLES; i++) energy += back[i] < 0 ? -back[i] : back[i];
    assert(energy / CHARM_SBC_SAMPLES > 3000);
    printf("muse (SDK oficial): comandos e audio SBC ok\n");
}

static void test_frames(void)
{
    charm m = { .s = S_DONE };
    assert(charm_frame(&m, 0) == 32 && charm_frame(&m, 1199) == 39 && charm_frame(&m, 9000) == 39);
    m.s = S_SLEEPING;
    for (uint32_t t = 0; t < 8000; t += 500) assert(charm_frame(&m, t) < 62); /* nunca mostra "sem conexão" */
    m.s = S_DISCONNECTED;
    assert(charm_frame(&m, 3500) == 63);
}

static void test_settings(void)
{
    charm m;
    charm_init(&m);
    charm_step(&m, EV_TURN, 0, -1);
    for (int i = 0; i < 9; i++) {
        charm_step(&m, EV_DOWN, 1, 90025); charm_step(&m, EV_UP, 2, 0); /* brilho + */
        charm_step(&m, EV_DOWN, 3, 55040); charm_step(&m, EV_UP, 4, 0); /* volume - */
    }
    assert(m.brightness == 5 && m.volume == 0 && !m.dnd && m.s == S_SETTINGS);
}

static void preview(const char *path)
{
    static const charm_state S[] = { S_IDLE, S_LISTENING, S_ERROR, S_NOTIFICATION, S_SETTINGS, S_ABOUT };
    static uint16_t screen[6][W * H];
    static uint16_t band[W * BAND];
    for (int i = 0; i < 6; i++) {
        charm m = { .s = S[i], .connected = 1, .battery = 81, .brightness = 4, .volume = 3, .dnd = 1 };
        for (int y = 0; y < H; y += BAND) { /* mesma divisão em faixas que o relógio usaria */
            int rows = H - y < BAND ? H - y : BAND;
            charm_render(&m, 3200, band, W, H, y, rows);
            memcpy(screen[i] + y * W, band, (size_t)rows * W * 2);
        }
    }
    FILE *f = fopen(path, "wb");
    assert(f);
    fprintf(f, "P6\n%d %d\n255\n", W * 6 + 50, H);
    for (int y = 0; y < H; y++)
        for (int i = 0; i < 6; i++) {
            for (int x = 0; x < W; x++) {
                uint16_t c = screen[i][y * W + x];
                unsigned char px[3] = { (unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3) };
                fwrite(px, 1, 3, f);
            }
            if (i < 5)
                for (int k = 0; k < 10; k++) fwrite("\x40\x40\x40", 1, 3, f);
        }
    fclose(f);
}

int main(int argc, char **argv)
{
    int bad = run_vectors(argc > 1 ? argv[1] : "../../tests/vectors.txt");
    test_muse();
    test_frames();
    test_settings();
    preview(argc > 2 ? argv[2] : "preview.ppm");
    return bad;
}
