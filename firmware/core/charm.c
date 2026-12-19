#include "charm.h"
#include "sprite_row.h" /* animações do dono */
#include "font.h"

#if defined(__GNUC__)
#define CHARM_NOINLINE __attribute__((noinline))
#else
#define CHARM_NOINLINE
#endif
void charm_init(charm *m) { *m = (charm){ .s = S_DISCONNECTED, .battery = 255, .sleep_ms = 30000, .brightness = 4, .volume = 3 }; }

static void go(charm *m, charm_state s, uint32_t now)
{
    if ((m->s == S_NOTIFICATION && s != S_NOTIFICATION) || s == S_DISCONNECTED ||
        s == S_REBOOT || s == S_LOW) {
        m->pending = 0;
        m->alert = (charm_alert){.title="",.body=""};
    }
    if (s == S_WA_CONFIRM || s == S_DISCONNECTED || s == S_LOW || s == S_REBOOT) m->touch = 0;
    if (s != S_WA_CONFIRM && s != S_WA_QR) {
        m->bmp = 0;
        m->bmp_w = m->bmp_h = 0;
    }
    m->s = s;
    m->since = now;
}

void charm_battery(charm *m, uint8_t percent, uint32_t now)
{
    m->battery = percent <= 100 ? percent : 255;
    if (m->s == S_REBOOT) return;
    if (percent <= 5 && !m->critical) {
        m->critical = 1;
        go(m, S_LOW, now);
    } else if (m->critical && percent >= 10 && percent <= 100) {
        m->critical = 0;
        go(m, m->connected ? S_IDLE : S_DISCONNECTED, now);
    }
}

void charm_silence(charm *m, uint32_t now)
{
    if (m->s == S_LISTENING || m->s == S_WA_REC || m->s == S_WA_TALK) {
        m->touch = 0;
        go(m, S_SILENT, now);
    }
}

