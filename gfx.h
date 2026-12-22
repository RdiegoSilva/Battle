#include "fundo.h"
#define RGBA(r,g,b,a) GS_SETREG_RGBAQ(r,g,b,a,0x00)

static GSTEXTURE tfundo, tnuvem;
static int quadro = 0, tremor = 0;
static float ox = 0, oy = 0;            /* tremor da tela */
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
    tex_init(&tnuvem, 256, 64, nuvem_pix);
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
    gsKit_prim_sprite(gs, x + ox, y + oy, x + w + ox, y + h + oy, 1, c);
}
static void tri(float ax, float ay, float bx, float by, float cx, float cy, u64 c)
{
    gsKit_prim_triangle(gs, ax + ox, ay + oy, bx + ox, by + oy, cx + ox, cy + oy, 1, c);
}
static void circ(float x, float y, float r, u64 c)
{
    int i;
    float px = r, py = 0;
    for (i = 1; i <= 12; i++) {
        float nx = cosf(i * 0.5236f) * r, ny = sinf(i * 0.5236f) * r;
        tri(x, y, x + px, y + py, x + nx, y + ny, c);
        px = nx; py = ny;
    }
}
static void linha(float ax, float ay, float bx, float by, float e, u64 c)
{
    float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy) + 0.01f;
    float nx = -dy / l * e / 2, ny = dx / l * e / 2;
    tri(ax + nx, ay + ny, ax - nx, ay - ny, bx + nx, by + ny, c);
    tri(ax - nx, ay - ny, bx + nx, by + ny, bx - nx, by - ny, c);
    circ(bx, by, e / 2, c);
}
static void grad(float x, float y, float w, float h, u64 a, u64 b)
{
    gsKit_prim_quad_gouraud(gs, x+ox, y+oy, x+w+ox, y+oy, x+ox, y+h+oy, x+w+ox, y+h+oy, 1, a, a, b, b);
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
static void titulo(float x0, float y0, float t, u64 c)
{
    static const u16 letra[6] = {0x6BAE, 0x2BED, 0x7492, 0x7492, 0x4927, 0x79A7};
    int l, i;
    for (l = 0; l < 6; l++)
        for (i = 0; i < 15; i++)
            if (letra[l] & (1 << (14 - i)))
                rect(x0 + l * t * 4 + (i % 3) * t, y0 + (i / 3) * t, t, t, c);
}
static void texto(const char *s, float x, float y, float t, u64 c);

static void janela(float x, float y)
{
    rect(x, y, 30, 34, RGB(90, 55, 30));
    rect(x + 4, y + 4, 22, 26, RGB(120, 150, 160));
    rect(x + 14, y + 4, 2, 26, RGB(90, 55, 30));
    rect(x + 4, y + 16, 22, 2, RGB(90, 55, 30));
}
static void predio(float x, float y, float w, u64 cor, const char *nome)
{
    float k;
    int n = 0;
    while (nome[n]) n++;
    rect(x, y, w, 350 - y, cor);
    rect(x - 6, y - 8, w + 12, 10, RGB(75, 45, 30));     /* beiral */
    for (k = x + 16; k + 30 < x + w; k += 48) janela(k, y + 14);
    rect(x + 8, y + 58, w - 16, 26, RGB(225, 195, 130)); /* placa */
    texto(nome, x + w / 2 - (n * 4 - 1) * 1.5f, y + 63, 3, RGB(90, 35, 20));
    rect(x - 4, 270, w + 8, 14, RGB(120, 110, 105));     /* toldo */
    rect(x + 8, 284, 6, 66, RGB(100, 65, 40));
    rect(x + w - 14, 284, 6, 66, RGB(100, 65, 40));
    rect(x + w / 2 - 18, 298, 36, 52, RGB(70, 40, 28));  /* porta */
}
static void faroeste(void)
{
    int i;
    float x;
    grad(0, 0, 640, 200, RGB(150, 120, 190), RGB(255, 190, 150));
    grad(0, 200, 640, 150, RGB(90, 130, 200), RGB(150, 130, 130));
    tri(-60, 350, 90, 40, 330, 350, RGB(120, 90, 80));   /* montanhas */
    tri(20, 350, 190, 110, 340, 350, RGB(145, 112, 95));
    tri(330, 350, 520, 50, 720, 350, RGB(105, 72, 62));
    rect(520, 50, 120, 300, RGB(105, 72, 62));
    predio(20, 150, 150, RGB(175, 65, 45), "TELEGRAFO");
    predio(455, 100, 130, RGB(200, 185, 80), "SALOON");
    predio(590, 150, 60, RGB(195, 110, 50), "");
    rect(0, 270, 22, 80, RGB(140, 100, 55));
    for (i = 0; i < 2; i++) {                            /* cactos */
        float cx = 225 + i * 190, cy = 348;
        u64 v = RGB(55, 115, 60);
        linha(cx, cy, cx, cy - 55, 10, v);
        linha(cx, cy - 28, cx - 14, cy - 28, 7, v);
        linha(cx - 14, cy - 28, cx - 14, cy - 44, 7, v);
        linha(cx, cy - 36, cx + 13, cy - 36, 7, v);
        linha(cx + 13, cy - 36, cx + 13, cy - 50, 7, v);
    }
    grad(0, 350, 640, 98, RGB(195, 150, 100), RGB(140, 100, 65)); /* chao */
    for (i = 0; i < 2; i++) {                            /* trilhos */
        float a = 300 + i * 34, b = 230 + i * 150;
        linha(a, 352, b, 448, 3, RGB(75, 60, 50));
    }
    x = fmodf(quadro * 1.6f, 760) - 60;                  /* bola de feno */
    for (i = 0; i < 8; i++) {
        float a = quadro * 0.08f + i * 0.785f;
        linha(x + cosf(a) * 11, 338 + sinf(a) * 11,
              x - cosf(a + 1) * 11, 338 - sinf(a + 1) * 11, 2, RGB(110, 75, 35));
    }
}
static void andar(float x1, float x2, float y)
{
    float x;
    rect(x1, y, x2 - x1, 12, RGB(170, 115, 60));
    rect(x1, y, x2 - x1, 3, RGB(225, 170, 95));
    for (x = x1 + 24; x < x2; x += 24) rect(x, y, 2, 12, RGB(85, 52, 30));
    for (x = x1 + 6; x < x2; x += 96) rect(x, y + 12, 6, 16, RGB(95, 60, 35));
}
static void chapeu(float x, float y, float s)
{
    u64 c = RGB(120, 75, 40);
    rect(x - 17 * s, y - 8 * s, 34 * s, 4 * s, c);
    rect(x - 9 * s, y - 19 * s, 18 * s, 11 * s, c);
    rect(x - 9 * s, y - 11 * s, 18 * s, 3 * s, RGB(40, 25, 20));
}
static void cenario(void)
{
    u64 tc = GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0);
    int i, k;
    if (fase == 1) { faroeste(); return; }
    gsKit_prim_sprite_texture(gs, &tfundo, 0, 0, 0, 0, 640, 448, 512, 256, 1, tc);
    for (k = 0; k < 2; k++) {                   /* duas camadas de nuvens */
        float d = fmodf(quadro * (k ? 0.45f : 0.2f) + k * 300, 640);
        for (i = -1; i < 1; i++)
            gsKit_prim_sprite_texture(gs, &tnuvem, d + i * 640, 30 + k * 90, 0, 0,
                                      d + i * 640 + 640, 150 + k * 90, 256, 64, 1, tc);
    }
    for (i = 0; i < 5; i++) {                   /* passaros */
        float x = fmodf(quadro * 0.8f + i * 37, 720) - 40;
        float y = 90 + (i % 3) * 14 + sinf(quadro * 0.02f + i) * 8;
        float a = sinf(quadro * 0.2f + i * 2) * 5;
        linha(x - 8, y - a, x, y, 2, RGB(30, 20, 40));
        linha(x, y, x + 8, y - a, 2, RGB(30, 20, 40));
    }
    for (i = 0; i < 26; i++) {                  /* brilho na agua */
        float a = sinf(quadro * 0.07f + i * 1.7f);
        if (a > 0)
            rect(360 + (i * 53) % 150 + a * 6, 366 + (i * 29) % 60, 6 + a * 14, 2,
                 RGBA(255, 220, 160, (int)(a * 80)));
    }
    for (i = 0; i < 18; i++) {                  /* vagalumes */
        float x = fmodf(i * 97 + sinf(quadro * 0.01f + i) * 30 + 640, 640);
        float y = 420 - fmodf(quadro * 0.3f + i * 31, 150);
        float a = 0.5f + 0.5f * sinf(quadro * 0.08f + i);
        circ(x, y, 4, RGBA(255, 240, 120, (int)(a * 30)));
        circ(x, y, 1.5f, RGBA(255, 255, 180, (int)(a * 128)));
    }
}
static void ilha(float x1, float x2, float y, float h)
{
    float m = (x1 + x2) / 2, x;
    tri(x1, y + 8, x2, y + 8, m - 20, y + h, RGB(70, 46, 42));
    tri(x1 + 30, y + 8, x2 - 10, y + 8, m + 40, y + h * 0.75f, RGB(96, 64, 52));
    grad(x1, y + 4, x2 - x1, 12, RGB(130, 88, 60), RGB(70, 46, 42));
    grad(x1 - 3, y, x2 - x1 + 6, 8, RGB(140, 200, 80), RGB(50, 110, 55));
    for (x = x1; x < x2; x += 9)                /* grama ao vento */
        tri(x, y, x + 5, y, x + 3 + sinf(quadro * 0.05f + x) * 3, y - 6, RGB(120, 185, 70));
}
static void lutador(Fighter *p, int i)
{
    static const u8 base[2][3] = { {215, 60, 50}, {45, 105, 225} };
    int ev = p->evo > 0;
    u64 cor = ev ? RGB(245, 185, 35) : RGB(base[i][0], base[i][1], base[i][2]);
    u64 esc = RGB(base[i][0] / 2, base[i][1] / 2, base[i][2] / 2);
    u64 pele = RGB(245, 200, 160), preto = RGB(20, 15, 25);
    float s = ev ? 1.25f : 1.0f, d = p->face;
    float x = p->x + W / 2, pe = p->y + H;
    float anda = (p->ground && fabsf(p->vx) > 1) ? sinf(quadro * 0.35f) * 9 : 0;
    float ar = p->ground ? 0 : 7, resp = sinf(quadro * 0.08f) * 1.2f;
    float quad = pe - 16 * s, omb = pe - 31 * s + resp, cab = pe - 40 * s + resp;
    int soco = p->atk && p->atk <= (p->strong ? 10 : 8), k;

    if (p->ground) rect(x - 16, pe - 2, 32, 4, RGBA(0, 0, 0, 60));
    if (ev) {                                   /* aura e asas */
        float bate = sinf(quadro * 0.25f) * 8;
        for (k = 3; k > 0; k--)
            circ(x, pe - 25, 20 + k * 7 + bate / 3, RGBA(255, 210, 60, 18));
        tri(x - 4, omb, x - 36, omb - 24 + bate, x - 24, omb + 14, RGBA(255, 250, 220, 110));
        tri(x + 4, omb, x + 36, omb - 24 + bate, x + 24, omb + 14, RGBA(255, 250, 220, 110));
    }
    if ((p->dodge & 4)) return;                 /* pisca ao esquivar */

    linha(x - d * 4, quad, x - d * 7 - anda, pe - 3 - ar, 8 * s, esc);
    linha(x - d * 3, omb, x - d * 13 + anda, omb + 11 * s, 6 * s, esc);
    linha(x, omb, x, quad, 17 * s, cor);
    rect(x - 8 * s, quad - 3, 16 * s, 4, preto);
    linha(x + d * 4, quad, x + d * 7 + anda, pe - 3 - ar * 1.6f, 8 * s, cor);
    tri(x - d * 5, omb, x - d * (24 + fabsf(p->vx) * 3), omb + 4 + sinf(quadro * 0.3f) * 5,
        x - d * 6, omb + 9, esc);               /* cachecol */

    circ(x, cab, 11 * s, pele);
    if (kit[i] == COWBOY) {
        tri(x - 9 * s, omb, x - 2, omb, x - 5 * s, quad, RGB(110, 70, 40)); /* colete */
        tri(x + 9 * s, omb, x + 2, omb, x + 5 * s, quad, RGB(110, 70, 40));
        chapeu(x, cab, s);
    } else {
    for (k = -1; k <= 1; k++)                   /* cabelo / chifres */
        tri(x + k * 7 - 5, cab - 6 * s, x + k * 7 + 5, cab - 6 * s,
            x + k * 9 - d * 6, cab - (ev ? 26 : 18), cor);
    rect(x - 11 * s, cab - 7 * s, 22 * s, 5 * s, cor);
    }
    circ(x + d * 5, cab + 1, 3, RGB(255, 255, 255));
    circ(x + d * 6, cab + 1, 1.5f, preto);

    if (kit[i] == COWBOY && p->atk && p->strong) { /* revolver */
        float hx = p->up ? x + d * 4 : x + d * 22, hy = p->up ? omb - 22 : omb + 2;
        linha(x + d * 3, omb, hx, hy, 7 * s, cor);
        linha(hx, hy, hx + (p->up ? 0 : d * 13), hy - (p->up ? 13 : 0), 5, preto);
        circ(hx, hy, 5 * s, pele);
    } else if (soco) {
        float hx = p->up ? x + d * 4 : x + d * 40, hy = p->up ? omb - 34 : omb + 2;
        for (k = 3; k > 0; k--)
            circ(hx, hy, 5 + k * (p->strong ? 5 : 3), RGBA(255, 240, 180, 30));
        linha(x + d * 3, omb, hx, hy, 7 * s, cor);
        circ(hx, hy, 6 * s, pele);
    } else {
        linha(x + d * 3, omb, x + d * 12 - anda, omb + 10 * s, 6 * s, cor);
        circ(x + d * 12 - anda, omb + 10 * s, 4 * s, pele);
    }
}
static void painel(Fighter *p, int i)
{
    float x = i ? 400 : 40;
    u64 cor = i ? RGB(60, 130, 255) : RGB(240, 75, 60);
    int k, cheio = (p->evo ? 100 : p->barra) / 5;
    int quente = p->hp * 255 / 100;

    grad(x, 366, 200, 66, RGBA(10, 10, 30, 110), RGBA(10, 10, 30, 70));
    rect(x, 366, 200, 3, cor);
    circ(x + 32, 397, 24, cor);
    circ(x + 32, 399, 17, RGB(245, 200, 160));
    rect(x + 15, 386, 34, 8, cor);
    if (kit[i] == COWBOY) chapeu(x + 32, 395, 1.1f);
    circ(x + 26, 399, 2.5f, RGB(20, 15, 25));
    circ(x + 38, 399, 2.5f, RGB(20, 15, 25));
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
static void desenhar(void)
{
    int i;
    quadro++;
    ox = oy = 0;
    cenario();
    if (tremor) { tremor--; ox = (quadro & 1 ? 1 : -1) * tremor * 0.6f; oy = (quadro & 2 ? 1 : -1) * tremor * 0.3f; }
    for (i = 0; i < 3; i++) {
        const float *pl = plat[fase][i];
        if (fase == 1) { if (i) andar(pl[0], pl[1], pl[2]); }
        else ilha(pl[0], pl[1], pl[2], i ? 40 : 90);
    }
    for (i = 0; i < 2; i++) lutador(&f[i], i);
    for (i = 0; i < 2; i++)
        if (f[i].bvida) {
            linha(f[i].bx - f[i].bvx * 2, f[i].by - f[i].bvy * 2, f[i].bx, f[i].by, 3,
                  RGBA(255, 240, 180, 70));
            circ(f[i].bx, f[i].by, 4, RGB(255, 230, 90));
        }
    for (i = 0; i < 48; i++)
        if (fa[i].vida) {
            fa[i].vida--;
            linha(fa[i].x, fa[i].y, fa[i].x + fa[i].vx * 2, fa[i].y + fa[i].vy * 2, 3,
                  RGB(255, 230, 120));
            fa[i].x += fa[i].vx; fa[i].y += fa[i].vy;
        }
    ox = oy = 0;
    titulo(254, 16, 6, RGB(40, 15, 35));
    titulo(251, 13, 6, RGB(255, 205, 50));
    for (i = 0; i < 2; i++) painel(&f[i], i);
    if (vencedor >= 0) {
        rect(0, 0, 640, 448, RGBA(0, 0, 0, 70));
        titulo(204, 80, 10, vencedor ? RGB(60, 130, 255) : RGB(240, 75, 60));
        ox = 320 - (f[vencedor].x + W / 2); oy = 240 - (f[vencedor].y + H);
        lutador(&f[vencedor], vencedor);
        ox = oy = 0;
    }
}
