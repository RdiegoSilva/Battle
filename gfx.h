#include "fundo.h"
#include "font_atlas.h"
#include "retratos.h"
#define RGBA(r,g,b,a) GS_SETREG_RGBAQ(r,g,b,a,0x00)

static GSTEXTURE tfundo, tfaroeste, tnuvem, tfonte, tretratos;
static int quadro = 0, tremor = 0;
static float ox = 0, oy = 0;            /* tremor da tela */
static float camx = 320, camy = 240, cz = 1;   /* camera; (320,240,1) = tela */
#define PX(x) (((x) - camx) * cz + 320 + ox)
#define PY(y) (((y) - camy) * cz + 240 + oy)
static struct { float x, y, vx, vy; int vida; } fa[48];
static struct { float x, y, w; } poca_morte[2];

static void tex_init(GSTEXTURE *t, int w, int h, u32 *pix)
{
    t->Width = w; t->Height = h; t->PSM = GS_PSM_CT32;
    t->Mem = (void *)pix; t->Filter = GS_FILTER_LINEAR;
    gsKit_setup_tbw(t);
    t->Vram = gsKit_vram_alloc(gs, gsKit_texture_size(w, h, t->PSM), GSKIT_ALLOC_USERBUFFER);
    gsKit_texture_upload(gs, t);
}
static void gfx_init(void)
{
    gs->PrimAlphaEnable = GS_SETTING_ON;
    gsKit_set_primalpha(gs, GS_SETREG_ALPHA(0, 1, 0, 1, 0), 0);
    gsKit_set_test(gs, GS_ATEST_OFF);
    tex_init(&tfundo, 512, 256, fundo_pix);
    tex_init(&tfaroeste, 512, 256, faroeste_pix);
    tex_init(&tnuvem, 256, 64, nuvem_pix);
    tex_init(&tfonte, 128, 128, font_pix);
    tfonte.Filter = GS_FILTER_LINEAR;
    /* retratos em 16 bits para caber na VRAM */
    tretratos.Width = 512; tretratos.Height = 256; tretratos.PSM = GS_PSM_CT16;
    tretratos.Mem = (void *)retratos_pix; tretratos.Filter = GS_FILTER_LINEAR;
    gsKit_setup_tbw(&tretratos);
    tretratos.Vram = gsKit_vram_alloc(gs, gsKit_texture_size(512, 256, GS_PSM_CT16), GSKIT_ALLOC_USERBUFFER);
    gsKit_texture_upload(gs, &tretratos);
}
static void faiscas(float x, float y)
{
    int i, n = 0;
    for (i = 0; i < 48 && n < 14; i++)
        if (!fa[i].vida) {
            float a = n++ * 0.449f;
            fa[i].x = x; fa[i].y = y; fa[i].vida = 18;
            fa[i].vx = cosf(a) * (3 + n % 3); fa[i].vy = sinf(a) * (3 + n % 3);
        }
    tremor = 10;
}
static int girando = 0;                 /* gira o corpo em volta dos pes */
static float gcos, gsen, gpx, gpy, gsobe;
static void girar(float *x, float *y)
{
    float dx = *x - gpx, dy = *y - gpy;
    *x = gpx + dx * gcos - dy * gsen;
    *y = gpy + dx * gsen + dy * gcos - gsobe;
}
static void tri(float ax, float ay, float bx, float by, float cx, float cy, u64 c);
static void rect(float x, float y, float w, float h, u64 c)
{
    if (girando) {
        tri(x, y, x + w, y, x, y + h, c);
        tri(x + w, y, x, y + h, x + w, y + h, c);
        return;
    }
    float a = PX(x), b = PY(y), d = PX(x + w), e = PY(y + h);
    if (d < 0 || a > 640 || e < 0 || b > 448) return;
    gsKit_prim_sprite(gs, a, b, d, e, 1, c);
}
static void tri(float ax, float ay, float bx, float by, float cx, float cy, u64 c)
{
    if (girando) { girar(&ax, &ay); girar(&bx, &by); girar(&cx, &cy); }
    ax = PX(ax); bx = PX(bx); cx = PX(cx);
    ay = PY(ay); by = PY(by); cy = PY(cy);
    if ((ax < 0 && bx < 0 && cx < 0) || (ax > 640 && bx > 640 && cx > 640) ||
        (ay < 0 && by < 0 && cy < 0) || (ay > 448 && by > 448 && cy > 448)) return;
    gsKit_prim_triangle(gs, ax, ay, bx, by, cx, cy, 1, c);
}
static void circ(float x, float y, float r, u64 c)
{
    /* Vertices unitarios precalculados: evita dezenas de sinf/cosf por circulo. */
    static const float ux[24] = {1,.966f,.866f,.707f,.5f,.259f,0,-.259f,-.5f,-.707f,-.866f,-.966f,-1,-.966f,-.866f,-.707f,-.5f,-.259f,0,.259f,.5f,.707f,.866f,.966f};
    static const float uy[24] = {0,.259f,.5f,.707f,.866f,.966f,1,.966f,.866f,.707f,.5f,.259f,0,-.259f,-.5f,-.707f,-.866f,-.966f,-1,-.966f,-.866f,-.707f,-.5f,-.259f};
    int i, step = r * cz > 40 ? 1 : r * cz > 12 ? 2 : r * cz > 4 ? 3 : 4;
    float px = r, py = 0;
    /* nao girar aqui: tri() ja gira os vertices (girar 2x soltava cabeca e juntas) */
    for (i = step; i <= 24; i += step) {
        int q = i % 24;                 /* i & 23 deixava uma fatia faltando */
        float nx = ux[q] * r, ny = uy[q] * r;
        tri(x, y, x + px, y + py, x + nx, y + ny, c);
        px = nx; py = ny;
    }
}
static void elipse(float x, float y, float rx, float ry, u64 c)   /* circulo deitado no piso */
{
    static const float u[17] = {1,.924f,.707f,.383f,0,-.383f,-.707f,-.924f,-1,-.924f,-.707f,-.383f,0,.383f,.707f,.924f,1};
    int i;
    for (i = 0; i < 16; i++)
        tri(x, y, x + u[i] * rx, y + u[(i + 12) % 16] * ry, x + u[i + 1] * rx, y + u[(i + 13) % 16] * ry, c);
}
static void linha(float ax, float ay, float bx, float by, float e, u64 c)
{
    float dx = bx - ax, dy = by - ay;
    float adx = fabsf(dx), ady = fabsf(dy);
    /* aproximacao barata de comprimento, suficiente para a espessura visual */
    float l = (adx > ady ? adx + ady * 0.375f : ady + adx * 0.375f) + 0.01f;
    float nx = -dy / l * e / 2, ny = dx / l * e / 2;
    tri(ax + nx, ay + ny, ax - nx, ay - ny, bx + nx, by + ny, c);
    tri(ax - nx, ay - ny, bx + nx, by + ny, bx - nx, by - ny, c);
    circ(bx, by, e / 2, c);
}
static void grad(float x, float y, float w, float h, u64 a, u64 b)
{
    float x0 = PX(x), y0 = PY(y), x1 = PX(x + w), y1 = PY(y + h);
    if (x1 < 0 || x0 > 640 || y1 < 0 || y0 > 448) return;
    gsKit_prim_quad_gouraud(gs, x0, y0, x1, y0, x0, y1, x1, y1, 1, a, a, b, b);
}
static void numero(int n, float x, float y, u64 c)
{
    static const u8 seg[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
    int d[3] = { n / 100 % 10, n / 10 % 10, n % 10 }, i;
    for (i = 0; i < 3; i++, x += 20) {
        u8 s = seg[d[i]];
        if (s & 1)  rect(x, y, 15, 4, c);
        if (s & 2)  rect(x + 11, y, 4, 14, c);
        if (s & 4)  rect(x + 11, y + 13, 4, 14, c);
        if (s & 8)  rect(x, y + 23, 15, 4, c);
        if (s & 16) rect(x, y + 13, 4, 14, c);
        if (s & 32) rect(x, y, 4, 14, c);
        if (s & 64) rect(x, y + 12, 15, 4, c);
    }
}
static void texto(const char *s, float x, float y, float t, u64 c);
static void titulo(float x0, float y0, float t, u64 c)
{
    (void)x0;
    /* Logotipo tipografico suave, centralizado; sem letras quadradas 3x5. */
    texto("COMBATE ARENA", 320.0f - (13 * 6.0f * (t * 0.66f)) * 0.5f,
          y0, t * 0.66f, c);
}

#include "cenario.h"
#include "personagem.h"
/* queda: acelera como gravidade, bate no chao, quica de leve e fica caido */
static void morrendo(Fighter *p, int i, float x, float pe)
{
    int t = p->morte, k, fera = kit[i] == LOBO && p->evo;
    float tam = p->evo == 2 ? (fera ? 1.45f : 1.3f) : p->evo ? 1.2f : 1.0f;
    float q = fminf(t / 34.0f, 1.0f), a, impacto = t - 34;
    q *= q;
    if (impacto > 0 && impacto < 16) q -= sinf(impacto / 16.0f * 3.1416f) * 0.09f;
    a = -p->face * (fera ? 3.1416f : 1.5708f) * q;   /* tomba de costas; a fera vira de barriga */
    if (p->ground && impacto > 0) {                  /* poca cresce devagar, sem passar da beirada */
        float w = fminf(6 + impacto * 0.4f, 38), cx = x - p->face * (fera ? 8 : 30);
        float e = cx - w, d = cx + w;
        for (k = 0; k < NPLAT; k++)
            if (fabsf(plat[fase][k][2] - pe) < 1 && x + W / 2 > plat[fase][k][0] && x - W / 2 < plat[fase][k][1]) {
                e = fmaxf(e, plat[fase][k][0]);
                d = fminf(d, plat[fase][k][1]);
                break;
            }
        if (d > e) {
            float m = (e + d) / 2, r = (d - e) / 2;
            elipse(m, pe + 1, r, 2 + r * 0.11f, RGBA(90, 0, 8, 120));
            elipse(m - r * 0.15f, pe + 0.5f, r * 0.65f, 1.5f + r * 0.06f, RGBA(160, 6, 14, 120));
            elipse(m - r * 0.4f, pe, r * 0.18f, 1.0f, RGBA(255, 120, 120, 60));   /* reflexo */
            poca_morte[i].x = m; poca_morte[i].y = pe; poca_morte[i].w = r;
        }
    }
    gcos = cosf(a); gsen = sinf(a); gpx = x; gpy = pe; gsobe = (fera ? 44 : 9) * tam * q;
    girando = 1;
    boneco(p, i, x, pe, 1.0f);
    girando = 0;
    if (p->ground && impacto > 0 && impacto < 24)    /* poeira do impacto */
        for (k = 0; k < 8; k++) {
            float lado = (k & 1) ? 1 : -1, d = 8 + (k / 2) * 11 + impacto * 0.8f;
            circ(x - p->face * 25 + lado * d, pe - 3 - impacto * (k % 3) * 0.3f,
                 3 + impacto * 0.2f, RGBA(190, 165, 140, (int)(90 - impacto * 3.5f)));
        }
}
/* aura da forma 3: atras (frente = 0) e na frente do lutador (frente = 1) */
static void aura3(int i, float x, float pe, int frente)
{
    int r, g, b, k;
    float t = quadro, pulso = sinf(t * 0.15f), cy = pe - 30;
    tema(kit[i], 2, &r, &g, &b);
    if (!frente) {
        circ(x, cy, 46 + pulso * 4, RGBA(r, g, b, 22));                  /* halo */
        circ(x, cy, 32 + pulso * 3, RGBA(r, g, b, 34));
        tri(x - 26, pe, x + 26, pe, x, pe - 130 - pulso * 10, RGBA(r, g, b, 30));  /* pilar */
        for (k = 0; k < 7; k++) {                                        /* labaredas */
            float fx = x - 27 + k * 9, h = 34 + sinf(t * 0.3f + k * 1.9f) * 16;
            tri(fx - 7, pe, fx + 7, pe, fx + sinf(t * 0.2f + k) * 6, pe - h, RGBA(r, g, b, 75));
        }
    }
    for (k = 0; k < 4; k++) {                                            /* esferas em orbita */
        float a = t * 0.09f + k * 1.5708f, s = sinf(a);
        if ((s > 0) != frente) continue;
        float ox_ = x + cosf(a) * 34, oy2 = cy + s * 11;
        circ(ox_ - cosf(a - 1.2f) * 5, oy2, 3, RGBA(r, g, b, 60));
        circ(ox_, oy2, 6, RGBA(r, g, b, 70));
        circ(ox_, oy2, 2.5f, RGB(255, 255, 255));
    }
    if (!frente) return;
    for (k = 0; k < 8; k++) {                                            /* fagulhas subindo */
        float sobe = fmodf(t * 1.8f + k * 13, 90), fx = x + sinf(k * 2.4f + t * 0.05f) * 26;
        rect(fx, pe - sobe, 2.5f, 5, RGBA(r, g, b, (int)(128 - sobe)));
    }
    if ((quadro / 5) % 3 == 0)                                           /* raios */
        for (k = -1; k <= 1; k += 2) {
            float ax = x + k * 18, ay = cy - 25 + (quadro % 17);
            linha(ax, ay, ax + k * 14, ay + 12, 2.5f, RGB(255, 255, 255));
            linha(ax + k * 14, ay + 12, ax + k * 5, ay + 26, 2, RGB(r, g, b));
        }
    circ(x, pe, 4 + fmodf(t, 24), RGBA(r, g, b, 26 - (int)fmodf(t, 24)));  /* onda no chao */
}
/* impactos e poeira: so visual, detectados pela mudanca de vida e de chao */
static struct { float x, y; int t, tipo; } fx[16];
static int hp_ant[2] = { 100, 100 }, chao_ant[2] = { 1, 1 };
/* ---------- sangue: gotas com gravidade que viram manchas no piso ---------- */
#define NGOTA 96
#define NMANCHA 32
static struct { float x, y, vx, vy, r; int vida; } gota[NGOTA];
static struct { float x, y, w; int t; } mancha[NMANCHA];
static int prox_gota = 0, prox_mancha = 0;
static unsigned int semente_sangue = 7;
static float acaso(float a, float b)
{
    semente_sangue = semente_sangue * 1103515245u + 12345u;
    return a + (b - a) * ((semente_sangue >> 16) & 1023) / 1023.0f;
}
static void nova_gota(float x, float y, float vx, float vy, float r)
{
    gota[prox_gota].x = x;   gota[prox_gota].y = y;
    gota[prox_gota].vx = vx; gota[prox_gota].vy = vy;
    gota[prox_gota].r = r;   gota[prox_gota].vida = 90;
    prox_gota = (prox_gota + 1) % NGOTA;
}
static void jorrar(float x, float y, float lado, int n, float forca)
{
    int k;
    for (k = 0; k < n; k++)
        nova_gota(x, y, lado * acaso(0.6f, 4.5f) * forca + acaso(-0.8f, 0.8f),
                  acaso(-5.5f, 0.5f) * forca, acaso(1.1f, 2.8f));
}
static void nova_mancha(float x, float y, float w)
{
    int k;
    for (k = 0; k < NMANCHA; k++)           /* gotas proximas se juntam numa poca */
        if (mancha[k].t && mancha[k].y == y && fabsf(mancha[k].x - x) < mancha[k].w + 3) {
            mancha[k].w = fminf(mancha[k].w + w * 0.2f, fmaxf(mancha[k].w, 18));
            mancha[k].t = 900;
            return;
        }
    mancha[prox_mancha].x = x; mancha[prox_mancha].y = y;
    mancha[prox_mancha].w = w; mancha[prox_mancha].t = 900;
    prox_mancha = (prox_mancha + 1) % NMANCHA;
}
static void limpar_sangue(void)
{
    memset(gota, 0, sizeof gota);
    memset(mancha, 0, sizeof mancha);
    memset(poca_morte, 0, sizeof poca_morte);
}
static void desenhar_manchas(void)
{
    int k;
    for (k = 0; k < NMANCHA; k++)
        if (mancha[k].t) {
            float x = mancha[k].x, y = mancha[k].y, w = mancha[k].w;
            int a = mancha[k].t > 110 ? 110 : mancha[k].t;
            elipse(x, y + 0.5f, w, 1.5f + w * 0.12f, RGBA(95, 0, 8, a));
            elipse(x - w * 0.2f, y, w * 0.5f, 1.0f + w * 0.06f, RGBA(165, 8, 16, a));
            if (k & 1) circ(x + w + 3, y + 1, 1.5f, RGBA(95, 0, 8, a));
            if (!pausado) mancha[k].t--;
        }
}
static void desenhar_gotas(void)            /* move, desenha e gruda no piso */
{
    int k, j;
    for (k = 0; k < NGOTA; k++) {
        float x, y, vx, vy, r;
        if (!gota[k].vida) continue;
        if (!pausado) {
            float antes = gota[k].y;
            gota[k].vy += 0.32f;
            gota[k].vx *= 0.98f;
            gota[k].x += gota[k].vx;
            gota[k].y += gota[k].vy;
            gota[k].vida--;
            for (j = 0; j < NPLAT && gota[k].vy > 0; j++)
                if (antes <= plat[fase][j][2] && gota[k].y >= plat[fase][j][2] &&
                    gota[k].x > plat[fase][j][0] + 3 && gota[k].x < plat[fase][j][1] - 3) {
                    nova_mancha(gota[k].x, plat[fase][j][2], gota[k].r * 2.2f);
                    gota[k].vida = 0;
                    break;
                }
            if (!gota[k].vida) continue;
        }
        x = gota[k].x; y = gota[k].y; vx = gota[k].vx; vy = gota[k].vy; r = gota[k].r;
        {                                   /* rastro afinando atras da gota */
            float l = fabsf(vx) + fabsf(vy) + 0.01f, nx = -vy / l * r, ny = vx / l * r;
            tri(x + nx, y + ny, x - nx, y - ny, x - vx * 2.2f, y - vy * 2.2f, RGBA(125, 0, 10, 105));
        }
        circ(x, y, r, RGBA(175, 6, 18, 125));
    }
}
static void novo_fx(float x, float y, int tipo)
{
    int k;
    for (k = 0; k < 16; k++)
        if (!fx[k].t) { fx[k].x = x; fx[k].y = y; fx[k].tipo = tipo; fx[k].t = 1; return; }
}
static void detectar_fx(void)
{
    int i;
    for (i = 0; i < 2; i++) {
        float x = f[i].x + W / 2;
        int dano = hp_ant[i] - f[i].hp;
        if (dano >= 3 || (dano > 0 && f[i].hp <= 0)) {
            float lado = f[!i].x < f[i].x ? 1 : -1;     /* espirra para longe do agressor */
            float y = f[i].y + H / 2 - 8;
            novo_fx(x, y + 2, 1);
            novo_fx(x, y, lado > 0 ? 2 : 3);            /* nevoa */
            jorrar(x, y, lado, dano >= 10 ? 22 : 8 + dano, dano >= 10 ? 1.15f : 0.9f);
            jorrar(x, y, -lado, 4, 0.5f);
            if (f[i].hp <= 0) {                         /* golpe fatal */
                jorrar(x, y - 6, lado, 26, 1.35f);
                jorrar(x, y - 6, -lado, 10, 0.9f);
            }
        }
        if (!pausado) {
            if (f[i].morte > 0 && f[i].morte < 45 && !(quadro % 3))     /* ferida jorrando */
                jorrar(x - f[i].face * f[i].morte * 0.8f, f[i].y + H - 34 + fminf(f[i].morte, 34) * 0.7f,
                       -f[i].face, 2, 0.55f);
            else if (f[i].hp > 0 && f[i].hp < 30 && !(quadro % 16))     /* ferido pinga */
                nova_gota(x + acaso(-7, 7), f[i].y + H / 2, f[i].vx * 0.2f, 0, 1.6f);
        }
        if (!f[i].morte && poca_morte[i].w > 0) {       /* a poca fica depois que renasce */
            nova_mancha(poca_morte[i].x, poca_morte[i].y, poca_morte[i].w);
            poca_morte[i].w = 0;
        }
        if (f[i].ground && !chao_ant[i]) novo_fx(x, f[i].y + H, 0);
        if (f[i].ground && fabsf(f[i].vx) > 2 && !(quadro % 9)) novo_fx(x - f[i].face * 10, f[i].y + H, 0);
        hp_ant[i] = f[i].hp; chao_ant[i] = f[i].ground;
    }
}
static void desenhar_fx(void)
{
    int k, j;
    for (k = 0; k < 16; k++) {
        int t = fx[k].t;
        float x = fx[k].x, y = fx[k].y;
        if (!t) continue;
        if (!fx[k].tipo) {                              /* poeira */
            for (j = -1; j <= 1; j += 2)
                circ(x + j * (6 + t * 1.4f), y - 3 - t * 0.3f, 3 + t * 0.35f, RGBA(215, 200, 175, 80 - t * 5));
        } else if (fx[k].tipo >= 2) {                   /* nevoa vermelha */
            float lado = fx[k].tipo == 2 ? 1 : -1;
            for (j = 0; j < 4; j++)
                circ(x + lado * t * (1.2f + j * 0.7f), y + (j - 1.5f) * t * 0.7f,
                     3 + t * 0.5f + j % 2 * 2, RGBA(160, 0, 14, 64 - t * 4));
        } else {                                        /* impacto: clarao, anel e riscos */
            if (t < 6) circ(x, y, 22 - t * 2, RGBA(255, 250, 220, 110 - t * 16));
            for (j = 0; j < 8; j++) {
                float a = j * 0.785f + 0.3f, r = 8 + t * 4, l = 22 - t;
                linha(x + cosf(a) * r, y + sinf(a) * r, x + cosf(a) * (r + l), y + sinf(a) * (r + l),
                      j & 1 ? 2 : 3.5f, RGBA(255, j & 1 ? 180 : 240, 90, 128 - t * 8));
            }
        }
        if (!pausado && ++fx[k].t > 15) fx[k].t = 0;
    }
}
static void atmosfera(void)                             /* particulas no ar e vinheta */
{
    int k;
    u64 borda = RGBA(0, 0, 10, 85), nada = RGBA(0, 0, 10, 0);
    for (k = 0; k < 18; k++) {
        float x = fmodf(k * 131 + quadro * (fase == 1 ? 2.2f : 0.5f), 660) - 10;
        float y = fmodf(k * 71 + (fase == 2 ? 0 : quadro * 0.4f), 430) + sinf(quadro * 0.03f + k) * 12;
        if (fase == 0) rect(x, y, 4, 3, RGBA(255, 190, 210, 80));            /* petalas */
        else if (fase == 1) rect(x, y, 7, 1.5f, RGBA(255, 215, 160, 60));    /* areia */
        else circ(x, y, 2, RGBA(170, 255, 140, 40 + (int)(sinf(quadro * 0.1f + k) * 35)));
    }
    grad(0, 0, 640, 70, borda, nada);
    grad(0, 378, 640, 70, nada, borda);
    gsKit_prim_quad_gouraud(gs, 0, 0, 80, 0, 0, 448, 80, 448, 1, borda, nada, borda, nada);
    gsKit_prim_quad_gouraud(gs, 560, 0, 640, 0, 560, 448, 640, 448, 1, nada, borda, nada, borda);
}
static void lutador(Fighter *p, int i)
{
    float x = p->x + W / 2, pe = p->y + H;
    {                                                   /* sombra no piso abaixo, ate no ar */
        float chao = 1000;
        int k;
        for (k = 0; k < NPLAT; k++)
            if (x > plat[fase][k][0] && x < plat[fase][k][1] && plat[fase][k][2] >= pe - 2 &&
                plat[fase][k][2] < chao) chao = plat[fase][k][2];
        if (chao < 1000) {
            float m = fmaxf(1.0f - (chao - pe) / 220.0f, 0.3f);
            float larg = kit[i] == LOBO && p->evo ? 1.9f : 1.0f;   /* lobo de quatro e comprido */
            elipse(x, chao, 24 * m * larg, 7 * m, RGBA(0, 0, 0, 30));
            elipse(x, chao, 17 * m * larg, 4.5f * m, RGBA(0, 0, 0, 55));
        }
    }
    if ((p->dodge & 4) && !p->trans) return;            /* pisca ao esquivar */
    if (p->morte) { morrendo(p, i, x, pe); return; }
    if (kit[i] == NINJA && p->evo == 2) {             /* clone de sombra */
        sombra = 1;
        boneco(p, i, x - p->face * 34, pe, 1.0f);
        sombra = 0;
    }
    if (p->evo == 2) aura3(i, x, pe, 0);
    if (kit[i] == BRUXA && p->evo && !p->ground && !p->morte) {      /* vassoura */
        linha(x - 26 * p->face, pe - 12, x + 28 * p->face, pe - 20, 4, RGB(140, 90, 45));
        tri(x - 22 * p->face, pe - 13, x - 46 * p->face, pe - 20, x - 46 * p->face, pe - 2, RGB(215, 170, 70));
    }
    boneco(p, i, x, pe, 1.0f);
    if (p->evo == 2) aura3(i, x, pe, 1);
    if (p->trans && p->trans <= TRANS / 2 && p->evo == 2) {     /* explosao ao virar forma 3 */
        int t = TRANS / 2 - p->trans, r, gg, b, k;
        tema(kit[i], 2, &r, &gg, &b);
        if (t < 8) circ(x, pe - 30, 20 + t * 14, RGBA(255, 255, 255, 100 - t * 12));
        for (k = 0; k < 16; k++) {
            float a = k * 0.3927f, d = 20 + t * 7;
            linha(x + cosf(a) * d, pe - 30 + sinf(a) * d, x + cosf(a) * (d + 30),
                  pe - 30 + sinf(a) * (d + 30), 4, RGBA(r, gg, b, 120 - t * 4));
        }
    }
}
#define TINTA_HUD RGB(22, 14, 30)
/* icones do HUD, centrados em (x,y) */
static void ic_coracao(float x, float y, u64 c)
{
    circ(x - 3, y - 2, 4, c); circ(x + 3, y - 2, 4, c);
    tri(x - 7, y - 1, x + 7, y - 1, x, y + 7, c);
}
static void ic_vida(float x, float y)        /* cruz: saude */
{
    rect(x - 7, y - 7, 14, 14, RGB(235, 235, 240));
    rect(x - 2, y - 5, 4, 10, RGB(220, 40, 45)); rect(x - 5, y - 2, 10, 4, RGB(220, 40, 45));
}
static void ic_raio(float x, float y, u64 c)  /* transformacao */
{
    tri(x + 2, y - 8, x - 5, y + 2, x + 1, y + 1, c);
    tri(x - 2, y + 8, x + 5, y - 2, x - 1, y - 1, c);
}
static void ic_escudo(float x, float y, u64 c)
{
    rect(x - 6, y - 6, 12, 6, c);
    tri(x - 6, y, x + 6, y, x, y + 7, c);
}
static void ic_estrela(float x, float y, u64 c)
{
    int k;
    for (k = 0; k < 5; k++) {
        float a = -1.5708f + k * 1.2566f;
        tri(x + cosf(a) * 8, y + sinf(a) * 8, x + cosf(a + 1.5708f) * 3, y + sinf(a + 1.5708f) * 3,
            x + cosf(a - 1.5708f) * 3, y + sinf(a - 1.5708f) * 3, c);
    }
}
static void barra_hud(float x, float y, float w, float h, float v, u64 c)
{
    float preenchido;
    int k;
    v = fminf(fmaxf(v, 0), 1);
    preenchido = w * v;
    /* moldura chanfrada, fundo escuro e preenchimento com brilho superior */
    rect(x - 2, y - 2, w + 4, h + 4, RGB(8, 8, 20));
    rect(x - 1, y - 1, w + 2, h + 2, RGB(95, 100, 125));
    rect(x, y, w, h, RGB(28, 30, 44));
    if (preenchido > 0.5f) {
        grad(x, y, preenchido, h, c, RGBA(255, 255, 255, 125));
        rect(x, y, preenchido, h * 0.28f, RGBA(255, 255, 255, 65));
        rect(x, y + h - 1, preenchido, 1, RGBA(0, 0, 0, 90));
    }
    /* divisorias discretas ajudam a ler o nivel da barra */
    for (k = 1; k < 4; k++)
        rect(x + w * k * 0.25f, y + 1, 1, h - 2, RGBA(8, 8, 18, 95));
}
static void painel(Fighter *p, int i)
{
    float x = i ? 380 : 30;
    u64 cor = i ? RGB(60, 130, 255) : RGB(240, 75, 60);
    int k, hp = p->hp, n = 0, humano = i == 0 || jogadores == 2;
    float energia = p->evo == 2 ? 1.0f : p->barra / 100.0f;
    char num[4];

    static const char *nomes[NKIT] = { "BRUCE", "COWBOY", "VAMPIRO", "CHAPOLIN", "NINJA", "LOBISOMEM", "BRUXA" };
    /* painel metalico com borda dupla e luz na borda superior */
    rect(x - 3, 345, 236, 91, RGB(5, 6, 18));
    rect(x - 1, 347, 232, 87, RGB(75, 82, 112));
    grad(x, 348, 230, 86, RGBA(24, 27, 48, 112), RGBA(8, 9, 25, 108));
    rect(x + 2, 349, 226, 1, RGBA(255, 255, 255, 85));
    rect(x, 348, 230, 3, cor);
    rect(x + 5, 355, 54, 54, TINTA_HUD);                /* retrato */
    texto(nomes[kit[i]], x + 66, 350, 1.7f, RGB(245, 240, 255));
    rect(x + 7, 357, 50, 50, cor);
    grad(x + 10, 360, 44, 44, RGB(60, 50, 90), RGB(30, 24, 50));
    retrato(x + 32, 387, 1.15f, kit[i], i, p->evo);
    rect(x + 45, 395, 14, 15, TINTA_HUD);               /* forma atual */
    texto(p->evo == 2 ? "3" : p->evo ? "2" : "1", x + 49, 397.5f, 2,
          p->evo == 2 ? RGB(130, 240, 255) : p->evo ? RGB(255, 205, 50) : RGB(255, 255, 255));
    for (k = 0; k < 3; k++)                             /* coracoes: vidas */
        ic_coracao(x + 14 + k * 18, 421, k < p->vidas ? RGB(240, 50, 65) : RGB(70, 60, 80));

    ic_vida(x + 73, 364);
    barra_hud(x + 86, 358, 98, 12, hp / 100.0f, hp > 30 ? RGB(80, 220, 90) : RGB(235, 60, 50));
    {                                                   /* rastro do dano na barra */
        static float atraso[2] = { 100, 100 };
        if (atraso[i] < hp) atraso[i] = hp;
        else if (atraso[i] > hp && !pausado) atraso[i] -= 0.6f;
        if (atraso[i] > hp)
            rect(x + 86 + 0.98f * hp, 358, 0.98f * (atraso[i] - hp), 12, RGB(255, 225, 150));
    }
    if (hp >= 100) num[n++] = '1';
    if (hp >= 10) num[n++] = '0' + hp / 10 % 10;
    num[n++] = '0' + hp % 10;
    num[n] = 0;
    texto(num, x + 190, 357, 2, RGB(255, 255, 255));

    ic_raio(x + 73, 383, RGB(255, 210, 40));
    barra_hud(x + 86, 379, 98, 9, energia,
              p->barra >= 100 && (quadro & 8) ? RGB(255, 255, 255) : RGB(255, 200, 40));
    ic_escudo(x + 73, 400, RGB(110, 200, 255));
    barra_hud(x + 86, 397, 98, 7, p->guarda / 100.0f, RGB(90, 180, 255));
    if (kit[i] == COVEIRO || kit[i] == HEROI || kit[i] == NINJA ||
        kit[i] == LOBO || kit[i] == BRUXA) {             /* super */
        ic_estrela(x + 73, 418, RGB(200, 130, 255));
        barra_hud(x + 86, 415, 98, 7, p->super / 100.0f, RGB(185, 100, 255));
        if (p->evo == 2 && p->super >= 100 && (quadro & 16) && humano)  /* so na forma 3 */
            {
            if (kit[i] == COVEIRO) texto("R2 SUPER", x + 68, 325, 3, RGB(215, 160, 255));
            else if (kit[i] == NINJA) texto("R2 CORTES", x + 68, 325, 3, RGB(215, 160, 255));
            else if (kit[i] == LOBO) texto("R2 UIVO", x + 68, 325, 3, RGB(215, 160, 255));
            else if (kit[i] == BRUXA) texto("R2 CAVEIRAS", x + 40, 325, 3, RGB(215, 160, 255));
            else texto("R2 CORNETA PARALISADORA", x, 328, 1.8f, RGB(215, 160, 255));
        }
    }
    if (p->barra >= 100 && p->evo < 2 && (quadro & 16) && humano && !p->trans)
        texto("APERTE R1", x + 68, 325, 3, RGB(255, 230, 90));
    rect(x + 65, 374, 157, 1, RGBA(180, 190, 230, 35));
    rect(x + 65, 410, 157, 1, RGBA(180, 190, 230, 35));
}
static void camera_tela(void) { camx = 320; camy = 240; cz = 1; }

/* segue os dois lutadores, afastando quando eles se separam */
static void seguir(void)
{
    float x[2], y[2], z, zy, tx, ty, v = 0.09f;
    int i;
    for (i = 0; i < 2; i++) {
        x[i] = fminf(fmaxf(f[i].x + W / 2, 0), MUNDO);
        y[i] = fminf(fmaxf(f[i].y + H / 2, -60), 430);
    }
    z = 640 / (fabsf(x[1] - x[0]) + 270);
    zy = 330 / (fabsf(y[1] - y[0]) + 190);
    z = fminf(fmaxf(fminf(z, zy), 0.52f), 1.3f);
    tx = (x[0] + x[1]) / 2;
    ty = (y[0] + y[1]) / 2 - 20 / z;
    cz += (z - cz) * v;
    tx = fminf(fmaxf(tx, 320 / cz), MUNDO - 320 / cz);
    camx += (tx - camx) * v;
    camy += (ty - camy) * v;
}

/* transformacao: efeitos em volta do lutador, sem parar a luta nem mexer na camera */
static void escrito_mundo(const char *s, float x, float y, float t, u64 c)
{
    int n = 0;
    while (s[n]) n++;
    x -= (n * 4 - 1) * t / 2;
    texto(s, x + 1.5f, y + 1.5f, t, TINTA_HUD);
    texto(s, x, y, t, c);
}
static void evolucao(int i)
{
    Fighter *p = &f[i];
    int k, j, t = TRANS - p->trans, depois = p->trans <= TRANS / 2;
    int nivel = p->evo + !depois;
    float x = p->x + W / 2, y = p->y + H / 2, pe = p->y + H, larg, d;
    int r, g, b;
    tema(kit[i], nivel, &r, &g, &b);                     /* a cor da transformacao que esta chegando */

    larg = depois ? p->trans * 1.3f : t * 1.3f;     /* coluna de luz */
    for (k = 1; k <= 3; k++)
        rect(x - larg * k / 3, pe - 150, larg * k * 2 / 3, 150, RGBA(r, g, b, 28));
    for (k = 0; k < 2; k++) {                       /* aneis nos pes */
        float a = fmodf(t * 2.0f + k * 24, 48);
        for (j = 0; j < 16; j++) {
            float u = j * 0.3927f;
            linha(x + cosf(u) * a, pe + sinf(u) * a * .25f,
                  x + cosf(u + .39f) * a, pe + sinf(u + .39f) * a * .25f, 2,
                  RGBA(r, g, b, (int)(120 - a * 2)));
        }
    }
    boneco(p, i, x, pe, 1.0f);
    for (k = 0; k < 14; k++) {                      /* particulas entram e depois saem */
        float u = k * 0.449f + t * 0.05f;
        d = depois ? (TRANS / 2 - p->trans) * 3.0f + 8 : (p->trans - TRANS / 2) * 2.0f + 10;
        circ(x + cosf(u) * d, y + sinf(u) * d, 2.0f, RGB(r, g, b));
    }
    d = p->trans - TRANS / 2; if (d < 0) d = -d;
    if (d < 7) circ(x, y, 26 + (7 - d) * 3, RGBA(255, 255, 255, (int)(7 - d) * 15));
    if (depois) {
        escrito_mundo(nivel == 2 ? "FORMA 3" : "FORMA 2", x, pe - 98, 3, RGB(r, g, b));
        escrito_mundo(kit[i] == COWBOY ? (nivel == 2 ? "CALIBRE 12" : "RAJADA DE 3")
                      : kit[i] == COVEIRO ? (nivel == 2 ? "MAIS MORCEGOS" : "DASH RAPIDO")
                      : kit[i] == LOBO ? (nivel == 2 ? "FERA ALFA" : "VIROU LOBO")
                      : kit[i] == BRUXA ? (nivel == 2 ? "DUAS POCOES" : "VASSOURA")
                      : kit[i] == NINJA ? (nivel == 2 ? "CLONE SOMBRA" : "TELEPORTE")
                      : kit[i] == HEROI ? (nivel == 2 ? "MARRETA MESTRA" : "MAIS ALCANCE")
                                      : (nivel == 2 ? "SUPER PODER" : "BOLA TELEGUIADA"), x, pe - 80, 2,
                      RGB(255, 255, 255));
    }
}

static void morcego(float x, float y, float fase_asa, int i)
{
    float a = sinf(fase_asa) * 7;
    u64 asa = RGB(48, 26, 66), olho = i ? RGB(110, 220, 255) : RGB(255, 80, 70);
    int k;
    circ(x, y, 13, i ? RGBA(90, 140, 255, 30) : RGBA(255, 70, 90, 30));
    for (k = -1; k <= 1; k += 2) {
        tri(x, y - 2, x + k * 18, y - 6 - a, x + k * 6, y + 4, asa);
        tri(x + k * 18, y - 6 - a, x + k * 13, y + 3 - a * .5f, x + k * 6, y + 4, asa);
        tri(x + k * 2, y - 4, x + k * 6, y - 11, x + k * 6, y - 2, asa);       /* orelhas */
        circ(x + k * 2.5f, y - 1, 1.5f, olho);
    }
    circ(x, y + 1, 5, asa);
    circ(x - 2.5f, y - 1, 1.5f, olho); circ(x + 2.5f, y - 1, 1.5f, olho);
}

static void desenhar(void)
{
    int i, k;
    quadro++;
    ox = oy = 0;
    seguir();
    if (tremor) { tremor--; ox = (quadro & 1 ? 1 : -1) * tremor * 0.6f; oy = (quadro & 2 ? 1 : -1) * tremor * 0.3f; }
    cenario();
    for (i = 0; i < NPLAT; i++) {
        const float *pl = plat[fase][i];
        if (fase == 1) { if (i) andar(pl[0], pl[1], pl[2]); }
        else if (fase == 2) { if (i) laje(pl[0], pl[1], pl[2]); }
        else ilha(pl[0], pl[1], pl[2], i ? 40 : 110);
    }
    detectar_fx();
    desenhar_manchas();
    for (i = 0; i < 2; i++) lutador(&f[i], i);
    for (i = 0; i < 2; i++) {                           /* marca de quem e quem */
        float x = f[i].x + W / 2, y = f[i].y - 30 - f[i].evo * 6;
        if (!f[i].trans && !f[i].morte)
            tri(x - 6, y, x + 6, y, x, y + 7, i ? RGB(60, 140, 255) : RGB(240, 75, 60));
        for (k = 0; k < 6; k++)
            if (f[i].bala[k].vida) {
                float bx = f[i].bala[k].x, by = f[i].bala[k].y;
                float vx = f[i].bala[k].vx, vy = f[i].bala[k].vy;
                if (kit[i] == NINJA) {                  /* shuriken girando */
                    float an = quadro * 0.5f, c = cosf(an) * 8, s = sinf(an) * 8;
                    linha(bx - c, by - s, bx + c, by + s, 3, RGB(190, 195, 215));
                    linha(bx + s, by - c, bx - s, by + c, 3, RGB(190, 195, 215));
                    circ(bx, by, 2, TINTA_HUD);
                } else if (kit[i] == COWBOY) {
                    linha(bx - vx * 2, by - vy * 2, bx, by, 3, RGBA(255, 240, 180, 70));
                    circ(bx, by, f[i].evo == 2 ? 3 : 4, RGB(255, 230, 90));
                } else if (kit[i] == LUTADOR) {         /* poder de energia */
                    float r = f[i].bala[k].peso > 1 ? 17 : 7;
                    int cr = i ? 90 : 255, cg = i ? 190 : 130, cb = i ? 255 : 60;
                    if (f[i].bala[k].teleg) { cr = 255; cg = 90; cb = 205; }      /* bola teleguiada: rosa */
                    for (int j = 3; j > 0; j--) {
                        circ(bx - vx * j, by - vy * j, r * (1 - j * 0.18f), RGBA(cr, cg, cb, 40));
                    }
                    circ(bx, by, r + 4 + sinf(quadro * 0.7f) * 2, RGBA(cr, cg, cb, 60));
                    circ(bx, by, r, RGB(cr, cg, cb));
                    circ(bx, by, r * 0.55f, RGB(255, 255, 235));
                }
            }
        for (k = 0; k < 18; k++) {                      /* revoada ondulante do Vampiro */
            if (f[i].morcego[k].vida && !f[i].morcego[k].espera) {
                float mx = f[i].morcego[k].x, my = f[i].morcego[k].y;
                /* brilho roxo discreto e rastro curto para dar sensacao de movimento */
                circ(mx - f[i].morcego[k].vx * 1.4f, my, 7, RGBA(150, 65, 220, 32));
                circ(mx, my, 5, RGBA(190, 100, 255, 45));
                morcego(mx, my, quadro * 0.6f + k, i);
            }
        }
        for (k = 0; k < 2; k++) {                       /* pocoes e pocas */
            if (f[i].poca[k].vida) {
                float px = f[i].poca[k].x, py = f[i].poca[k].y;
                rect(px - 32, py - 4, 64, 5, RGBA(90, 230, 70, 95));
                for (int j = 0; j < 4; j++)
                    circ(px - 24 + j * 16, py - 4 - (quadro + j * 11) % 18, 3, RGBA(140, 255, 110, 70));
            }
            if (f[i].pocao[k].vida) {
                float px = f[i].pocao[k].x, py = f[i].pocao[k].y;
                circ(px, py, 9, RGBA(120, 255, 90, 50)); circ(px, py, 6, RGB(100, 220, 70));
                rect(px - 2, py - 11, 4, 6, RGB(215, 225, 235));
            }
        }
        for (k = 0; k < 8; k++)
            if (f[i].cav[k].vida) {
                circ(f[i].cav[k].x, f[i].cav[k].y - 12, 8, RGBA(190, 90, 255, 55));
                caveira(f[i].cav[k].x, f[i].cav[k].y, 10);
            }
        if (f[i].uivo)                                  /* ondas do uivo */
            for (k = 0; k < 24; k++) {
                float an = k * 0.2618f, r = (30 - f[i].uivo) * 7;
                float cx = f[i].x + W / 2, cy = f[i].y + 10;
                linha(cx + cosf(an) * r, cy + sinf(an) * r, cx + cosf(an + .26f) * r,
                      cy + sinf(an + .26f) * r, 4, RGBA(220, 225, 255, 100));
            }
        if (f[i].cortes) {                              /* super do ninja: cortes */
            float x = f[!i].x + W / 2, y = f[!i].y + H / 2;
            float an = (f[i].cortes / 9) * 2.1f, dx = cosf(an) * 150, dy = sinf(an) * 90;
            linha(x - dx, y - dy, x + dx, y + dy, 9, RGBA(120, 255, 220, 60));
            linha(x - dx, y - dy, x + dx, y + dy, 2.5f, RGB(255, 255, 255));
        }
        if (f[i].soando && f[i].soando <= 16) {         /* ondas do megafone */
            float x = f[i].x + W / 2 + f[i].face * 30, y = f[i].y + 14;
            for (k = 0; k < 3; k++) {
                float r = (16 - f[i].soando) * 11 + k * 22 + f[i].evo * 10;
                for (int j = -4; j < 4; j++)
                    linha(x + f[i].face * cosf(j * .15f) * r, y + sinf(j * .15f) * r,
                          x + f[i].face * cosf((j + 1) * .15f) * r, y + sinf((j + 1) * .15f) * r,
                          3, RGBA(140, 250, 230, 100));
            }
        }
        if (f[i].paralisado)                            /* estrelas girando */
            for (k = 0; k < 4; k++) {
                float a = quadro * 0.15f + k * 1.571f;
                circ(f[i].x + W / 2 + cosf(a) * 18, f[i].y - 8 + sinf(a) * 6, 3,
                     RGB(140, 250, 230));
            }
    }
    for (i = 0; i < 48; i++)
        if (fa[i].vida) {
            fa[i].vida--;
            linha(fa[i].x, fa[i].y, fa[i].x + fa[i].vx * 2, fa[i].y + fa[i].vy * 2, 3,
                  RGB(255, 230, 120));
            fa[i].x += fa[i].vx; fa[i].y += fa[i].vy;
        }
    desenhar_gotas();
    desenhar_fx();
    for (i = 0; i < 2; i++) if (f[i].trans) evolucao(i);
    ox = oy = 0;
    {                                                   /* daqui em diante: tela fixa */
        float sx = camx, sy = camy, sz = cz;
        camera_tela();
        atmosfera();
        for (i = 0; i < 2; i++) {                       /* seta para quem saiu da tela */
            float x = (f[i].x + W / 2 - sx) * sz + 320, y = (f[i].y + H / 2 - sy) * sz + 240;
            if (x < 0 || x > 640 || y < 0) {
                float ax = fminf(fmaxf(x, 18), 622), ay = fminf(fmaxf(y, 60), 340);
                circ(ax, ay, 13, TINTA_HUD);
                circ(ax, ay, 10, i ? RGB(60, 140, 255) : RGB(240, 75, 60));
            }
        }
        for (i = 0; i < 2; i++) painel(&f[i], i);
        if (vencedor >= 0) {
            rect(0, 0, 640, 448, RGBA(0, 0, 0, 70));
            {   /* mostra o nome de quem venceu, sobre uma faixa da cor do time */
                static const char *vence[NKIT] = { "LUTADOR VENCEU", "COWBOY VENCEU",
                                                   "VAMPIRO VENCEU", "CHAPOLIN VENCEU",
                                                   "NINJA VENCEU",
                                                   "LOBISOMEM VENCEU", "BRUXA VENCEU" };
                const char *s = vence[kit[vencedor]];
                float tx = 320 - (strlen(s) * 6 - 0.3f) * 5 / 2;
                rect(0, 72, 640, 52, vencedor ? RGBA(40, 90, 200, 90) : RGBA(200, 50, 45, 90));
                texto(s, tx + 3, 83, 5, TINTA_HUD);
                texto(s, tx, 80, 5, RGB(255, 205, 50));
            }
            cz = 1.8f; camx = f[vencedor].x + W / 2; camy = f[vencedor].y + 10;
            lutador(&f[vencedor], vencedor);
        }
        camx = sx; camy = sy; cz = sz;
    }
}