void charm_step(charm *m, charm_event ev, uint32_t now, int value)
{
dispatch: /* Eventos físicos geram no máximo um evento lógico. Sem recursão. */
    if (m->critical) {
        if (ev == EV_CONNECT || ev == EV_DISCONNECT) m->connected = ev == EV_CONNECT;
        if (ev == EV_TICK && now - m->since >= 3000 && m->s == S_LOW) go(m, S_SLEEPING, now);
        if (ev == EV_CROWN || ev == EV_DOWN) go(m, S_LOW, now);
        return;
    }
    charm_state s = m->s;
    int wa = s >= S_WA_TALK && s <= S_WA_QR; /* fluxo do WhatsApp em andamento */
    int menu = s == S_SETTINGS || s == S_ABOUT;
    charm_state home = m->connected ? S_IDLE : S_DISCONNECTED;
    int busy = wa || menu || s == S_LISTENING || s == S_THINKING || s == S_MAKING || s == S_SPEAKING;
    /* Muse só na tela inicial: nada dele acontece dentro do WhatsApp */
    if (s == S_REBOOT) return;
    if (ev == EV_DOWN && (value < 0 || value/1000 > 100 || value%1000 > 100)) return;
    if (s >= S_WA && (ev == EV_MUSE || ev == EV_MAKING || ev == EV_PRESS)) return;

    switch (ev) {
    case EV_DOWN:
        m->touch = 1; m->touch_at = now;
        m->touch_x = (uint8_t)(value / 1000); m->touch_y = (uint8_t)(value % 1000);
        break;
    case EV_UP: {
        int t = m->touch;
        m->touch = 0;
        if (t == 2) { ev = EV_RELEASE; value = 0; goto dispatch; }
        else if (t == 1 && s == S_SETTINGS) { /* bateria, brilho, volume, não perturbe | reiniciar, sobre */
            int y = m->touch_y, x = m->touch_x, step = x >= 73 ? 1 : x >= 45 ? -1 : 0;
            if (y >= 84) go(m, S_ABOUT, now);
            else if (y >= 68) go(m, S_REBOOT, now);
            else {
                if (y >= 17 && y < 33 && m->brightness + step >= 1 && m->brightness + step <= 5) m->brightness = (uint8_t)(m->brightness + step);
                if (y >= 33 && y < 49 && m->volume + step >= 0 && m->volume + step <= 5) m->volume = (uint8_t)(m->volume + step);
                if (y >= 49 && y < 66) { m->dnd = !m->dnd; if (m->dnd) { m->pending = 0; m->alert = (charm_alert){.title="",.body=""}; } }
                m->since = now; /* mexeu: não fecha por tempo */
            }
        }
        else if (t == 1 && s == S_ABOUT) go(m, S_SETTINGS, now);
        else if (t == 1) { ev = s == S_WA_CONFIRM && m->touch_y >= 75 ? EV_WA_SEND : EV_TAP; value = 0; goto dispatch; }
        break;
    }
    case EV_CROWN:
        if (s == S_SLEEPING) { ev = EV_TAP; value = 0; goto dispatch; }
        else if (menu) go(m, home, now);
        else if (s == S_IDLE || s == S_WAKE) go(m, S_SLEEPING, now);
        else if (s != S_DISCONNECTED) go(m, S_IDLE, now);
        break;
    case EV_TURN:
        if (s == S_IDLE || s == S_WAKE || s == S_DONE || s == S_NOTIFICATION || (s == S_DISCONNECTED && value < 0)) {
            if (value < 0) go(m, S_SETTINGS, now); /* giro contrário ao do WhatsApp */
            else { ev = EV_WA; value = 0; goto dispatch; }
        }
        break;
    case EV_CONNECT: m->connected = 1; m->attempts = 0; go(m, S_IDLE, now); break;
    case EV_DISCONNECT: m->connected = 0; m->attempts = 0; go(m, S_DISCONNECTED, now); break;
    case EV_RETRY:
        if (!m->connected) { m->attempts = 0; go(m, S_DISCONNECTED, now); }
        else if (s == S_ERROR) go(m, S_IDLE, now);
        break;
    case EV_TAP: /* toque simples nunca cancela uma tarefa */
        if (s == S_SLEEPING) go(m, m->connected ? S_WAKE : S_DISCONNECTED, now);
        else if (s == S_IDLE) go(m, S_WAKE, now);
        else if (s == S_NOTIFICATION || s == S_ERROR) go(m, S_IDLE, now);
        break;
    case EV_PRESS: if (m->connected && !busy) go(m, S_LISTENING, now); break;
    case EV_RELEASE:
        if (s == S_LISTENING) go(m, S_THINKING, now);
        else if (s == S_WA_TALK) go(m, S_WA_TRANSCRIBING, now);
        else if (s == S_WA_REC) go(m, S_WA_CONFIRM, now);
        break;
    case EV_WA: if (m->connected && !busy) go(m, S_WA, now); break;
    case EV_WA_TALK: if (s == S_WA) { m->recording_audio=0; go(m, S_WA_TALK, now); } break;
    case EV_WA_REC: if (s == S_WA) { m->recording_audio=1; go(m, S_WA_REC, now); } break;
    case EV_WA_READY: if (s == S_WA_TRANSCRIBING) go(m, S_WA_CONFIRM, now); break;
    case EV_WA_SEND:
        if (s == S_WA_CONFIRM && m->connected && now - m->since < 60000) {
            go(m, S_WA_SENDING, now); /* consome a confirmação antes de chamar a ponte */
            if (m->on_send && m->on_send(m->send_ctx, m->recording_audio)) go(m, S_ERROR, now);
        }
        break;
    case EV_WA_SENT: if (s == S_WA_SENDING) go(m, value ? S_DONE : S_ERROR, now); break;
    case EV_WA_QR:
        if (value) { if (s == S_WA) go(m, S_WA_QR, now); }
        else if (s == S_WA_QR) go(m, S_WA, now);
        break;
    case EV_CANCEL:
        if (menu) go(m, home, now);
        else if (busy || s == S_WA) go(m, S_IDLE, now);
        break;
    case EV_MUSE:
        if (!m->connected) break;
        if (value == MUSE_THINKING) go(m, S_THINKING, now);
        else if (value == MUSE_RESPONDING) go(m, S_SPEAKING, now);
        else if (value == MUSE_DONE) go(m, S_DONE, now);
        else if (value == MUSE_ERROR) go(m, S_ERROR, now);
        else if (value == MUSE_IDLE) go(m, S_IDLE, now);
        break;
    case EV_MAKING: if (m->connected) go(m, S_MAKING, now); break;
    case EV_NOTIFY:
        if (!m->connected || m->dnd) break;
        if (busy || s == S_WA) m->pending = 1;
        else { m->pending = 0; go(m, S_NOTIFICATION, now); }
        break;
    case EV_TICK: {
        uint32_t age = now - m->since, limit;
        if (m->touch == 1 && now - m->touch_at >= 300 && !menu) {
            m->touch = 2;
            if (s == S_WA) { ev = m->touch_y < 50 ? EV_WA_TALK : EV_WA_REC; value = 0; goto dispatch; }
            else if (s == S_IDLE || s == S_WAKE || s == S_DONE || s == S_NOTIFICATION) { ev = EV_PRESS; value = 0; goto dispatch; }
            break;
        }
        if (s == S_DISCONNECTED) {
            uint32_t delay = 1000u << m->attempts; /* attempts <= 6 */
            if (delay > 60000) delay = 60000;
            if (m->attempts < CHARM_MAX_RETRIES && age >= delay) { m->since = now; m->attempts++; }
            break;
        }
        if (s == S_IDLE && m->pending) { m->pending = 0; go(m, S_NOTIFICATION, now); break; }
        limit = s == S_WAKE ? 1500 : s == S_DONE ? 1200 : s == S_NOTIFICATION ? 5000 : s == S_SILENT ? 2000 : s == S_IDLE ? m->sleep_ms
              : (s == S_THINKING || s == S_SPEAKING || s == S_MAKING || s == S_WA_QR) ? 120000
              : (s == S_WA || s == S_WA_SENDING) ? 30000
              : (s == S_WA_TALK || s == S_WA_REC || s == S_WA_TRANSCRIBING || s == S_WA_CONFIRM) ? 60000 : 0;
        if (menu && age >= 30000) go(m, home, now);
        else if (limit && age >= limit)
            go(m, s == S_IDLE ? S_SLEEPING : (s == S_WA_TRANSCRIBING || s == S_WA_SENDING) ? S_ERROR : S_IDLE, now);
        break;
    }
    }
}

