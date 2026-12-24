#include "fundo.h"
#include "font_atlas.h"
#define RGBA(r,g,b,a) GS_SETREG_RGBAQ(r,g,b,a,0x00)

static GSTEXTURE tfundo, tfaroeste, tnuvem, tfonte;
static int quadro = 0, tremor = 0;
static float ox = 0, oy = 0;            /* tremor da tela */
static float camx = 320, camy = 240, cz = 1;   /* camera; (320,240,1) = tela */
#define PX(x) (((x) - camx) * cz + 320 + ox)
#define PY(y) (((y) - camy) * cz + 240 + oy)
static struct { float x, y, vx, vy; int vida; } fa[48];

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
static void rect(float x, float y, float w, float h, u64 c)
{
    float a = PX(x), b = PY(y), d = PX(x + w), e = PY(y + h);
    if (d < 0 || a > 640 || e < 0 || b > 448) return;
    gsKit_prim_sprite(gs, a, b, d, e, 1, c);
}
static void tri(float ax, float ay, float bx, float by, float cx, float cy, u64 c)
{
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
    int i, step = r * cz > 14 ? 1 : r * cz > 3 ? 2 : 4;
    float px = r, py = 0;
    for (i = step; i <= 24; i += step) {
        int q = i & 23;
        float nx = ux[q] * r, ny = uy[q] * r;
        tri(x, y, x + px, y + py, x + nx, y + ny, c);
        px = nx; py = ny;
    }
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
    texto("CHAPOLIN", 320.0f - (8 * 6.0f * (t * 0.66f)) * 0.5f,
          y0, t * 0.66f, c);
}

