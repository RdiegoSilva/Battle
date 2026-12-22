#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <math.h>

#define RGB(r,g,b) GS_SETREG_RGBAQ(r,g,b,0x80,0x00)
#define W 28
#define H 44

typedef struct {
    float x, y, vx, vy;
    int face, jumps, ground;
    int atk, strong, up, hit;   /* ataque em andamento */
    int stun, dodge, cool;
    int pct, vidas, barra, evo; /* evo = quadros transformado */
    u16 old;
} Fighter;

static GSGLOBAL *gs;
static char padbuf[2][256] __attribute__((aligned(64)));
static Fighter f[2];
static int vencedor = -1;

static const float plat[3][3] = { /* x1, x2, y */
    {110, 530, 350}, {150, 260, 260}, {380, 490, 260}
};

static void rect(float x, float y, float w, float h, u64 c)
{
    gsKit_prim_sprite(gs, x, y, x + w, y + h, 1, c);
}

static void numero(int n, float x, float y, u64 c)
{
    /* digitos em 7 segmentos */
    static const u8 seg[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
    int d[3] = { n / 100 % 10, n / 10 % 10, n % 10 }, i;
    for (i = 0; i < 3; i++, x += 18) {
        u8 s = seg[d[i]];
        if (s & 1)  rect(x, y, 12, 3, c);
        if (s & 2)  rect(x + 9, y, 3, 11, c);
        if (s & 4)  rect(x + 9, y + 10, 3, 11, c);
        if (s & 8)  rect(x, y + 18, 12, 3, c);
        if (s & 16) rect(x, y + 10, 3, 11, c);
        if (s & 32) rect(x, y, 3, 11, c);
        if (s & 64) rect(x, y + 9, 12, 3, c);
    }
}

static void nascer(int i)
{
    Fighter *p = &f[i];
    p->x = i ? 420 : 190;  p->y = 150;
    p->vx = p->vy = 0;     p->face = i ? -1 : 1;
    p->pct = p->atk = p->stun = p->cool = p->evo = 0;
    p->jumps = 1;          p->dodge = 60; /* invencivel ao voltar */
}

static void reiniciar(void)
{
    int i;
    for (i = 0; i < 2; i++) { f[i].vidas = 3; f[i].barra = 0; nascer(i); }
    vencedor = -1;
}

/* retorna -1 se nao houver controle */
static int ler_pad(int port)
{
    struct padButtonStatus b;
    int st = padGetState(port, 0), btn;
    if (st != PAD_STATE_STABLE && st != PAD_STATE_FINDCTP1) return -1;
    if (!padRead(port, 0, &b)) return -1;
    btn = 0xFFFF ^ b.btns;
    if ((b.mode >> 4) == 7) { /* analogico */
        if (b.ljoy_h < 60)  btn |= PAD_LEFT;
        if (b.ljoy_h > 196) btn |= PAD_RIGHT;
        if (b.ljoy_v < 60)  btn |= PAD_UP;
        if (b.ljoy_v > 196) btn |= PAD_DOWN;
    }
    return btn;
}

static int cpu(int eu)
{
    static int t = 0;
    Fighter *p = &f[eu], *o = &f[!eu];
    float dx = o->x - p->x, dy = o->y - p->y;
    int b = 0;
    t++;
    if (p->x < 130 || p->x > 480) {          /* voltar para a arena */
        b |= p->x < 320 ? PAD_RIGHT : PAD_LEFT;
        if (p->vy > 2 && (t & 8)) b |= PAD_CROSS;
        return b;
    }
    if (fabsf(dx) > 40) b |= dx > 0 ? PAD_RIGHT : PAD_LEFT;
    if (dy < -50 && t % 30 < 3) b |= PAD_CROSS;
    if (fabsf(dx) < 55 && fabsf(dy) < 40 && t % 25 == 0)
        b |= (t % 100 == 0) ? PAD_CIRCLE : PAD_SQUARE;
    if (p->barra >= 100) b |= PAD_TRIANGLE;
    return b;
}

static void atualizar(int i, int btn)
{
    Fighter *p = &f[i], *o = &f[!i];
    int novo = btn & ~p->old, k;
    float vel = p->evo ? 5.0f : 3.8f, antes;
    p->old = btn;

    if (p->cool) p->cool--;
    if (p->dodge) p->dodge--;
    if (p->evo) p->evo--;

    if (p->stun) p->stun--;
    else {
        p->vx *= 0.7f;
        if (btn & PAD_LEFT)  { p->vx = -vel; p->face = -1; }
        if (btn & PAD_RIGHT) { p->vx =  vel; p->face =  1; }
        if (novo & PAD_CROSS) {
            if (p->ground) p->vy = -10.5f;
            else if (p->jumps > 0) { p->vy = -9.5f; p->jumps--; } /* pulo duplo */
        }
        if (!p->cool && (novo & (PAD_SQUARE | PAD_CIRCLE))) {
            p->strong = (novo & PAD_CIRCLE) != 0;
            p->up = (btn & PAD_UP) != 0;
            p->atk = p->strong ? 22 : 12;
            p->cool = p->atk + (p->strong ? 16 : 6);
            p->hit = 0;
        }
        if (!p->cool && (novo & PAD_R1)) { p->dodge = 20; p->cool = 45; }
        if ((novo & PAD_TRIANGLE) && p->barra >= 100) {
            p->evo = 600; p->barra = 0; p->dodge = 30; /* 10 segundos */
        }
    }

    p->vy += 0.5f;
    if (p->vy > 11) p->vy = 11;
    antes = p->y;
    p->x += p->vx;
    p->y += p->vy;
    p->ground = 0;
    for (k = 0; k < 3; k++) {
        if (k && (btn & PAD_DOWN)) continue; /* descer da plataforma */
        if (p->vy >= 0 && antes + H <= plat[k][2] && p->y + H >= plat[k][2] &&
            p->x + W > plat[k][0] && p->x < plat[k][1]) {
            p->y = plat[k][2] - H;
            p->vy = 0; p->ground = 1; p->jumps = 1;
        }
    }

    if (p->atk) {
        int ativo = p->strong ? (p->atk <= 10) : (p->atk <= 8);
        p->atk--;
        if (ativo && !p->hit && !o->dodge) {
            float ax = p->up ? p->x - 8 : (p->face > 0 ? p->x + W : p->x - 36);
            float ay = p->up ? p->y - 32 : p->y + 10;
            float aw = p->up ? W + 16 : 36, ah = p->up ? 32 : 22;
            if (ax < o->x + W && ax + aw > o->x && ay < o->y + H && ay + ah > o->y) {
                int dano = p->strong ? 14 : 6;
                float forca;
                if (p->evo) dano = dano * 3 / 2;
                o->pct += dano;
                if (o->pct > 999) o->pct = 999;
                forca = (p->strong ? 6.0f : 2.5f) + o->pct * (p->strong ? 0.09f : 0.035f);
                if (o->evo) forca *= 0.7f;
                o->vx = p->up ? p->face * 1.5f : p->face * forca;
                o->vy = p->up ? -forca : -forca * 0.45f;
                o->stun = 8 + (int)forca;
                o->atk = 0;
                if (!p->evo) p->barra += dano * 2;
                if (!o->evo) o->barra += dano;
                if (p->barra > 100) p->barra = 100;
                if (o->barra > 100) o->barra = 100;
                p->hit = 1;
            }
        }
    }

    if (p->x < -80 || p->x > 720 || p->y > 500 || p->y < -180) {
        if (--p->vidas <= 0) vencedor = !i;
        else nascer(i);
    }
}

static void titulo(void)
{
    /* "BATTLE" em blocos 3x5 */
    static const u16 letra[6] = {0x6BAE, 0x2BED, 0x7492, 0x7492, 0x4927, 0x79A7};
    int l, i;
    for (l = 0; l < 6; l++)
        for (i = 0; i < 15; i++)
            if (letra[l] & (1 << (14 - i)))
                rect(250 + l * 24 + (i % 3) * 6, 30 + (i / 3) * 6, 6, 6,
                     RGB(250, 200, 40));
}

static void desenhar(void)
{
    int i, k;
    gsKit_clear(gs, RGB(20, 24, 48));
    titulo();
    for (k = 0; k < 3; k++)
        rect(plat[k][0], plat[k][2], plat[k][1] - plat[k][0], k ? 8 : 30, RGB(90, 140, 90));

    for (i = 0; i < 2; i++) {
        Fighter *p = &f[i];
        u64 cor = i ? RGB(60, 120, 240) : RGB(230, 70, 60);
        float e = p->evo ? 6 : 0, hx = i ? 420 : 80;

        if (p->evo)  /* aura dourada */
            rect(p->x - e - 3, p->y - 2 * e - 3, W + 2 * e + 6, H + 2 * e + 6, RGB(250, 200, 40));
        if (!(p->dodge & 4)) {
            rect(p->x - e, p->y - 2 * e, W + 2 * e, H + 2 * e, cor);
            rect(p->x + (p->face > 0 ? 17 : 3), p->y - 2 * e + 8, 8, 8, RGB(255, 255, 255));
        }
        if (p->atk && p->atk <= (p->strong ? 10 : 8)) {
            if (p->up) rect(p->x - 8, p->y - 32, W + 16, 14, RGB(255, 255, 180));
            else rect(p->face > 0 ? p->x + W : p->x - 36, p->y + 14, 36, 12, RGB(255, 255, 180));
        }

        /* HUD: porcentagem, vidas e barra de evolucao */
        numero(p->pct, hx + 40, 385, cor);
        for (k = 0; k < p->vidas; k++) rect(hx + 40 + k * 20, 372, 10, 8, cor);
        rect(hx, 415, 140, 10, RGB(60, 60, 60));
        rect(hx, 415, (p->evo ? p->evo / 6 : p->barra) * 1.4f, 10,
             p->barra >= 100 ? RGB(255, 255, 255) : RGB(250, 200, 40));
    }

    if (vencedor >= 0) /* quadro na cor de quem venceu */
        rect(220, 120, 200, 80, vencedor ? RGB(60, 120, 240) : RGB(230, 70, 60));
}

int main(void)
{
    int i;
    SifInitRpc(0);
    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:PADMAN", 0, NULL);
    padInit(0);
    padPortOpen(0, 0, padbuf[0]);
    padPortOpen(1, 0, padbuf[1]);

    gs = gsKit_init_global();
    gs->PSM = GS_PSM_CT24;
    gs->ZBuffering = GS_SETTING_OFF;
    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gsKit_init_screen(gs);
    gsKit_mode_switch(gs, GS_ONESHOT);
    reiniciar();

    while (1) {
        int b[2];
        b[0] = ler_pad(0);
        b[1] = ler_pad(1);
        if (b[0] < 0) b[0] = 0;
        if (b[1] < 0) b[1] = cpu(1); /* sem controle 2 = CPU */

        if (vencedor >= 0) {
            if ((b[0] | b[1]) & PAD_START) reiniciar();
        } else {
            for (i = 0; i < 2; i++)
                if (vencedor < 0) atualizar(i, b[i]);
        }
        desenhar();
        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
    }
    return 0;
}