/* ---- desenho ---- */

static const int16_t QSIN[17] = { 0, 1606, 3196, 4756, 6270, 7723, 9102, 10394, 11585,
                                  12665, 13623, 14449, 15137, 15679, 16069, 16305, 16384 };

static int isin(int a) /* a: 0..63 = volta; resultado em Q14 */
{
    a &= 63;
    int v = (a & 31) <= 16 ? QSIN[a & 31] : QSIN[32 - (a & 31)];
    return a < 32 ? v : -v;
}

static uint16_t rgb(int r, int g, int b) { return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)); }

enum { A_IDLE, A_LISTENING, A_THINKING, A_SPEAKING, A_DONE, A_ERROR, A_NOTIFICATION, A_SLEEP };

/* Quadro (0 a 63) da folha de sprites para o estado. Espelha frameOf() do simulador. */
int charm_shift(const charm *m, uint32_t now)
{
    static const int8_t drift[] = {0,1,2,1,0,-1,-2,-1};
    return m->s==S_IDLE ? drift[((now-m->since)/5000u)%8u] : 0;
}

int charm_frame(const charm *m, uint32_t now)
{
    uint32_t age = now - m->since;
    switch (m->s) {
    case S_LISTENING: case S_WA_TALK: case S_WA_REC: return A_LISTENING * 8 + (int)(age / 150 % 8);
    case S_THINKING: case S_WA_TRANSCRIBING: case S_WA_SENDING: return A_THINKING * 8 + (int)(age / 120 % 8);
    case S_SPEAKING: return A_SPEAKING * 8 + (int)(age / 120 % 8);
    case S_DONE: return A_DONE * 8 + (age < 1200 ? (int)(age / 150) : 7); /* uma vez só */
    case S_ERROR: return A_ERROR * 8 + (int)(age / 200 % 8);
    case S_NOTIFICATION: return A_NOTIFICATION * 8 + (int)(age / 150 % 8);
    case S_SLEEPING: return A_SLEEP * 8 + (int)(now / 500 % 6);     /* 01-06: dormindo */
    case S_DISCONNECTED: return A_SLEEP * 8 + (int)(now / 500 % 8); /* 01-08: inclui sem conexão */
    case S_IDLE: return A_IDLE * 8 + (int)(now / (age >= 10000 ? 500u : 200u) % 8);
    default: return A_IDLE * 8 + (int)(now / 200 % 8);
    }
}

