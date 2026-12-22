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
    int hp, vidas, barra, evo; /* evo = transformado ate morrer */
    u16 old;
    float bx, by, bvx, bvy; int bvida; /* bala do cowboy */
} Fighter;

static GSGLOBAL *gs;
static char padbuf[2][256] __attribute__((aligned(64)));
static Fighter f[2];
static int vencedor = -1;
enum { TELA_MENU, TELA_PREPARAR, TELA_CONTROLES, TELA_LUTA };
enum { LUTADOR, COWBOY };
static int tela = TELA_MENU, fase = 0, kit[2] = { LUTADOR, COWBOY };
static int item = 0, linha_sel = 0, jogadores = 1;

static const float plat[2][3][3] = { /* x1, x2, y */
    { {110, 530, 350}, {150, 260, 260}, {380, 490, 260} },  /* ceu */
    { {-20, 660, 350}, {0, 200, 245}, {200, 640, 245} }     /* faroeste: 2 andares */
};

#include "gfx.h"
#include "menu.h"

static void nascer(int i)
{
    Fighter *p = &f[i];
    p->x = i ? 420 : 190;  p->y = 150;
    p->vx = p->vy = 0;     p->face = i ? -1 : 1;
    p->atk = p->stun = p->cool = p->evo = 0;
    p->bvida = 0;
    p->hp = 100;
    p->jumps = 1;          p->dodge = 60; /* invencivel ao voltar */
}

static void reiniciar(void)
{
    int i;
    for (i = 0; i < 2; i++) { f[i].vidas = 3; f[i].barra = 0; f[i].old = 0xFFFF; nascer(i); }
    for (i = 0; i < 48; i++) fa[i].vida = 0;
    tremor = 0;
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
    if (fase == 0 && (p->x < 130 || p->x > 480)) {          /* voltar para a arena */
        b |= p->x < 320 ? PAD_RIGHT : PAD_LEFT;
        if (p->vy > 2 && (t & 8)) b |= PAD_CROSS;
        return b;
    }
    if (fabsf(dx) > 40) b |= dx > 0 ? PAD_RIGHT : PAD_LEFT;
    if (dy < -50 && t % 30 < 3) b |= PAD_CROSS;
    if (fabsf(dx) < 55 && fabsf(dy) < 40 && t % 25 == 0)
        b |= (t % 100 == 0) ? PAD_CIRCLE : PAD_SQUARE;
    if (kit[eu] == COWBOY && fabsf(dx) >= 55 && fabsf(dy) < 30 && t % 70 == 0 &&
        (dx > 0) == (p->face > 0))
        b |= PAD_CIRCLE; /* tiro de longe */
    if (fase == 1 && dy > 60) b |= PAD_DOWN; /* descer de andar */
    if (p->barra >= 100) b |= PAD_TRIANGLE;
    return b;
}

static void acertar(Fighter *p, Fighter *o, int dano, float base,
                    float escala, int up, int dir)
{
    float forca;
    if (p->evo) dano = dano * 3 / 2;
    o->hp -= dano;
    if (o->hp < 0) o->hp = 0;
    forca = base + (100 - o->hp) * escala;
    if (o->evo) forca *= 0.7f;
    o->vx = up ? dir * 1.5f : dir * forca;
    o->vy = up ? -forca : -forca * 0.45f;
    o->stun = 8 + (int)forca;
    o->atk = 0;
    if (!p->evo) p->barra += dano * 2;
    if (!o->evo) o->barra += dano;
    if (p->barra > 100) p->barra = 100;
    if (o->barra > 100) o->barra = 100;
    faiscas(o->x + W / 2, o->y + H / 2);
}