#include "cenario.h"
#include "personagem.h"
static void lutador(Fighter *p, int i)
{
    float x = p->x + W / 2, pe = p->y + H;
    if (p->ground) {                                    /* sombra */
        circ(x - 6, pe, 6, RGBA(0, 0, 0, 30)); circ(x + 6, pe, 6, RGBA(0, 0, 0, 30));
        rect(x - 13, pe - 2, 26, 4, RGBA(0, 0, 0, 55));
    }
    if ((p->dodge & 4) && !p->trans) return;            /* pisca ao esquivar */
    boneco(p, i, x, pe, 1.0f);
}
#define TINTA_HUD RGB(22, 14, 30)
static void painel(Fighter *p, int i)
{
    float x = i ? 400 : 40;
    u64 cor = i ? RGB(60, 130, 255) : RGB(240, 75, 60);
    int k, cheio = (p->evo == 2 ? 100 : p->barra) / 5;
    int quente = p->hp * 255 / 100;

    grad(x, 366, 200, 66, RGBA(10, 10, 30, 110), RGBA(10, 10, 30, 70));
    rect(x, 366, 200, 3, cor);
    rect(x + 6, 373, 54, 54, TINTA_HUD);                /* retrato quadrado */
    rect(x + 8, 375, 50, 50, cor);
    grad(x + 11, 378, 44, 44, RGB(60, 50, 90), RGB(30, 24, 50));
    retrato(x + 33, 405, 1.15f, kit[i], i, p->evo);
    rect(x + 46, 413, 14, 15, TINTA_HUD);                /* forma atual */
    texto(p->evo == 2 ? "3" : p->evo ? "2" : "1", x + 50, 415.5f, 2,
          p->evo == 2 ? RGB(130, 240, 255) : p->evo ? RGB(255, 205, 50) : RGB(255, 255, 255));
    if (p->barra >= 100 && p->evo < 2 && (quadro & 16) && (i == 0 || jogadores == 2) && !p->trans)
        texto("APERTE R1", x + 68, 351, 3, RGB(255, 230, 90));
    if (kit[i] == COVEIRO || kit[i] == HEROI) {      /* barra do super */
        rect(x + 68, 426, 119, 4, RGB(55, 55, 70));
        rect(x + 68, 426, p->super * 1.19f, 4, RGB(185, 100, 255));
        if (p->super >= 100 && (quadro & 16) && (i == 0 || jogadores == 2))
            texto(kit[i] == COVEIRO ? "R2 SUPER" : "R2 GRITO", x + 68, 337, 3, RGB(215, 160, 255));
    }
    numero(p->hp, x + 68, 376, RGB(255, quente, quente));
    rect(x + 68, 406, 119, 5, RGB(55, 55, 70));   /* barra de vida */
    rect(x + 68, 406, p->hp * 1.19f, 5, p->hp > 30 ? RGB(80, 220, 90) : RGB(235, 60, 50));
    for (k = 0; k < p->vidas; k++) {            /* coracoes */
        float hx = x + 140 + k * 19;
        circ(hx - 3, 384, 4, cor); circ(hx + 3, 384, 4, cor);
        tri(hx - 7, 385, hx + 7, 385, hx, 394, cor);
    }
    for (k = 0; k < 20; k++)
        rect(x + 68 + k * 6, 414, 5, 10, k >= cheio ? RGB(55, 55, 70) :
             (p->barra >= 100 && (quadro & 8)) ? RGB(255, 255, 255) : RGB(255, 200, 40));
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
    tema(kit[i], p->evo + 1, &r, &g, &b);                /* a cor da transformacao que esta chegando */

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
        else ilha(pl[0], pl[1], pl[2], i ? 40 : 110);
    }
    for (i = 0; i < 2; i++) lutador(&f[i], i);
    for (i = 0; i < 2; i++) {                           /* marca de quem e quem */
        float x = f[i].x + W / 2, y = f[i].y - 30 - f[i].evo * 6;
        if (!f[i].trans)
            tri(x - 6, y, x + 6, y, x, y + 7, i ? RGB(60, 140, 255) : RGB(240, 75, 60));
        for (k = 0; k < 6; k++)
            if (f[i].bala[k].vida) {
                float bx = f[i].bala[k].x, by = f[i].bala[k].y;
                float vx = f[i].bala[k].vx, vy = f[i].bala[k].vy;
                if (kit[i] == COWBOY) {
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
        if (f[i].defendendo) {                          /* escudo: encolhe com a guarda */
            float r = 16 + f[i].guarda * 0.2f, x = f[i].x + W / 2, y = f[i].y + H / 2 - 4;
            u64 c = i ? RGBA(90, 180, 255, 55) : RGBA(255, 110, 90, 55);
            circ(x, y, r, c);
            for (k = 0; k < 24; k++) {
                float a = k * 0.2618f;
                linha(x + cosf(a) * r, y + sinf(a) * r, x + cosf(a + .262f) * r,
                      y + sinf(a + .262f) * r, 2, RGBA(235, 250, 255, 110));
            }
        }
    }
    for (i = 0; i < 48; i++)
        if (fa[i].vida) {
            fa[i].vida--;
            linha(fa[i].x, fa[i].y, fa[i].x + fa[i].vx * 2, fa[i].y + fa[i].vy * 2, 3,
                  RGB(255, 230, 120));
            fa[i].x += fa[i].vx; fa[i].y += fa[i].vy;
        }
    for (i = 0; i < 2; i++) if (f[i].trans) evolucao(i);
    ox = oy = 0;
    {                                                   /* daqui em diante: tela fixa */
        float sx = camx, sy = camy, sz = cz;
        camera_tela();
        for (i = 0; i < 2; i++) {                       /* seta para quem saiu da tela */
            float x = (f[i].x + W / 2 - sx) * sz + 320, y = (f[i].y + H / 2 - sy) * sz + 240;
            if (x < 0 || x > 640 || y < 0) {
                float ax = fminf(fmaxf(x, 18), 622), ay = fminf(fmaxf(y, 60), 340);
                circ(ax, ay, 13, TINTA_HUD);
                circ(ax, ay, 10, i ? RGB(60, 140, 255) : RGB(240, 75, 60));
            }
        }
        titulo(254, 16, 6, RGB(40, 15, 35));
        titulo(251, 13, 6, RGB(255, 205, 50));
        for (i = 0; i < 2; i++) painel(&f[i], i);
        if (vencedor >= 0) {
            rect(0, 0, 640, 448, RGBA(0, 0, 0, 70));
            {   /* mostra o nome de quem venceu, sobre uma faixa da cor do time */
                static const char *vence[NKIT] = { "LUTADOR VENCEU", "COWBOY VENCEU",
                                                   "VAMPIRO VENCEU", "CHAPOLIN VENCEU" };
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