/* mistura bilinear de 4 pixels RGB565; fx e fy em 0..32 */
static uint16_t blend(uint16_t a, uint16_t b, uint16_t c, uint16_t d, int fx, int fy)
{
#define SPREAD(p) (((p) | ((uint32_t)(p) << 16)) & 0x07E0F81Fu)
    unsigned ux = (unsigned)fx, uy = (unsigned)fy;
    uint32_t top = ((SPREAD(a) * (32 - ux) + SPREAD(b) * ux) >> 5) & 0x07E0F81Fu;
    uint32_t bot = ((SPREAD(c) * (32 - ux) + SPREAD(d) * ux) >> 5) & 0x07E0F81Fu;
    uint32_t mix = ((top * (32 - uy) + bot * uy) >> 5) & 0x07E0F81Fu;
    return (uint16_t)(mix | (mix >> 16));
}

static void line(uint16_t *band, int w, int y0, int rows, int ax, int ay, int bx, int by, uint16_t color)
{
    int dx = bx > ax ? bx - ax : ax - bx, dy = by > ay ? ay - by : by - ay;
    int sx = ax < bx ? 1 : -1, sy = ay < by ? 1 : -1, err = dx + dy;
    for (;;) {
        if (ax >= 0 && ax < w && ay >= y0 && ay < y0 + rows) band[(ay - y0) * w + ax] = color;
        if (ax == bx && ay == by) return;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; ax += sx; }
        if (e2 <= dx) { err += dx; ay += sy; }
    }
}

static void rot(int *a, int *b, int angle)
{
    int c = isin(angle + 16), s = isin(angle), x = *a, y = *b;
    *a = (x * c - y * s) >> 14;
    *b = (x * s + y * c) >> 14;
}

/* hipercubo 4D girando: estado "fazendo" (vértices em Q12) */
static CHARM_NOINLINE void tesseract(uint16_t *band, int w, int y0, int rows, int cx, int cy, int r, uint32_t t)
{
    static int px[16], py[16];
    for (int i = 0; i < 16; i++) {
        int x = i & 1 ? 4096 : -4096, y = i & 2 ? 4096 : -4096, z = i & 4 ? 4096 : -4096, q = i & 8 ? 4096 : -4096;
        rot(&x, &q, (int)(t / 110)); rot(&y, &z, (int)(t / 196)); rot(&x, &z, (int)(t / 326));
        int64_t den = (int64_t)(3 * 4096 - q) * (4 * 4096 - z);
        px[i] = cx + (int)((int64_t)x * r * 9 * 4096 / (2 * den));
        py[i] = cy + (int)((int64_t)y * r * 9 * 4096 / (2 * den));
    }
    for (int i = 0; i < 16; i++)
        for (int b = 1; b < 16; b <<= 1)
            if (!(i & b))
                line(band, w, y0, rows, px[i], py[i], px[i | b], py[i | b],
                     b == 8 ? rgb(216, 38, 44) : rgb(245, 184, 0));
}