static void atualizar(int i, int btn)
{
    Fighter *p = &f[i], *o = &f[!i];
    int novo = btn & ~p->old, k;
    float vel = p->evo ? 5.0f : 3.8f, antes;
    p->old = btn;

    if (p->cool) p->cool--;
    if (p->dodge) p->dodge--;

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
            p->evo = 1; p->barra = 0; p->dodge = 30;
        }
    }

    p->vy += 0.5f;
    if (p->vy > 11) p->vy = 11;
    antes = p->y;
    p->x += p->vx;
    p->y += p->vy;
    p->ground = 0;
    if (fase == 1) { /* faroeste: paredes, sem buraco */
        if (p->x < 0) p->x = 0;
        if (p->x > 640 - W) p->x = 640 - W;
    }
    for (k = 0; k < 3; k++) {
        if (k && (btn & PAD_DOWN)) continue; /* descer da plataforma */
        if (p->vy >= 0 && antes + H <= plat[fase][k][2] && p->y + H >= plat[fase][k][2] &&
            p->x + W > plat[fase][k][0] && p->x < plat[fase][k][1]) {
            p->y = plat[fase][k][2] - H;
            p->vy = 0; p->ground = 1; p->jumps = 1;
        }
    }

    if (p->atk) {
        int ativo = p->strong ? (p->atk <= 10) : (p->atk <= 8);
        p->atk--;
        if (kit[i] == COWBOY && p->strong) { /* circulo = tiro */
            ativo = 0;
            if (p->atk == 10) {
                p->bx = p->x + W / 2 + (p->up ? p->face * 4 : p->face * 30);
                p->by = p->up ? p->y - 14 : p->y + 15;
                p->bvx = p->up ? 0 : p->face * 11.0f;
                p->bvy = p->up ? -11.0f : 0;
                p->bvida = 45;
            }
        }
        if (ativo && !p->hit && !o->dodge) {
            float ax = p->up ? p->x - 8 : (p->face > 0 ? p->x + W : p->x - 36);
            float ay = p->up ? p->y - 32 : p->y + 10;
            float aw = p->up ? W + 16 : 36, ah = p->up ? 32 : 22;
            if (ax < o->x + W && ax + aw > o->x && ay < o->y + H && ay + ah > o->y) {
                acertar(p, o, p->strong ? 14 : 6, p->strong ? 6.0f : 2.5f,
                        p->strong ? 0.09f : 0.035f, p->up, p->face);
                p->hit = 1;
                faiscas(o->x + W / 2, o->y + H / 2);
            }
        }
    }

    if (p->bvida) {
        p->bvida--;
        p->bx += p->bvx; p->by += p->bvy;
        if (!o->dodge && p->bx > o->x - 4 && p->bx < o->x + W + 4 &&
            p->by > o->y - 4 && p->by < o->y + H + 4) {
            acertar(p, o, 9, 3.0f, 0.05f, p->bvy < 0, p->bvx < 0 ? -1 : 1);
            p->bvida = 0;
        }
    }

    if (p->hp <= 0 || p->x < -80 || p->x > 720 || p->y > 500 || p->y < -180) {
        if (--p->vidas <= 0) vencedor = !i;
        else nascer(i);
    }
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
    gfx_init();
    gsKit_mode_switch(gs, GS_ONESHOT);
    reiniciar();

    while (1) {
        int b[2];
        b[0] = ler_pad(0);
        b[1] = ler_pad(1);
        if (b[0] < 0) b[0] = 0;

        if (tela != TELA_LUTA) {
            menu_atualizar(b[0], b[1] < 0 ? 0 : b[1]);
        } else {
            if (jogadores == 1) b[1] = cpu(1);
            else if (b[1] < 0) b[1] = 0;
            if ((b[0] | b[1]) & PAD_SELECT) {
                tela = TELA_MENU;
                menu_soltar();
            } else if (vencedor >= 0) {
                if ((b[0] | b[1]) & PAD_START) reiniciar();
            } else {
                for (i = 0; i < 2; i++)
                    if (vencedor < 0) atualizar(i, b[i]);
            }
        }
        if (tela == TELA_LUTA) desenhar();
        else menu_desenhar();
        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
    }
    return 0;
}
