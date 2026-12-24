/* as tres fases: ceu, faroeste e cemiterio */
static void janela(float x, float y, int acesa)
{
    u64 mad = RGB(75, 45, 28);
    rect(x - 3, y - 4, 34, 5, RGB(190, 140, 90));
    rect(x, y, 28, 32, mad);
    if (acesa) {
        grad(x + 3, y + 3, 22, 26, RGB(255, 225, 130), RGB(240, 150, 60));
        circ(x + 14, y + 16, 22, RGBA(255, 190, 80, 14));
    } else
        grad(x + 3, y + 3, 22, 26, RGB(100, 140, 170), RGB(45, 60, 90));
    tri(x + 3, y + 3, x + 12, y + 3, x + 3, y + 20, RGB(150, 60, 55));   /* cortinas */
    tri(x + 25, y + 3, x + 16, y + 3, x + 25, y + 20, RGB(150, 60, 55));
    rect(x + 13, y + 3, 2, 26, mad);
    rect(x + 3, y + 15, 22, 2, mad);
    rect(x - 3, y + 32, 34, 4, RGB(190, 140, 90));
}
static void barril(float x, float y)
{
    rect(x + 2, y - 30, 18, 30, RGB(140, 85, 42));
    rect(x, y - 24, 22, 18, RGB(140, 85, 42));
    rect(x + 5, y - 30, 4, 30, RGB(180, 118, 60));
    rect(x, y - 24, 22, 3, RGB(70, 65, 70));
    rect(x, y - 9, 22, 3, RGB(70, 65, 70));
    rect(x + 3, y - 31, 16, 3, RGB(95, 55, 30));
}
static void predio(float x, float y, float w, int r, int g, int b, const char *nome)
{
    float k, m = x + w / 2;
    int n = 0;
    u64 sombra = RGB(r * 6 / 10, g * 6 / 10, b * 6 / 10);
    u64 friso = RGB(235, 205, 150), mad = RGB(80, 48, 30);
    while (nome[n]) n++;
    rect(x - 3, y - 3, w + 6, 353 - y, RGB(35, 20, 25));            /* contorno */
    rect(m - w / 4 - 3, y - 20, w / 2 + 6, 20, RGB(35, 20, 25));
    grad(x, y, w, 350 - y, RGB(r, g, b), RGB(r * 8 / 10, g * 8 / 10, b * 8 / 10));
    rect(m - w / 4, y - 17, w / 2, 17, RGB(r, g, b));               /* fachada alta */
    for (k = y + 9; k < 348; k += 11) rect(x, k, w, 1.5f, sombra);  /* tabuas */
    rect(x + w - 7, y, 7, 350 - y, sombra);
    rect(m - w / 4 - 5, y - 22, w / 2 + 10, 5, friso);
    rect(x - 7, y - 4, w + 14, 8, friso);
    rect(x - 4, y + 4, w + 8, 4, mad);
    for (k = x + 14; k + 28 < x + w - 6; k += 46)
        janela(k, y + 15, ((int)(k + y) / 46) & 1);
    if (n) {                                                         /* placa */
        rect(x + 8, y + 56, w - 16, 26, mad);
        rect(x + 11, y + 59, w - 22, 20, friso);
        circ(x + 14, y + 62, 1.5f, mad); circ(x + w - 14, y + 62, 1.5f, mad);
        /* texto() usa coordenadas de tela: converte pela camera (PX/PY) e
           reduz a letra para o nome caber dentro da placa */
        float t = fminf(2.6f, (w - 30) / (n * 6.0f));
        float tx = m - (n * 6 - 0.3f) * t / 2;
        float ty = y + 69 - 3.6f * t;
        texto(nome, PX(tx), PY(ty), t * cz, RGB(120, 40, 25));
    }
    rect(x - 4, 252, w + 8, 18, RGB(35, 20, 25));
    for (k = 0; k < w + 6; k += 14) {                                /* toldo listrado */
        u64 c = ((int)k / 14) & 1 ? RGB(230, 215, 185) : RGB(165, 55, 45);
        float l = k + 14 > w + 6 ? w + 6 - k : 14;
        rect(x - 3 + k, 252, l, 17, c);
        circ(x - 3 + k + l / 2, 269, l / 2, c);
    }
    grad(x, 276, w, 30, RGBA(20, 10, 20, 90), RGBA(20, 10, 20, 0));  /* sombra */
    rect(x + 7, 276, 7, 74, mad);  rect(x + 8, 276, 2, 74, RGB(150, 100, 60));
    rect(x + w - 14, 276, 7, 74, mad); rect(x + w - 13, 276, 2, 74, RGB(150, 100, 60));
    rect(m - 21, 294, 42, 56, mad);                                  /* porta vai e vem */
    rect(m - 17, 298, 34, 52, RGB(45, 25, 25));
    for (k = 0; k < 2; k++) {
        float dx = m - 17 + k * 18;
        rect(dx, 310, 16, 28, RGB(165, 105, 55));
        circ(dx + 8, 310, 8, RGB(165, 105, 55));
        rect(dx + 3, 314, 10, 2, mad); rect(dx + 3, 320, 10, 2, mad); rect(dx + 3, 326, 10, 2, mad);
    }
}
static void cacto(float cx, float cy)
{
    int k;
    for (k = 0; k < 3; k++) {          /* contorno, corpo, brilho */
        u64 v = k == 0 ? RGB(25, 45, 35) : k == 1 ? RGB(60, 125, 65) : RGB(125, 180, 90);
        float e = k == 0 ? 13 : k == 1 ? 10 : 2, o = k == 2 ? -2 : 0;
        linha(cx + o, cy, cx + o, cy - 55, e, v);
        linha(cx, cy - 28 + o, cx - 14, cy - 28 + o, e * .75f, v);
        linha(cx - 14 + o, cy - 28, cx - 14 + o, cy - 44, e * .75f, v);
        linha(cx, cy - 36 + o, cx + 13, cy - 36 + o, e * .75f, v);
        linha(cx + 13 + o, cy - 36, cx + 13 + o, cy - 50, e * .75f, v);
    }
    circ(cx, cy - 61, 3, RGB(245, 110, 140));
}
/* ceu de fundo em coordenadas de tela, com leve paralaxe */
static void pano(GSTEXTURE *t, float topo)
{
    u64 tc = GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0);
    float x = -40 - (camx - 640) * 0.06f * cz;
    gsKit_prim_sprite_texture(gs, t, x, topo, 0, 0, x + 720, topo + 500, 512, 256, 1, tc);
}
static void faroeste(void)
{
    u64 mad = RGB(75, 45, 30);
    int i;
    float x, sx = camx, sy = camy, sz = cz;
    float horizonte = (350 - camy) * cz + 240;

    camx = 320; camy = 240; cz = 1;
    pano(&tfaroeste, fminf(horizonte - 385, 0));
    camx = sx; camy = sy; cz = sz;

    grad(-100, 350, MUNDO + 200, 120, RGB(214, 142, 96), RGB(150, 92, 62));   /* chao */
    rect(-100, 470, MUNDO + 200, 400, RGB(150, 92, 62));
    for (i = 0; i < 90; i++) {
        float px = (i * 197) % MUNDO, py = 356 + (i * 71) % 110;
        rect(px, py, 5 + i % 4 * 2, 3, i & 1 ? RGB(120, 76, 56) : RGB(232, 180, 130));
    }
    /* caixa d'agua */
    linha(674, 350, 682, 190, 5, mad); linha(730, 350, 722, 190, 5, mad);
    linha(677, 300, 726, 220, 2, mad); linha(727, 300, 678, 220, 2, mad);
    rect(669, 138, 66, 56, RGB(35, 20, 25));
    grad(672, 141, 60, 50, RGB(170, 108, 60), RGB(115, 70, 42));
    for (i = 1; i < 6; i++) rect(672 + i * 10, 141, 1.5f, 50, mad);
    rect(672, 150, 60, 3, RGB(60, 55, 62)); rect(672, 178, 60, 3, RGB(60, 55, 62));
    tri(664, 141, 740, 141, 702, 112, RGB(90, 55, 45));
    /* moinho */
    linha(336, 350, 352, 165, 3, mad); linha(368, 350, 352, 165, 3, mad);
    linha(342, 280, 362, 280, 2, mad);
    for (i = 0; i < 8; i++) {
        float a = quadro * 0.03f + i * 0.785f;
        tri(352, 165, 352 + cosf(a) * 27, 165 + sinf(a) * 27,
            352 + cosf(a + .4f) * 27, 165 + sinf(a + .4f) * 27, RGB(150, 140, 150));
    }
    circ(352, 165, 4, mad);
    predio(40, 150, 150, 175, 65, 45, "TELEGRAFO");
    predio(200, 185, 110, 70, 125, 130, "");
    predio(470, 130, 140, 150, 95, 135, "BANCO");
    predio(820, 100, 150, 205, 165, 80, "SALOON");
    predio(990, 180, 100, 195, 110, 50, "");
    predio(1110, 140, 150, 90, 135, 80, "HOTEL");
    barril(190, 350); barril(208, 350); barril(620, 350); barril(980, 350); barril(1262, 350);
    cacto(400, 349); cacto(445, 348); cacto(775, 349); cacto(1080, 348);
    for (i = 0; i < 2; i++) {                            /* trilhos */
        float ry = 380 + i * 22;
        rect(-100, ry, MUNDO + 200, 4, RGB(80, 62, 55));
        rect(-100, ry, MUNDO + 200, 1.5f, RGB(215, 190, 170));
    }
    for (i = -100; i < MUNDO + 100; i += 34)
        rect(i, 376, 8, 34, RGBA(90, 55, 40, 90));
    x = fmodf(quadro * 1.6f, MUNDO + 120) - 60;          /* bola de feno */
    circ(x, 367, 10, RGBA(60, 30, 20, 40));
    for (i = 0; i < 14; i++) {
        float a = quadro * 0.08f + i * 0.449f, r = 8 + i % 3 * 2;
        linha(x + cosf(a) * r, 356 + sinf(a) * r, x + cosf(a + 2.3f) * r,
              356 + sinf(a + 2.3f) * r, 1.5f, i & 1 ? RGB(130, 90, 40) : RGB(180, 135, 65));
    }
}
/* face de cima da plataforma, indo para o fundo em direcao ao centro da camera */
static void piso3d(float x1, float x2, float y, u64 perto, u64 borda)
{
    float a = x1 + (camx - x1) * 0.06f, b = x2 + (camx - x2) * 0.06f, f = y - 11;
    tri(x1, y, x2, y, a, f, perto);
    tri(x2, y, a, f, b, f, perto);
    linha(a, f, b, f, 1.5f, borda);
    linha(x1, y, a, f, 1.5f, borda);
    linha(x2, y, b, f, 1.5f, borda);
}
static void andar(float x1, float x2, float y)
{
    float x;
    piso3d(x1, x2, y, RGB(150, 98, 55), RGB(95, 60, 38));
    rect(x1, y - 1, x2 - x1, 16, RGB(35, 20, 25));
    grad(x1, y, x2 - x1, 12, RGB(190, 130, 70), RGB(130, 82, 45));
    rect(x1, y, x2 - x1, 3, RGB(240, 190, 115));
    for (x = x1 + 24; x < x2; x += 24) {
        rect(x, y + 1, 2, 11, RGB(80, 48, 30));
        circ(x - 5, y + 7, 1.2f, RGB(60, 45, 45));
    }
    for (x = x1 + 6; x < x2; x += 96) {
        rect(x, y + 15, 8, 14, RGB(85, 52, 32));
        tri(x + 8, y + 15, x + 26, y + 15, x + 8, y + 30, RGB(85, 52, 32));
    }
}
static void caveira(float x, float y, float r)
{
    u64 osso = RGB(205, 200, 180), buraco = RGB(20, 12, 28);
    circ(x, y, r, osso); rect(x - r * .6f, y + r * .5f, r * 1.2f, r * .7f, osso);
    circ(x - r * .38f, y, r * .28f, buraco); circ(x + r * .38f, y, r * .28f, buraco);
    tri(x, y + r * .25f, x - r * .16f, y + r * .55f, x + r * .16f, y + r * .55f, buraco);
    rect(x - r * .15f, y + r * .8f, 1, r * .4f, buraco); rect(x + r * .2f, y + r * .8f, 1, r * .4f, buraco);
}
static void tumulo(float x, float y, float w, float h, int cruz)
{
    u64 borda = RGB(20, 16, 30), pedra = RGB(92, 94, 112), luz = RGB(135, 138, 158);
    if (cruz) {
        rect(x - 6, y - h - 2, 12, h + 2, borda); rect(x - w / 2 - 2, y - h + 10, w + 4, 13, borda);
        rect(x - 4, y - h, 8, h, pedra); rect(x - w / 2, y - h + 12, w, 9, pedra);
        rect(x - 4, y - h, 2, h, luz);
        return;
    }
    circ(x, y - h + w / 2, w / 2 + 2, borda); rect(x - w / 2 - 2, y - h + w / 2, w + 4, h - w / 2, borda);
    circ(x, y - h + w / 2, w / 2, pedra); rect(x - w / 2, y - h + w / 2, w, h - w / 2, pedra);
    rect(x - w / 2, y - h + w / 2, 3, h - w / 2, luz);
    rect(x - 2, y - h + 8, 4, 16, borda); rect(x - 7, y - h + 12, 14, 4, borda);        /* cruz */
    linha(x + 3, y - h + 26, x + w / 2 - 3, y - h + 40, 1.5f, borda);                   /* rachadura */
}
static void corvo(float x, float y, int voando, int i)
{
    u64 pena = RGB(14, 10, 20);
    float a = voando ? sinf(quadro * 0.25f + i * 2) * 8 : 0;
    circ(x, y, 6, pena); circ(x + 6, y - 4, 4, pena);
    tri(x + 9, y - 6, x + 16, y - 3, x + 9, y - 2, RGB(190, 150, 60));
    tri(x - 4, y - 2, x - 15, y + 3, x - 3, y + 4, pena);                 /* cauda */
    if (voando) tri(x - 6, y - 2, x + 4, y - 2, x - 5, y - 4 - a * 1.6f, pena);
    else { rect(x - 1, y + 5, 1.5f, 5, pena); rect(x + 3, y + 5, 1.5f, 5, pena); }
    if (voando || (quadro + i * 47) % 150 > 8) circ(x + 7, y - 5, 1.2f, RGB(255, 60, 40));
}
static void arvore(float x, float y)
{
    u64 c = RGB(16, 11, 24);
    linha(x, y, x + 4, y - 90, 14, c); linha(x + 4, y - 90, x - 8, y - 150, 8, c);
    linha(x + 2, y - 70, x - 45, y - 115, 6, c); linha(x - 45, y - 115, x - 52, y - 140, 3, c);
    linha(x + 4, y - 95, x + 48, y - 130, 5, c); linha(x + 48, y - 130, x + 70, y - 128, 3, c);
    linha(x - 8, y - 150, x + 12, y - 175, 3, c);
}
static void nevoa(float y, float vel, int alfa)
{
    int i;
    for (i = 0; i < 7; i++) {
        float x = fmodf(i * 220 + quadro * vel, 1540) - 130;
        circ(x, y + sinf(quadro * 0.02f + i) * 5, 34 + i % 3 * 10, RGBA(150, 170, 200, alfa));
    }
}
static void cemiterio(void)
{
    float sx = camx, sy = camy, sz = cz, x;
    int i, raio = quadro % 420;
    camx = 320; camy = 240; cz = 1;                              /* ceu preso na tela */
    grad(0, 0, 640, 448, RGB(8, 8, 28), RGB(55, 35, 75));
    for (i = 0; i < 40; i++)
        rect((i * 157) % 640, (i * 89) % 220, 2, 2, RGBA(255, 255, 255, 50 + ((quadro / 8 + i) % 8) * 10));
    circ(500, 95, 62, RGBA(180, 200, 255, 18)); circ(500, 95, 48, RGBA(200, 215, 255, 30));
    circ(500, 95, 36, RGB(225, 230, 215));
    circ(488, 85, 7, RGB(190, 195, 190)); circ(512, 107, 9, RGB(195, 200, 192)); circ(510, 80, 4, RGB(190, 195, 190));
    if (raio < 6 || (raio > 10 && raio < 14)) {                  /* relampago */
        rect(0, 0, 640, 448, RGBA(180, 190, 255, 45));
        linha(150, 0, 128, 70, 3, RGB(235, 240, 255)); linha(128, 70, 150, 110, 3, RGB(235, 240, 255));
        linha(150, 110, 132, 190, 2, RGB(235, 240, 255));
    }
    for (i = 0; i < 6; i++)                                      /* colinas */
        tri(i * 130 - 120, 360, i * 130 + 20, 230 + (i % 3) * 25, i * 130 + 170, 360, RGB(24, 18, 45));
    for (i = 0; i < 4; i++)                                      /* corvos no ceu */
        corvo(fmodf(quadro * (0.7f + i * .15f) + i * 190, 720) - 40,
              75 + i * 27 + sinf(quadro * 0.03f + i) * 10, 1, i);
    camx = sx; camy = sy; cz = sz;

    for (x = -90; x < MUNDO + 100; x += 36) {                    /* grade de ferro */
        rect(x, 285, 4, 65, RGB(12, 9, 20));
        tri(x - 3, 286, x + 2, 272, x + 7, 286, RGB(12, 9, 20));
    }
    rect(-100, 298, MUNDO + 200, 4, RGB(12, 9, 20));
    arvore(90, 350); arvore(1190, 350); arvore(770, 350);
    /* cripta ao centro */
    rect(575, 260, 130, 90, RGB(52, 50, 72)); tri(563, 262, 640, 215, 717, 262, RGB(70, 66, 92));
    rect(620, 295, 40, 55, RGB(12, 8, 20));
    circ(640, 320, 15 + sinf(quadro * 0.06f) * 3, RGBA(120, 255, 140, 30));
    caveira(640, 244, 9);
    nevoa(335, 0.25f, 14);
    grad(-100, 350, MUNDO + 200, 120, RGB(58, 52, 62), RGB(22, 18, 30));   /* terra */
    rect(-100, 470, MUNDO + 200, 400, RGB(22, 18, 30));
    rect(-100, 350, MUNDO + 200, 4, RGB(70, 105, 70));
    for (i = 0; i < 12; i++)
        tumulo(40 + i * 112 + (i % 3) * 14, 351, 28 + (i % 2) * 8, 44 + (i % 3) * 9, i % 3 == 1);
    corvo(40, 298, 0, 1); corvo(712, 253, 0, 2); corvo(1055, 298, 0, 3);
    for (i = 0; i < 14; i++)                                     /* caveiras e ossos */
        caveira((i * 211) % MUNDO, 368 + (i * 37) % 60, 5 + i % 3);
    for (i = 0; i < 5; i++) {                                    /* almas penadas */
        float ax = 130 + i * 260 + sinf(quadro * 0.015f + i) * 50;
        float ay = 290 - fmodf(quadro * 0.4f + i * 53, 150);
        circ(ax, ay, 11, RGBA(120, 255, 190, 20)); circ(ax, ay, 4, RGBA(210, 255, 230, 90));
        circ(ax - sinf(quadro * 0.1f + i) * 4, ay + 9, 2.5f, RGBA(150, 255, 200, 50));
    }
    nevoa(420, -0.4f, 18);
}
static void laje(float x1, float x2, float y)                     /* plataforma de pedra */
{
    float x;
    piso3d(x1, x2, y, RGB(88, 92, 112), RGB(48, 46, 66));
    rect(x1 - 2, y - 2, x2 - x1 + 4, 18, RGB(20, 16, 30));
    grad(x1, y, x2 - x1, 14, RGB(125, 128, 148), RGB(62, 60, 82));
    rect(x1, y, x2 - x1, 3, RGB(105, 150, 100));
    for (x = x1 + 30; x < x2 - 5; x += 30) rect(x, y + 4, 2, 10, RGB(45, 42, 62));
    for (x = x1 + 10; x < x2; x += 45) linha(x, y + 14, x + sinf(quadro * 0.04f + x) * 4, y + 30, 2, RGB(60, 100, 65));
    caveira(x1 + 14, y + 22, 6); caveira(x2 - 14, y + 22, 6);
}
static void cenario(void)
{
    u64 tc = GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0);
    int i, k;
    float sx = camx, sy = camy, sz = cz, topo;
    if (fase == 1) { faroeste(); return; }
    if (fase == 2) { cemiterio(); return; }
    topo = fminf(fmaxf(-26 - (camy - 240) * 0.1f, -52), 0);
    camx = 320; camy = 240; cz = 1;                /* o ceu fica preso na tela */
    pano(&tfundo, topo);
    for (k = 0; k < 2; k++) {                   /* duas camadas de nuvens */
        float d = fmodf(quadro * (k ? 0.45f : 0.2f) + k * 300, 640);
        for (i = -1; i < 1; i++)
            gsKit_prim_sprite_texture(gs, &tnuvem, d + i * 640, 30 + k * 90, 0, 0,
                                      d + i * 640 + 640, 150 + k * 90, 256, 64, 1, tc);
    }
    for (i = 0; i < 3; i++) {                   /* passaros */
        float x = fmodf(quadro * 0.8f + i * 37, 720) - 40;
        float y = 90 + (i % 3) * 14 + sinf(quadro * 0.02f + i) * 8;
        float a = sinf(quadro * 0.2f + i * 2) * 5;
        linha(x - 8, y - a, x, y, 2, RGB(30, 20, 40));
        linha(x, y, x + 8, y - a, 2, RGB(30, 20, 40));
    }
    for (i = 0; i < 12; i++) {                  /* brilho na agua */
        float a = sinf(quadro * 0.07f + i * 1.7f);
        if (a > 0)
            rect(360 + (i * 53) % 150 + a * 6, 366 + (i * 29) % 60, 6 + a * 14, 2,
                 RGBA(255, 220, 160, (int)(a * 80)));
    }
    for (i = 0; i < 10; i++) {                  /* vagalumes */
        float x = fmodf(i * 97 + sinf(quadro * 0.01f + i) * 30 + 640, 640);
        float y = 420 - fmodf(quadro * 0.3f + i * 31, 150);
        float a = 0.5f + 0.5f * sinf(quadro * 0.08f + i);
        circ(x, y, 4, RGBA(255, 240, 120, (int)(a * 30)));
        circ(x, y, 1.5f, RGBA(255, 255, 180, (int)(a * 128)));
    }
    camx = sx; camy = sy; cz = sz;
}
/* ilha flutuante: rocha facetada, terra, grama, flores, cipos e cristais */
static void ilha(float x1, float x2, float y, float h)
{
    float w = x2 - x1, x;
    int i, k_cipo, n = (int)(w / 45);
    piso3d(x1 - 3, x2 + 3, y, RGB(92, 160, 66), RGB(55, 108, 55));
    /* corpo macico da rocha, atras das pontas */
    tri(x1, y + 8, x2, y + 8, x1 + w * .7f, y + 8 + h * .55f, RGB(96, 66, 66));
    tri(x1, y + 8, x1 + w * .7f, y + 8 + h * .55f, x1 + w * .28f, y + 8 + h * .55f, RGB(108, 74, 70));
    for (i = 0; i < n; i++) {                   /* estalactites de rocha */
        float a = x1 + i * w / n, b = x1 + (i + 1) * w / n;
        float m = (i + .5f) / n, funil = 1 - fabsf(m - .5f) * 1.4f;
        float py = y + 14 + (h - 10) * funil * (i & 1 ? 1.0f : .72f);
        float px = (a + b) / 2 + (.5f - m) * 34;
        tri(a - 8, y + 8, px, py, (a + b) / 2, y + 8, RGB(132, 92, 82));   /* face clara */
        tri((a + b) / 2, y + 8, px, py, b + 8, y + 8, RGB(82, 54, 62));    /* face escura */
        if (i % 3 == 1) {                       /* cristal */
            float cx = (a + b) / 2, cy = y + 16 + h * .18f;
            float l = 0.5f + 0.5f * sinf(quadro * 0.05f + i);
            circ(cx, cy, 9, RGBA(90, 220, 255, 20 + (int)(l * 30)));
            tri(cx - 4, cy, cx, cy - 8, cx + 4, cy, RGB(190, 250, 255));
            tri(cx - 4, cy, cx, cy + 9, cx + 4, cy, RGB(70, 170, 220));
        }
    }
    grad(x1, y + 4, w, 15, RGB(155, 102, 66), RGB(92, 60, 52));            /* terra */
    for (i = 0, x = x1 + 7; x < x2 - 6; x += 23, i++)
        circ(x, y + 12 + (i % 3) * 2, 2 + i % 2, RGB(185, 140, 100));
    for (x = x1 + 2; x < x2 - 4; x += 12)       /* franja de grama */
        circ(x + 3, y + 7, 5.5f, RGB(58, 125, 62));
    grad(x1 - 4, y - 1, w + 8, 9, RGB(160, 220, 85), RGB(70, 145, 62));
    circ(x1 - 3, y + 4, 5, RGB(105, 180, 72)); circ(x2 + 3, y + 4, 5, RGB(105, 180, 72));
    rect(x1 - 3, y - 1, w + 6, 2, RGB(215, 250, 140));
    for (x = x1; x < x2; x += 7)                /* grama ao vento */
        tri(x, y, x + 4, y, x + 2 + sinf(quadro * 0.05f + x) * 3, y - 6, RGB(130, 200, 75));
    for (i = 0, x = x1 + 17; x < x2 - 10; x += 61, i++) {                  /* flores */
        circ(x, y - 4, 2.6f, i & 1 ? RGB(255, 130, 165) : RGB(255, 245, 200));
        circ(x, y - 4, 1, RGB(255, 190, 40));
    }
    for (i = 0; i < 3; i++) {                   /* cipos */
        float cx = x1 + w * (i == 0 ? .08f : i == 1 ? .31f : .88f), cy = y + 16;
        for (k_cipo = 0; k_cipo < 4; k_cipo++, cy += 8) {
            float b = sinf(quadro * 0.03f + i + k_cipo * .7f) * k_cipo;
            circ(cx + b, cy, 2.6f, RGB(70, 140, 70));
            circ(cx + b + 2.5f, cy + 3, 1.8f, RGB(120, 185, 80));
        }
    }
}