static int glyph(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    int code = *p++;
    if (code >= 192) {
        int n = code < 224 ? 1 : code < 240 ? 2 : 3;
        code &= 127 >> (n + 1);
        while (n-- && (*p & 192) == 128) code = code * 64 + (*p++ & 63);
    }
    *s = (const char *)p;
    for (int i = 0; i < FONT_N; i++)
        if (FONT_CODE[i] == code) return i;
    return 31; /* ? se faltar o glifo */
}

static int text_w(const char *s)
{
    int w = 0;
    while (*s) w += FONT_W[glyph(&s)];
    return w;
}

/* cobertura (0..255) do texto que começa em left, centrado na altura cy */
static int text_a(const char *s, int left, int cy, int x, int y)
{
    int u = x - left, v = y - (cy - FONT_H / 2);
    if (u < 0 || v < 0 || v >= FONT_H) return 0;
    while (*s) {
        int g = glyph(&s);
        if (u < FONT_W[g]) {
            int i = FONT_AT[g] + v * FONT_W[g] + u;
            return ((FONT_A[i/2] >> (i%2 ? 0 : 4)) & 15) * 17;
        }
        u -= FONT_W[g];
    }
    return 0;
}

static int word_px(const char *word, int cx, int cy, int scale, int x, int y)
{
    (void)scale;
    return text_a(word, cx - text_w(word) / 2, cy, x, y) > 110;
}

static CHARM_NOINLINE uint16_t wa_px(const charm *m, int x, int y, int w, int h)
{
    int scale = w / 110 + 1;
    if (m->s == S_WA) {
        int top = y < h / 2, cy = top ? h / 4 : h * 3 / 4;
        if (word_px(top ? "TRANSCREVER" : "GRAVAR", w / 2, cy, scale, x, y)) return 0;
        int inside = x > w / 10 && x < w * 9 / 10 && y > cy - h / 6 && y < cy + h / 6;
        return !inside ? 0 : top ? rgb(245, 184, 0) : rgb(216, 38, 44);
    }
    if (m->s == S_WA_CONFIRM && y > h * 3 / 4)
        return word_px("ENVIAR", w / 2, h * 7 / 8, scale, x, y) ? 0 : m->touch == 1 && m->touch_y >= 75 ? rgb(211,152,0) : rgb(245, 184, 0);
    if (!m->bmp || !m->bmp_w || !m->bmp_h) return 0;
    int k = (w * 9 / 10) / m->bmp_w, k2 = (h * 7 / 10) / m->bmp_h;
    if (k2 < k) k = k2;
    if (k < 1) return 0; /* imagem maior que a tela: não desenha */
    int u = x - (w - m->bmp_w * k) / 2, v = y - (h * 3 / 4 - m->bmp_h * k) / 2;
    if (u < 0 || v < 0 || u >= m->bmp_w * k || v >= m->bmp_h * k) return 0;
    u /= k; v /= k;
    return m->bmp[v * ((m->bmp_w + 7) / 8) + u / 8] & (0x80 >> (u % 8)) ? 0 : 0xFFFF;
}

/* ---- Configurações no estilo do iPhone, desenhadas em 410 x 480 ---- */

typedef struct { int r, g, b; } color;
static const color BLACK_ = { 0, 0, 0 }, CARD = { 32, 32, 32 }, LINE = { 56, 56, 56 }, WHITE = { 255, 255, 255 },
                   GRAY = { 142, 142, 147 }, GREEN = { 48, 209, 88 }, BLUE = { 10, 132, 255 }, RED_ = { 255, 69, 58 },
                   ORANGE = { 255, 159, 10 }, PINK = { 255, 55, 95 }, PURPLE = { 94, 92, 230 }, TRACK = { 64, 64, 64 };

/* coordenadas em dobro (suavização): retângulo de cantos redondos */
static int box(int X, int Y, int x0, int y0, int x1, int y1, int r)
{
    int cx = X < 2 * (x0 + r) ? 2 * (x0 + r) : X > 2 * (x1 - r) ? 2 * (x1 - r) : X;
    int cy = Y < 2 * (y0 + r) ? 2 * (y0 + r) : Y > 2 * (y1 - r) ? 2 * (y1 - r) : Y;
    return X >= 2 * x0 && X < 2 * x1 && Y >= 2 * y0 && Y < 2 * y1 && (X - cx) * (X - cx) + (Y - cy) * (Y - cy) <= 4 * r * r;
}

static int disc(int X, int Y, int cx, int cy, int r)
{
    return (X - 2 * cx) * (X - 2 * cx) + (Y - 2 * cy) * (Y - 2 * cy) <= 4 * r * r;
}

static color over(color bg, color fg, int a)
{
    color c = { bg.r + (fg.r - bg.r) * a / 255, bg.g + (fg.g - bg.g) * a / 255, bg.b + (fg.b - bg.b) * a / 255 };
    return c;
}

static color label(color bg, color fg, const char *s, int left, int cy, int X, int Y)
{
    return over(bg, fg, text_a(s, left, cy, X / 2, Y / 2));
}

enum { I_BATTERY, I_SUN, I_SPEAKER, I_MOON, I_RESTART, I_INFO };

static color icon(color bg, int kind, color tile, int cy, int X, int Y)
{
    if (!box(X, Y, 28, cy - 20, 68, cy + 20, 10)) return bg;
    int on = 0, cx = 48, u = X - 2 * cx, v = Y - 2 * cy;
    switch (kind) {
    case I_BATTERY: on = box(X, Y, 35, cy - 8, 58, cy + 8, 4) || box(X, Y, 58, cy - 4, 62, cy + 4, 2); break;
    case I_SUN:
        on = disc(X, Y, cx, cy, 7) || disc(X, Y, cx - 12, cy, 2) || disc(X, Y, cx + 12, cy, 2)
             || disc(X, Y, cx, cy - 12, 2) || disc(X, Y, cx, cy + 12, 2) || disc(X, Y, cx - 9, cy - 9, 2)
             || disc(X, Y, cx + 9, cy - 9, 2) || disc(X, Y, cx - 9, cy + 9, 2) || disc(X, Y, cx + 9, cy + 9, 2);
        break;
    case I_SPEAKER:
        on = box(X, Y, 37, cy - 5, 45, cy + 5, 1) || (u >= -10 && u <= 6 && (v < 0 ? -v : v) <= 10 + (u + 10) * 3 / 4)
             || box(X, Y, 56, cy - 7, 60, cy + 7, 2);
        break;
    case I_MOON: on = disc(X, Y, cx, cy, 12) && !disc(X, Y, cx + 7, cy - 6, 10); break;
    case I_RESTART:
        on = (disc(X, Y, cx, cy, 12) && !disc(X, Y, cx, cy, 8) && !(u > 0 && v < 0))
             || (u >= 0 && u <= 16 && v >= -28 && v <= -12 && (v + 20 < 0 ? -v - 20 : v + 20) <= (16 - u) / 2);
        break;
    default: return label(over(bg, tile, 255), WHITE, "i", cx - text_w("i") / 2, cy, X, Y);
    }
    return on ? WHITE : tile;
}

/* uma linha do cartão: ícone, nome e divisória */
static color row(color c, int kind, color tile, const char *name, int cy, int X, int Y)
{
    c = icon(c, kind, tile, cy, X, Y);
    return label(c, kind == I_RESTART ? RED_ : WHITE, name, 82, cy, X, Y);
}

static color chevron(color c, int cy, int X, int Y)
{
    int u = X - 2 * 372, v = Y - 2 * cy, d = u + (v < 0 ? -v : v);
    return v >= -16 && v <= 16 && d >= 10 && d <= 17 ? GRAY : c;
}

/* barra com os botões - e +; value em 0..5 */
static color slider(color c, int value, int cy, int X, int Y)
{
    if (disc(X, Y, 228, cy, 19)) c = TRACK;
    if (disc(X, Y, 360, cy, 19)) c = TRACK;
    if (box(X, Y, 218, cy - 2, 238, cy + 2, 2)) c = WHITE;
    if (box(X, Y, 350, cy - 2, 370, cy + 2, 2) || box(X, Y, 358, cy - 10, 362, cy + 10, 2)) c = WHITE;
    if (box(X, Y, 256, cy - 5, 332, cy + 5, 5)) c = TRACK;
    if (value > 0 && box(X, Y, 256, cy - 5, 256 + 76 * value / 5, cy + 5, 5)) c = BLUE;
    return c;
}

static CHARM_NOINLINE color menu_sample(const charm *m, int X, int Y)
{
    color c = BLACK_;
    if (m->s == S_REBOOT) return label(c, WHITE, "Reiniciando…", 205 - text_w("Reiniciando") / 2, 240, X, Y);

    if (m->s == S_ABOUT) {
        static const char *const K[] = { "Nome", "Firmware", "Empresa", "Version", "Muse SDK" };
        static const char *const V[] = { "CEZBYTE CHARM", "CezWare", "CEZBYTE", "0.1", "702544c" };
        c = label(c, WHITE, "Sobre", 205 - text_w("Sobre") / 2, 46, X, Y);
        if (box(X, Y, 12, 92, 398, 432, 18)) c = CARD;
        for (int i = 0; i < 5; i++) {
            int cy = 126 + 68 * i;
            if (i < 4 && X >= 2 * 30 && X < 2 * 398 && Y / 2 == cy + 34) c = LINE;
            c = label(c, WHITE, K[i], 30, cy, X, Y);
            c = label(c, GRAY, V[i], 380 - text_w(V[i]), cy, X, Y);
        }
        return c;
    }

    if (box(X, Y, 12, 6, 398, 314, 18) || box(X, Y, 12, 324, 398, 476, 18)) c = CARD;
    int line = Y / 2;
    if (X >= 2 * 82 && X < 2 * 398 && (line == 83 || line == 160 || line == 237 || line == 400)) c = LINE;

    char bat[] = "--%";
    char full[5];
    const char *pct = bat;
    if (m->battery <= 100) {
        int n = 0;
        if (m->battery == 100) full[n++] = '1';
        if (m->battery >= 10) full[n++] = (char)('0' + m->battery / 10 % 10);
        full[n++] = (char)('0' + m->battery % 10);
        full[n++] = '%';
        full[n] = 0;
        pct = full;
    }
    c = row(c, I_BATTERY, GREEN, "Bateria", 45, X, Y);
    c = label(c, GRAY, pct, 380 - text_w(pct), 45, X, Y);
    c = slider(row(c, I_SUN, ORANGE, "Brilho", 122, X, Y), m->brightness, 122, X, Y);
    c = slider(row(c, I_SPEAKER, PINK, "Volume", 199, X, Y), m->volume, 199, X, Y);
    c = row(c, I_MOON, PURPLE, "Não perturbe", 275, X, Y);
    if (box(X, Y, 322, 257, 384, 293, 18)) c = m->dnd ? GREEN : TRACK; /* chave liga/desliga */
    if (disc(X, Y, m->dnd ? 366 : 340, 275, 15)) c = WHITE;
    c = chevron(row(c, I_RESTART, TRACK, "Reiniciar", 362, X, Y), 362, X, Y);
    return chevron(row(c, I_INFO, BLUE, "Sobre", 438, X, Y), 438, X, Y);
}

static CHARM_NOINLINE uint16_t menu_px(const charm *m, int x, int y, int w, int h)
{
    color sum = { 0, 0, 0 };
    for (int i = 0; i < 4; i++) {
        color c = menu_sample(m, (2 * x + (i & 1)) * 410 / w, (2 * y + (i >> 1)) * 480 / h);
        sum.r += c.r; sum.g += c.g; sum.b += c.b;
    }
    return rgb(sum.r / 4, sum.g / 4, sum.b / 4);
}

void charm_render(const charm *m, uint32_t now, uint16_t *band, int w, int h, int y0, int rows)
{
    /* A tarefa da UI é a única dona das duas linhas e dos vértices estáticos. */
    if (!m || !band || w<4 || h<4 || w>1024 || h>1024 || y0<0 || rows<=0 || rows>h-y0) return;
    int side = w < h ? w : h;
    int cx = w / 2 + charm_shift(m,now), cy = h * 47 / 100;

    if (m->s == S_LOW || m->s == S_SILENT || m->s == S_SLEEPING) {
        const char *msg = m->s == S_LOW ? "Bateria crítica" : "Nada ouvido";
        int left = (w - text_w(msg))/2;
        for (int y = y0; y < y0+rows; y++)
            for (int x = 0; x < w; x++) {
                int a = m->s == S_SLEEPING ? 0 : text_a(msg,left,h/2,x,y);
                band[(y-y0)*w+x] = rgb(a,a,a);
            }
        return;
    }
    if (m->s == S_SETTINGS || m->s == S_ABOUT || m->s == S_REBOOT) {
        for (int y = y0; y < y0 + rows; y++)
            for (int x = 0; x < w; x++) band[(y - y0) * w + x] = menu_px(m, x, y, w, h);
        return;
    }
    if (m->s == S_WA || m->s == S_WA_CONFIRM || m->s == S_WA_QR) {
        for (int y = y0; y < y0 + rows; y++)
            for (int x = 0; x < w; x++) band[(y - y0) * w + x] = wa_px(m, x, y, w, h);
        return;
    }
    int mic = m->s == S_LISTENING || m->s == S_WA_TALK || m->s == S_WA_REC;
    int sw = side * 360 / 410, sh = sw * SPRITE_H / SPRITE_W; /* 4x na tela de 410 */
    int alert = m->s == S_NOTIFICATION && m->alert.body[0];
    if (alert) { sw = side/3; sh=sw*SPRITE_H/SPRITE_W; cy=h/4; }
    int ax = cx - sw / 2, ay = cy - sh / 2, frame = charm_frame(m, now);
    static uint16_t up[SPRITE_W], down[SPRITE_W];

    for (int y = y0; y < y0 + rows; y++) {
        int draw = m->s != S_MAKING && y >= ay && y < ay + sh, fy = 0;
        if (draw) {
            int v = (y - ay) * (SPRITE_H - 1) * 32 / (sh - 1);
            fy = v % 32;
            sprite_row(frame, v / 32, up);
            sprite_row(frame, v / 32 + (v / 32 < SPRITE_H - 1), down);
        }
        for (int x = 0; x < w; x++) {
            uint16_t c = 0;
            if (draw && x >= ax && x < ax + sw) {
                int u = (x - ax) * (SPRITE_W - 1) * 32 / (sw - 1), a = u / 32, b = a + (a < SPRITE_W - 1);
                c = blend(up[a], up[b], down[a], down[b], u % 32, fy);
            }
            /* indicador de microfone ativo */
            int ix = x - cx, iy = y - h * 93 / 100, ir = side / 40;
            if (mic && ix * ix + iy * iy <= ir * ir) c = rgb(216, 38, 44);
            band[(y - y0) * w + x] = c;
        }
    }
    if (alert) {
        int left=w/12;
        for (int y=y0;y<y0+rows;y++) {
            int dy=y-h/2;
            if (dy<0 || dy>=4*FONT_H) continue;
            int line_no=dy/FONT_H;
            const char *s=line_no ? m->alert.body : m->alert.title;
            int x=left, line_idx=line_no?1:0;
            while (*s) {
                const char *start=s;
                int width=FONT_W[glyph(&s)];
                if (x+width>w-left) {
                    if (!line_no || ++line_idx>line_no) break;
                    x=left;
                }
                if (line_idx==line_no && x+width<=w)
                    for (int u=0;u<width;u++) {
                        int a=text_a(start,x,FONT_H/2,x+u,dy%FONT_H);
                        band[(y-y0)*w+x+u]=line_no?rgb(a,a,a):rgb(a,a*3/4,0);
                    }
                x+=width;
            }
        }
    }
    if (m->s == S_MAKING) tesseract(band, w, y0, rows, cx, cy, side * 22 / 100, now);
}
