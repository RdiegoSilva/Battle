/* desenho dos personagens: contorno escuro + cores, bracos e pernas com juntas.
   Coordenadas locais: (0,0) entre os pes, +x = para frente, -y = para cima. */
static float px0, py0, ps, pd;
static int contorno;
#define TINTA RGB(22, 14, 30)
#define BORDA 1.7f

static float LX(float x) { return px0 + x * pd * ps; }
static float LY(float y) { return py0 + y * ps; }

static int sombra = 0;                 /* desenhando o clone do ninja */
static void B(float x, float y, float r, u64 c)
{
    circ(LX(x), LY(y), r * ps + (contorno ? BORDA : 0), contorno ? TINTA : c);
    if (!contorno && r >= 4 && !sombra) {      /* volume 3D: sombra embaixo, brilho no alto */
        circ(LX(x - 1), LY(y + r * .30f), r * .62f * ps, RGBA(10, 0, 30, 30));
        circ(LX(x + r * .28f), LY(y - r * .34f), r * .42f * ps, RGBA(255, 245, 225, 30));
        circ(LX(x + r * .34f), LY(y - r * .42f), r * .18f * ps, RGBA(255, 250, 235, 45));
    }
}
static void M(float ax, float ay, float bx, float by, float e, u64 c)
{
    float l = e * ps + (contorno ? BORDA * 2 : 0);
    u64 k = contorno ? TINTA : c;
    circ(LX(ax), LY(ay), l / 2, k);
    linha(LX(ax), LY(ay), LX(bx), LY(by), l, k);
}
/* membro que afina: grossura e1 no comeco e e2 no fim */
static void M2(float ax, float ay, float bx, float by, float e1, float e2, u64 c)
{
    float x0 = LX(ax), y0 = LY(ay), x1 = LX(bx), y1 = LY(by);
    float r0 = e1 * ps / 2 + (contorno ? BORDA : 0), r1 = e2 * ps / 2 + (contorno ? BORDA : 0);
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy) + 0.01f;
    float nx = -dy / l, ny = dx / l;
    u64 k = contorno ? TINTA : c;
    tri(x0 + nx * r0, y0 + ny * r0, x0 - nx * r0, y0 - ny * r0, x1 + nx * r1, y1 + ny * r1, k);
    tri(x0 - nx * r0, y0 - ny * r0, x1 + nx * r1, y1 + ny * r1, x1 - nx * r1, y1 - ny * r1, k);
    circ(x0, y0, r0, k);
    circ(x1, y1, r1, k);
    if (!contorno) {                    /* volume: sombra de um lado, luz do outro */
        float z = nx * pd - ny > 0 ? -1 : 1;
        float ax0 = nx * r0 * z, ay0 = ny * r0 * z, ax1 = nx * r1 * z, ay1 = ny * r1 * z;
        u64 som = RGBA(10, 0, 30, 55);
        tri(x0 + ax0 * .25f, y0 + ay0 * .25f, x0 + ax0, y0 + ay0, x1 + ax1, y1 + ay1, som);
        tri(x0 + ax0 * .25f, y0 + ay0 * .25f, x1 + ax1, y1 + ay1, x1 + ax1 * .25f, y1 + ay1 * .25f, som);
        linha(x0 - ax0 * .55f, y0 - ay0 * .55f, x1 - ax1 * .55f, y1 - ay1 * .55f, 1.2f * ps, RGBA(255, 245, 225, 45));
    }
}
static void T(float ax, float ay, float bx, float by, float cx, float cy, u64 c)
{
    static const float o[4][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };
    int i;
    if (!contorno) { tri(LX(ax), LY(ay), LX(bx), LY(by), LX(cx), LY(cy), c); return; }
    for (i = 0; i < 4; i++) {
        float dx = o[i][0] * BORDA, dy = o[i][1] * BORDA;
        tri(LX(ax) + dx, LY(ay) + dy, LX(bx) + dx, LY(by) + dy, LX(cx) + dx, LY(cy) + dy, TINTA);
    }
}
static void Q(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, u64 c)
{
    T(ax, ay, bx, by, cx, cy, c);
    T(ax, ay, cx, cy, dx, dy, c);
}

/* arma na mao (x,y), apontada na direcao (ux,uy) */
static void pistola(float x, float y, float ux, float uy)
{
    u64 aco = RGB(165, 170, 190);
    M(x, y, x - uy * 6 - ux * 2, y + ux * 6 - uy * 2, 3.5f, RGB(110, 65, 35));
    M(x + uy * 2, y - ux * 2, x + ux * 15 + uy * 2, y + uy * 15 - ux * 2, 4.2f, aco);
    B(x + ux * 4 + uy, y + uy * 4 - ux, 3.2f, aco);
}
static void calibre12(float x, float y, float ux, float uy)
{
    u64 aco = RGB(140, 145, 165), mad = RGB(140, 80, 38);
    M(x - ux * 13 - uy * 4, y - uy * 13 + ux * 4, x - ux * 2, y - uy * 2, 6.5f, mad);
    M(x - ux * 3, y - uy * 3, x + ux * 8, y + uy * 8, 7, aco);
    M(x + uy * 2, y - ux * 2, x + ux * 32 + uy * 2, y + uy * 32 - ux * 2, 4, aco);
    M(x + ux * 8 - uy, y + uy * 8 + ux, x + ux * 26 - uy, y + uy * 26 + ux, 3, aco);
    M(x + ux * 11 - uy, y + uy * 11 + ux, x + ux * 19 - uy, y + uy * 19 + ux, 5.5f, mad);
}
static void clarao(float x, float y, float raio)
{
    int k;
    for (k = 0; k < 8; k++) {
        float a = k * 0.785f, r = k & 1 ? raio * .55f : raio;
        tri(LX(x + cosf(a) * r), LY(y + sinf(a) * r), LX(x + cosf(a + 1.6f) * 3),
            LY(y + sinf(a + 1.6f) * 3), LX(x + cosf(a - 1.6f) * 3),
            LY(y + sinf(a - 1.6f) * 3), RGB(255, 220, 80));
    }
    circ(LX(x), LY(y), raio * .3f * ps, RGB(255, 255, 220));
}

/* pa: cabo passando pela mao (x,y), lamina na direcao (ux,uy) */
static void pa(float x, float y, float ux, float uy, int ev)
{
    float nx = -uy, ny = ux;
    u64 mad = RGB(145, 95, 50);
    u64 aco = ev == 2 ? RGB(200, 150, 255) : ev ? RGB(120, 240, 150) : RGB(170, 175, 190);
    float g = ev == 2 ? 1.4f : 1.0f;              /* forma 3: pa mais longa */
#define PA_X(d, l) (x + ux * (d) * g + nx * (l))
#define PA_Y(d, l) (y + uy * (d) * g + ny * (l))
    M(PA_X(-11, 0), PA_Y(-11, 0), PA_X(22, 0), PA_Y(22, 0), 3.6f, mad);
    M(PA_X(-11, -5), PA_Y(-11, -5), PA_X(-11, 5), PA_Y(-11, 5), 3, mad);
    Q(PA_X(20, -7), PA_Y(20, -7), PA_X(32, -8), PA_Y(32, -8),
      PA_X(32, 8), PA_Y(32, 8), PA_X(20, 7), PA_Y(20, 7), aco);
    T(PA_X(32, -8), PA_Y(32, -8), PA_X(40, 0), PA_Y(40, 0), PA_X(32, 8), PA_Y(32, 8), aco);
    if (!contorno) M(PA_X(22, -3), PA_Y(22, -3), PA_X(34, -3), PA_Y(34, -3), 1.5f, RGB(255, 255, 255));
#undef PA_X
#undef PA_Y
}

/* marreta do Chapolin: cabo amarelo na mao, cabeca vermelha em cilindro */
static void marreta(float x, float y, float ux, float uy, int ev)
{
    float nx = -uy, ny = ux;
    u64 cabo = ev == 2 ? RGB(150, 225, 245) : RGB(255, 205, 50);
    u64 verm = ev == 2 ? RGB(100, 195, 235) : RGB(215, 40, 40);
    u64 ponta = ev == 2 ? RGB(220, 250, 255) : RGB(255, 215, 60);
    int k;
#define MX(d,l) (x + ux * (d) + nx * (l))
#define MY(d,l) (y + uy * (d) + ny * (l))
#define BL(d1,d2,l1,l2,c) Q(MX(d1,l1), MY(d1,l1), MX(d1,l2), MY(d1,l2), MX(d2,l2), MY(d2,l2), MX(d2,l1), MY(d2,l1), c)
    M(MX(-7,0), MY(-7,0), MX(22,0), MY(22,0), 3.6f, cabo);
    BL(20, 34, -10, 10, verm);
    BL(21, 33, -13, -10, ponta);
    BL(21, 33, 10, 13, ponta);
    if (!contorno) {
        for (k = -1; k <= 1; k++)
            M(MX(21,k * 5), MY(21,k * 5), MX(33,k * 5), MY(33,k * 5), 1.2f, RGB(120, 20, 30));
        M(MX(31,-9), MY(31,-9), MX(31,9), MY(31,9), 1.4f, RGB(255, 150, 130));
    }
#undef BL
#undef MX
#undef MY
}

typedef struct { u64 cor, esc, luz, det, calca, calca2, bota, pele, pele2, cabelo; } Roupa;

static Roupa roupa(int tipo, int i, int ev)
{
    static const u8 base[2][3] = { {215, 55, 50}, {45, 105, 220} };
    int r = base[i][0], g = base[i][1], b = base[i][2];
    Roupa o;
    o.det = RGB(r, g, b);                /* a forma 3 mantem a cor do time nos detalhes */
    if (ev) {                                            /* cada personagem tem o seu traje em cada forma */
        static const u8 FM[7][2][3] = {                  /* 0,0,0 = continua com a cor do time */
            { {0, 0, 0},      {38, 42, 78} },            /* LUTADOR: forma 2 fogo, forma 3 raio */
            { {50, 42, 52},   {238, 238, 244} },         /* COWBOY: pistoleiro negro, xerife branco */
            { {64, 150, 98},  {118, 58, 172} },          /* COVEIRO: verde fantasma, roxo sombrio */
            { {205, 45, 42},  {205, 45, 42} },
            { {48, 42, 70},   {28, 28, 36} },
            { {112, 108, 118}, {48, 40, 46} },
            { {88, 44, 120},  {50, 24, 80} } };         /* HEROI: sempre vermelho */
        const u8 *m = FM[tipo][ev - 1];
        if (m[0] | m[1] | m[2]) { r = m[0]; g = m[1]; b = m[2]; }
    }
    if (ev != 2) o.det = RGB(r, g, b);
    if (tipo == COVEIRO && !ev) { r = r * 45 / 100 + 20; g = g * 45 / 100 + 14; b = b * 45 / 100 + 28; }
    o.cor = RGB(r, g, b);
    o.esc = RGB(r * 6 / 10, g * 6 / 10, b * 6 / 10);
    o.luz = RGB((r + 255) / 2, (g + 255) / 2, (b + 255) / 2);
    o.calca  = tipo == COWBOY ? RGB(70, 90, 140) : o.cor;
    o.calca2 = tipo == COWBOY ? RGB(48, 62, 100) : o.esc;
    o.bota   = tipo == COWBOY ? RGB(120, 70, 35) : RGB(55, 48, 70);
    o.pele  = RGB(245, 195, 150);
    o.pele2 = RGB(200, 145, 112);
    o.cabelo = RGB(60, 38, 40);
    if (ev) {
        static const u8 HC[7][2][3] = { { {255, 112, 32}, {226, 236, 255} }, { {36, 28, 30}, {226, 226, 236} },
                                        { {150, 255, 172}, {238, 222, 255} }, { {60, 38, 40}, {60, 38, 40} },
                                        { {60, 38, 40}, {60, 38, 40} },
                                        { {112, 108, 118}, {48, 40, 46} },
                                        { {120, 220, 90}, {235, 235, 245} } };
        o.cabelo = RGB(HC[tipo][ev - 1][0], HC[tipo][ev - 1][1], HC[tipo][ev - 1][2]);
    }
    if (tipo == COVEIRO) {
        o.calca = RGB(52, 46, 66); o.calca2 = RGB(34, 30, 46); o.bota = RGB(36, 30, 40);
        o.pele = RGB(196, 212, 184); o.pele2 = RGB(142, 162, 140);
        if (!ev) o.cabelo = RGB(215, 215, 228);
    }
    if (tipo == HEROI) {                                  /* uniforme classico do Chapolin */
        if (!ev) { o.cor = RGB(190, 35, 38); o.esc = RGB(112, 20, 27); o.luz = RGB(244, 91, 78); }
        o.calca = o.cor; o.calca2 = o.esc;                 /* meia-calca vermelha */
        o.bota = ev == 2 ? RGB(120, 205, 235) : RGB(170, 35, 34);
        o.pele = RGB(232, 174, 139); o.pele2 = RGB(174, 112, 91);
    }
    if (tipo == NINJA) {
        if (!ev) { o.cor = RGB(46, 46, 62); o.esc = RGB(28, 28, 40); o.luz = RGB(100, 100, 130); }
        o.calca = o.cor; o.calca2 = o.esc; o.bota = RGB(24, 22, 32);
    }
    if (tipo == LOBO) {
        if (!ev) { o.cor = RGB(120, 84, 56); o.esc = RGB(80, 54, 38); o.luz = RGB(175, 135, 95); }
        else { o.pele = RGB(r, g, b); o.pele2 = o.esc; }              /* pelagem */
        o.calca = ev ? o.cor : RGB(65, 80, 115); o.calca2 = ev ? o.esc : RGB(45, 55, 85);
    }
    if (tipo == BRUXA) {
        if (!ev) { o.cor = RGB(70, 40, 95); o.esc = RGB(45, 26, 64); o.luz = RGB(140, 100, 175); }
        o.calca = o.cor; o.calca2 = o.esc; o.bota = RGB(30, 22, 38);
        o.pele = RGB(190, 215, 150); o.pele2 = RGB(140, 165, 108);
        if (!ev) o.cabelo = RGB(200, 90, 35);
    }
    if (sombra) {
        o.cor = o.calca = o.pele = o.luz = o.det = RGBA(60, 40, 110, 80);
        o.esc = o.calca2 = o.pele2 = o.bota = o.cabelo = RGBA(30, 20, 60, 80);
    }
    return o;
}

/* cor da energia de cada transformacao (aura, poder, brilho) */
static void tema(int tipo, int ev, int *r, int *g, int *b)
{
    static const u8 T4[7][3][3] = {
        { {255, 220, 120}, {255, 110, 30},  {90, 220, 255} },     /* LUTADOR: fogo, raio */
        { {255, 220, 120}, {210, 60, 50},   {240, 240, 255} },    /* COWBOY: brasas, meio-dia */
        { {255, 220, 120}, {80, 230, 120},  {170, 90, 255} },     /* COVEIRO: fantasma, sombra */
        { {255, 220, 120}, {255, 110, 70},  {90, 230, 255} },     /* HEROI */
        { {255, 220, 120}, {150, 90, 230},  {60, 255, 190} },     /* NINJA */
        { {255, 220, 120}, {200, 200, 210}, {255, 40, 40} },
        { {255, 220, 120}, {90, 230, 90},   {210, 80, 255} } };
    *r = T4[tipo][ev][0]; *g = T4[tipo][ev][1]; *b = T4[tipo][ev][2];
}

/* cabeca de lobo (formas 2 e 3): centro do cranio em (x,y); boca = quanto abre */
static void cabeca_lobo(const Roupa *o, float x, float y, int ev, int dor, float boca)
{
    u64 dente = RGB(248, 244, 225);
    u64 olho = ev == 2 ? RGB(255, 40, 25) : RGB(255, 205, 40);
    T(x - 8, y - 3, x - 1, y - 8, x - 9, y - 20, o->esc);            /* orelha de tras */
    M2(x + 3, y + 4, x + 15, y + 6 + boca, 7, 3.5f, o->pele2);       /* mandibula */
    if (boca > 1.5f && !contorno) {
        T(x + 4, y + 3, x + 16, y + 3, x + 14, y + 5 + boca, RGB(120, 20, 30));
        T(x + 12, y + 6 + boca, x + 14, y + 6 + boca, x + 13, y + 2 + boca, dente);
    }
    B(x, y, 9, o->pele);
    T(x - 7, y - 1, x + 2, y + 6, x - 13, y + 10, o->pele);          /* costeleta */
    T(x - 8, y - 4, x - 2, y + 2, x - 16, y + 2, o->pele);
    M2(x + 3, y, x + 17, y + 2, 10, 5.5f, o->pele);                  /* focinho */
    T(x - 5, y - 6, x + 3, y - 8, x - 1, y - 23, o->cor);            /* orelha da frente */
    if (!contorno) {
        T(x - 3, y - 8, x + 1, y - 9, x - 1, y - 18, o->pele2);      /* dentro da orelha */
        M(x + 4, y - 3, x + 16, y, 1.6f, o->luz);                    /* brilho do focinho */
        T(x + 8, y + 4, x + 10.5f, y + 4, x + 9.5f, y + 9, dente);   /* presas */
        T(x + 13, y + 4, x + 15, y + 4, x + 14.5f, y + 8, dente);
    }
    B(x + 18, y + 1, 2.6f, TINTA);                                   /* nariz */
    if (contorno) return;
    if (dor) {
        M(x + 1, y - 4, x + 6, y - 1, 1.5f, TINTA);
        M(x + 1, y, x + 6, y - 3, 1.5f, TINTA);
    } else {
        circ(LX(x + 4), LY(y - 2), 4.5f * ps, RGBA(255, ev == 2 ? 40 : 190, 20, 40));
        T(x + 1, y - 3.5f, x + 8, y - 1, x + 3, y + .5f, olho);
        B(x + 4.5f, y - 1.5f, .8f, TINTA);
        M(x, y - 5.5f, x + 9, y - 2, 2.2f, TINTA);                   /* sobrancelha feroz */
    }
}

/* cabeca com centro em (x,y); dor = levando golpe */
static void cabeca(int tipo, const Roupa *o, float x, float y, int ev, int dor)
{
    int k;
    float v = sinf(quadro * 0.22f) * 2.5f;
    if (tipo == LUTADOR) {
        /* pontas da faixa ao vento */
        Q(x - 8, y - 5, x - 9, y - 1, x - 23, y + 1 + v, x - 22, y - 3 + v, ev == 2 ? o->det : o->esc);
        Q(x - 8, y - 3, x - 8, y + 1, x - 19, y + 9 - v, x - 20, y + 5 - v, ev == 2 ? o->det : o->cor);
    }
    if (tipo == LUTADOR && ev == 2) {                     /* cabelo longo nas costas */
        T(x - 3, y - 10, x - 10, y + 4, x - 27, y + 17 + v, o->cabelo);
        T(x - 6, y - 8, x - 9, y + 2, x - 30, y + 2 - v, o->cabelo);
    }
    if (tipo == COVEIRO) {                                /* cabelo ralo atras */
        T(x - 4, y - 7, x - 9, y + 2, x - 18, y + 7 + v, o->cabelo);
        T(x - 6, y - 8, x - 10, y - 1, x - 20, y - 1 - v, o->cabelo);
    }
    if (tipo == LOBO && ev) { cabeca_lobo(o, x - 2, y + 2, ev, dor, 2); return; }
    B(x, y, 10, o->pele);
    if (!contorno) {
        B(x - 3, y + 1, 2.6f, o->pele2);                  /* orelha */
        T(x - 6, y + 6, x + 8, y + 6, x + 2, y + 10, o->pele2);
    }
    if (tipo == LUTADOR) {
        static const float esp[5][4] = {   /* base x, ponta x, ponta y (normal, evoluido) */
            {-9, -18, -6, -12}, {-6, -13, -15, -24}, {-1, -4, -18, -31},
            {4, 6, -18, -29}, {7, 14, -12, -20} };
        for (k = 0; k < 5; k++)
            T(x + esp[k][0] - 4, y - 5, x + esp[k][0] + 4, y - 6,
              x + esp[k][1], y + esp[k][ev ? 3 : 2], o->cabelo);
        Q(x - 10, y - 8, x + 9, y - 8, x + 10.5f, y - 3, x - 10.5f, y - 3, ev == 2 ? o->det : o->cor);
        if (!contorno) Q(x - 9, y - 7.5f, x + 8, y - 7.5f, x + 8, y - 6, x - 9, y - 6, o->luz);
    } else if (tipo == COVEIRO) {                         /* cartola */
        u64 preto = ev == 2 ? o->cor : RGB(48, 40, 62);
        Q(x - 9, y - 26, x + 8, y - 24, x + 9, y - 8, x - 8, y - 8, preto);
        M(x - 14, y - 7, x + 15, y - 8, 4, preto);
        if (!contorno) {
            Q(x - 8.4f, y - 14, x + 8.6f, y - 14, x + 9, y - 10, x - 8.2f, y - 10, o->det);
            M(x - 5, y - 22, x - 4, y - 17, 1.5f, RGB(120, 110, 145));
        }
    } else if (tipo == LOBO) {
        if (!ev) {                                        /* humano: cabelo, costeleta e barba */
            T(x - 7, y - 3, x - 1, y + 9, x - 13, y + 7, o->cabelo);
            T(x - 3, y + 6, x + 7, y + 7, x + 2, y + 13, o->cabelo);
            for (k = 0; k < 4; k++)
                T(x - 11 + k * 5, y - 5, x - 3 + k * 5, y - 7, x - 12 + k * 5, y - 16, o->cabelo);
        }
    } else if (tipo == BRUXA) {                           /* cabelo e chapeu pontudo */
        u64 pano = RGB(40, 24, 58);
        T(x - 5, y - 7, x - 6, y + 6, x - 21, y + 15, o->cabelo);
        M(x - 16, y - 7, x + 17, y - 8, 3.5f, pano);
        T(x - 9, y - 8, x + 9, y - 8, x - 6, y - 31, pano);
        T(x - 6, y - 31, x - 2, y - 24, x - 17, y - 27, pano);
        M(x - 8, y - 11, x + 8, y - 11, 3, o->det);
    } else if (tipo == NINJA) {                           /* capuz, mascara e faixa */
        float v = sinf(quadro * 0.22f) * 3;
        Q(x - 10, y - 9, x + 7, y - 11, x + 11, y - 3, x - 11, y - 1, o->cor);
        Q(x - 9, y + 2, x + 11, y + 2, x + 7, y + 10, x - 6, y + 9, o->esc);
        M(x - 10, y - 5, x + 11, y - 5, 3, o->det);
        M(x - 10, y - 5, x - 22, y - 2 + v, 2.5f, o->det);
        M(x - 10, y - 4, x - 19, y + 5 - v, 2.5f, o->det);
    } else if (tipo == HEROI) {                           /* Chapolin: capuz, antenas com mola e bolinhas */
        u64 amar = ev == 2 ? RGB(130, 235, 255) : RGB(255, 205, 50);
        float sw = sinf(quadro * 0.18f) * 1.8f + (dor ? 2.0f : 0.0f);
        /* capuz vermelho envolvendo a cabeca, com costura e abertura do rosto */
        Q(x - 12, y + 3, x - 12, y - 12, x - 5, y - 17, x + 7, y - 16, o->cor);
        Q(x + 7, y - 16, x + 12, y - 10, x + 12, y + 3, x + 7, y + 6, o->cor);
        M(x - 11, y + 3, x + 11, y + 3, 3.8f, o->esc);
        if (!contorno) {
            M(x - 10, y - 10, x - 6, y - 15, 1.4f, o->luz);
            M(x + 7, y - 14, x + 10, y - 8, 1.3f, o->luz);
        }
        /* molas desenhadas em zigue-zague, como na roupa classica */
        M(x - 3, y - 13, x - 4 + sw, y - 17, 1.7f, RGB(205, 205, 195));
        M(x - 4 + sw, y - 17, x - 7 + sw, y - 20, 1.7f, RGB(205, 205, 195));
        M(x - 7 + sw, y - 20, x - 5 + sw, y - 23, 1.7f, RGB(205, 205, 195));
        M(x + 3, y - 13, x + 4 + sw, y - 17, 1.7f, RGB(205, 205, 195));
        M(x + 4 + sw, y - 17, x + 7 + sw, y - 20, 1.7f, RGB(205, 205, 195));
        M(x + 7 + sw, y - 20, x + 5 + sw, y - 23, 1.7f, RGB(205, 205, 195));
        B(x - 5 + sw, y - 25, 3.1f, amar);
        B(x + 5 + sw, y - 25, 3.1f, amar);
        if (!contorno) {
            M(x - 9, y - 7, x + 10, y - 7, 1.5f, amar);
            B(x - 6 + sw, y - 26, 1.1f, RGB(255, 255, 255));
            B(x + 4 + sw, y - 26, 1.1f, RGB(255, 255, 255));
        }
    } else {
        u64 couro = ev == 2 ? o->cor : ev == 1 ? RGB(44, 36, 46) : RGB(135, 85, 42);
        u64 claro = ev == 2 ? RGB(255, 255, 255) : ev == 1 ? RGB(110, 80, 96) : RGB(180, 122, 65);
        T(x - 10, y - 4, x - 5, y - 4, x - 9, y + 6, o->cabelo);
        Q(x - 9, y - 18, x - 3, y - 20, x - 3, y - 7, x - 10, y - 7, couro);
        Q(x - 3, y - 20, x + 3, y - 16, x + 3, y - 7, x - 3, y - 7, couro);
        Q(x + 3, y - 16, x + 9, y - 19, x + 10, y - 7, x + 3, y - 7, couro);
        M(x - 17, y - 8, x + 18, y - 8, 4.5f, couro);     /* aba */
        M(x - 17, y - 9, x - 20, y - 11, 3, couro);
        M(x + 18, y - 9, x + 21, y - 11, 3, couro);
        if (!contorno) {
            Q(x - 9, y - 13, x + 9, y - 13, x + 10, y - 10, x - 10, y - 10, o->det);
            M(x - 7, y - 17, x - 4, y - 18, 1.5f, claro);
        }
    }
    if (contorno) return;
    if (dor) {                                            /* olho fechado e boca aberta */
        M(x + 3, y - 2, x + 7, y + 1, 1.5f, TINTA);
        M(x + 3, y + 2, x + 7, y - 1, 1.5f, TINTA);
        B(x + 5, y + 6, 2.2f, TINTA);
    } else if (tipo == COVEIRO) {                         /* olheira, olho brilhando, costura */
        B(x + 4.5f, y, 3.4f, TINTA);
        B(x + 5.2f, y, 1.7f, ev == 2 ? RGB(235, 190, 255) : ev ? RGB(150, 255, 180) : RGB(140, 255, 120));
        M(x + 1, y - 4.5f, x + 9, y - 2, 1.6f, TINTA);
        M(x + 2, y + 6, x + 8, y + 5.5f, 1, TINTA);
        M(x + 3.5f, y + 4.5f, x + 3.5f, y + 7.5f, .8f, TINTA);
        M(x + 6, y + 4.5f, x + 6, y + 7, .8f, TINTA);
    } else {
        B(x + 4.5f, y, 2.1f, RGB(255, 255, 255));
        B(x + 5.1f, y + 0.2f, 1.3f, ev == 2 ? RGB(150, 60, 240) : ev ? RGB(0, 170, 200) : TINTA);
        M(x + 1.5f, y - 3.8f, x + 8, y - 2.4f, 1.6f, TINTA);   /* sobrancelha */
        M(x + 4, y + 5.8f, x + 7.5f, y + 5.2f, 1.2f, TINTA);   /* boca */
    }
    B(x + 9.5f, y + 2.5f, 1.8f, o->pele);                 /* nariz */
}

/* pata em tres partes: ombro/quadril, duas juntas e a pata com garras */
static void pata(const Roupa *o, float qx, float qy, float ax, float ay, float bx, float by,
                 float fx, float fy, int traseira, int perto)
{
    u64 c = perto ? o->cor : o->esc;
    int k;
    M2(qx, qy, ax, ay, traseira ? 14 : 11, traseira ? 8 : 7, c);
    M2(ax, ay, bx, by, traseira ? 8 : 7, 4.8f, c);
    M2(bx, by, fx, fy - 3, 4.8f, 5, c);
    M2(fx - 1, fy - 2.5f, fx + 5, fy - 2.5f, 6.5f, 5, c);
    for (k = 0; k < 3; k++)
        T(fx + 4, fy - 5 + k * 1.8f, fx + 4, fy - 3 + k * 1.8f, fx + 10, fy - 3 + k * 2.1f,
          RGB(240, 232, 205));
}

/* lobisomem de quatro: formas 2 e 3 */
static void lobo_quatro(const Fighter *p, const Roupa *o, int ev)
{
    int dor = p->stun > 0 || p->preso, k;
    int correndo = !p->morte && p->ground && fabsf(p->vx) > 1, uivo = p->uivo > 0 || p->trans > 0;
    int bote = p->dash > 0, mergulho = p->atk && p->baixo;
    int golpe = p->atk && !p->arma && !p->baixo && p->atk <= (p->strong ? 10 : 8);
    int arma_golpe = p->atk && !golpe && !bote && !mergulho && !p->arma;
    int baixa = p->defendendo || arma_golpe || (bote && p->dash > p->duracao);
    float t = quadro * 0.34f, resp = p->morte ? 0 : sinf(quadro * 0.08f);
    float sobe = correndo ? -fabsf(sinf(t)) * 4 : resp * .8f;
    float hy = -27 + sobe + (baixa ? 3 : 0), sy = -29 + sobe + (baixa ? 8 : 0);  /* quadril e ombro */
    float hx = -17, sx = 11;
    float cx = 28, cy = -38 + sobe + (baixa ? 11 : 0), boca = 1 + (resp > 0 ? resp : 0);
    float pf[4][2], rabo = sinf(quadro * 0.14f) * 4;    /* patas: 0,1 traseiras; 2,3 dianteiras */

    if (p->atk || bote) boca = 5;
    if (dor) { cx = 22; cy = -40; boca = 4; }
    if (uivo) { cx = 22; cy = -52 + resp; boca = 7; }

    for (k = 0; k < 4; k++) {
        int frente = k >= 2, perto = k & 1;
        float base = frente ? 15 : -18, a = t + (frente ? 2.6f : 0) + perto * .6f;
        pf[k][0] = base + (perto ? 5 : -5);
        pf[k][1] = 0;
        if (correndo) {
            pf[k][0] = base + sinf(a) * 12;
            pf[k][1] = cosf(a) > 0 ? -cosf(a) * 9 : 0;
        }
        if (!p->ground || bote) {                       /* esticado no salto */
            pf[k][0] = frente ? 30 + perto * 5 : -34 + perto * 5;
            pf[k][1] = frente ? -17 + perto * 4 : -9 - perto * 3;
        }
        if (mergulho && frente) { pf[k][0] = 20 + perto * 6; pf[k][1] = 3; }
    }
    if (golpe) {                                        /* patada */
        pf[3][0] = p->up ? 20 : p->strong ? 36 : 31;
        pf[3][1] = p->up ? -55 : p->strong ? -24 : -19;
    }
    if (arma_golpe) { pf[3][0] = 14; pf[3][1] = -30; }  /* prepara */

    for (k = 0; k < 3; k += 2) {                        /* patas do lado de la */
        float qx = k ? sx - 3 : hx + 3, qy = k ? sy : hy, fx = pf[k][0], fy = pf[k][1];
        if (k) pata(o, qx, qy, (qx + fx) / 2 - 6, (qy + fy) / 2, fx - 2, fy - 8, fx, fy, 0, 0);
        else pata(o, qx, qy, (qx + fx) / 2 + 9, (qy + fy) / 2 - 1, fx - 6, (qy + fy * 3) / 4 + 1, fx, fy, 1, 0);
    }
    /* rabo peludo */
    M2(hx - 6, hy - 4, hx - 17, hy - 9 + rabo * .5f, 8, 12, o->cor);
    M2(hx - 17, hy - 9 + rabo * .5f, hx - 29, hy - 7 + rabo, 12, 7, o->cor);
    T(hx - 27, hy - 11 + rabo, hx - 28, hy - 3 + rabo, hx - 40, hy - 4 + rabo * 1.4f, o->cor);
    /* corpo: garupa, barriga fina e peito largo */
    M2(hx, hy, -2, (hy + sy) / 2 - 1, 22, 17, o->cor);
    M2(-2, (hy + sy) / 2 - 1, sx, sy, 17, 27, o->cor);
    B(sx, sy, 13.5f, o->cor);
    M2(sx + 2, sy - 3, cx - 3, cy + 2, 19, 12, o->cor);              /* pescoco */
    for (k = 0; k < 9; k++) {                                        /* crina eriçada */
        float q = k / 8.0f;
        float bx = hx - 4 + (cx - 7 - hx) * q;
        float by = q < .72f ? hy - 9 + (sy - 12 - hy + 9) * (q / .72f)
                            : sy - 12 + (cy - 6 - sy + 12) * ((q - .72f) / .28f);
        float alt = 4 + q * 6 + (ev == 2 ? 3 : 0) + (k & 1) * 2;
        T(bx - 4, by + 3, bx + 4, by + 2, bx - 6, by - alt, o->cor);
    }
    for (k = 0; k < 4; k++) {                                        /* tufos do peito */
        float bx = sx + 6 - k * 3.5f, by = sy + 6 + k * 2;
        T(bx - 4, by, bx + 5, by - 3, bx - 3, by + 9, o->cor);
    }
    if (!contorno) {
        M2(sx + 9, sy + 1, sx - 2, sy + 9, 8, 4, o->esc);            /* sombra do peito */
        M(hx - 2, hy - 8, -3, (hy + sy) / 2 - 6, 2, o->luz);         /* luz do lombo */
        M(-3, (hy + sy) / 2 - 6, sx + 3, sy - 10, 2, o->luz);
        for (k = 0; k < 3; k++)                                      /* riscos de pelo */
            M(-12 + k * 7, hy - 1 + k, -16 + k * 7, hy + 5 + k, 1.2f, o->esc);
        if (p->morte || (p->hp > 0 && p->hp < 45)) {
            M(sx - 2, sy - 2, sx + 5, sy + 6, 1.6f, RGB(150, 8, 14));
            M(sx + 2, sy - 4, sx + 8, sy + 2, 1.4f, RGB(150, 8, 14));
        }
    }
    cabeca_lobo(o, cx, cy, ev, dor, boca);
    for (k = 1; k < 4; k += 2) {                        /* patas do lado de ca */
        float qx = k > 1 ? sx : hx, qy = k > 1 ? sy : hy, fx = pf[k][0], fy = pf[k][1];
        if (k > 1) pata(o, qx, qy + 1, (qx + fx) / 2 - 6, (qy + fy) / 2 + 1, fx - 2, fy - 8, fx, fy, 0, 1);
        else pata(o, qx, qy + 1, (qx + fx) / 2 + 9, (qy + fy) / 2, fx - 6, (qy + fy * 3) / 4 + 1, fx, fy, 1, 1);
    }
    if (golpe && !contorno)                             /* riscos da garra */
        for (k = -1; k <= 1; k++) {
            float ax = pf[3][0] + 8, ay = pf[3][1] + k * 6;
            T(ax - 12, ay - 12, ax + 9, ay, ax - 8, ay - 8, RGBA(255, 250, 225, 90));
        }
}

static void perna(const Roupa *o, int tipo, float qx, float qy, float jx, float jy,
                  float fx, float fy, int frente)
{
    u64 c = frente ? o->calca : o->calca2;
    M2(qx, qy + 1, jx, jy, 10, 6.5f, c);                  /* coxa */
    M2(jx, jy, fx, fy - 4, 6.5f, 4.5f, c);                /* canela */
    M2(jx, jy + 1, (jx + fx) / 2 - 1, (jy + fy) / 2 - 2, 5, 6.8f, c);   /* panturrilha */
    M(fx, fy - 7, fx, fy - 3, 8, o->bota);                /* cano */
    M(fx, fy - 3, fx + 6, fy - 2.5f, 5.5f, o->bota);      /* pe */
    if (!contorno) {
        M2(qx - 1, qy + 2, jx - 1, jy + 1, 1.3f, 1.0f, o->luz);
        M(fx - 2, fy - 6, fx - 2, fy - 3, 1.0f, o->luz);
    }
    if (!contorno && tipo == COWBOY) {
        M(fx - 3, fy - 8, fx + 3, fy - 8, 1.5f, RGB(190, 130, 70));
        B(fx - 5, fy - 3, 1.7f, RGB(230, 210, 120));      /* espora */
    }
}

static void braco(const Roupa *o, int tipo, float ox_, float oy_, float cx, float cy,
                  float hx, float hy, int frente, float mao)
{
    u64 c = frente ? o->cor : o->esc;
    u64 ante = tipo != LUTADOR ? c : frente ? o->pele : o->pele2;
    B(ox_, oy_, 4.2f, c);                                 /* ombro */
    M2(ox_, oy_, cx, cy, 7, 4.8f, c);
    M2(cx, cy, hx, hy, 5.8f, 3.6f, ante);
    if (tipo == LUTADOR)                                  /* faixa no pulso */
        M(cx + (hx - cx) * .6f, cy + (hy - cy) * .6f, hx, hy, 6, o->bota);
    B(hx, hy, mao, tipo != LUTADOR ? (frente ? o->pele : o->pele2) : (frente ? o->cor : o->esc));
    if (!contorno) {
        M2(ox_ + 1, oy_ - 1, cx, cy - 1, 1.4f, 1.0f, o->luz);
        if (tipo == HEROI) M(hx - 1, hy - 1, hx + 1, hy - 1, 1.0f, RGB(255, 205, 160));
    }
}

/* desenha o boneco de p com os pes em (x,pe); i = lado (0 vermelho, 1 azul) */
#include "modelo3d.h"
static void boneco(const Fighter *p, int i, float x, float pe, float escala)
{
    /* Todos os sete personagens, inclusive Chapolin e as formas do lobisomem,
       usam o mesmo renderer poligonal low-poly. */
    boneco3d(p, i, x, pe, escala);
    return;
#if 0 /* Renderer 2D legado: mantido no arquivo, mas nao compilado nem usado. */
    int ev = p->evo, tipo = kit[i], k;
    float s = ev == 2 ? (tipo == LOBO ? 1.45f : 1.3f) : ev ? 1.2f : 1.0f;
    Roupa o = roupa(tipo, i, ev);
    float anda = quadro * 0.32f;
    int andando = !p->morte && p->ground && fabsf(p->vx) > 1, dor = p->stun > 0 || p->preso;
    int armado = tipo == COWBOY, agarrando = p->agarra > 0 || p->segura > 0;
    int mec = tipo == HEROI, golpe_chave = mec && p->atk && p->arma;
    int tiro = p->atk && p->arma && tipo != COVEIRO && tipo != LOBO && !mec;
    int cova = tipo == COVEIRO, avanco = p->dash > 0;
    int mergulho = p->atk && p->baixo;                    /* golpe para baixo */
    int ativo = (p->atk && !p->arma && (p->baixo || p->atk <= (p->strong ? 10 : 8))) || avanco
                || (golpe_chave && p->atk <= 12);
    int prepara = p->atk && !ativo && !tiro && !(cova && p->arma);
    int poder = p->trans > 0;
    float ux = 0.85f, uy = 0.5f;                          /* para onde a arma aponta */
    int chute = tipo == LUTADOR && ativo && p->strong && !p->up && !mergulho;
    float resp = p->morte ? 0 : andando ? -fabsf(sinf(anda)) * 2 : sinf(quadro * 0.08f) * 1.0f;
    float inc = avanco ? 8 : dor ? -5 : chute ? -5 : ativo ? 4 : prepara ? -2 : andando ? 3 : 0;
    float qy = -25 + resp * .5f, oy_ = -40 + resp, cy = -51 + resp;
    float j[2][2], fo[2][2];                              /* joelhos e pes: 0 tras, 1 frente */
    float cot[2][2], mao[2][2], tm = 4.2f, hx, hy;

    px0 = x; py0 = pe; pd = p->face; ps = s * escala;

    for (k = 0; k < 2; k++) {
        float lado = k ? 1 : -1;
        if (!p->ground) {
            fo[k][0] = k ? 7 : -11;  fo[k][1] = k ? (p->vy < 0 ? -10 : -3) : -5;
            j[k][0] = k ? 10 : -4;   j[k][1] = k ? -15 : -11;
        } else if (andando) {
            float a = anda + k * 3.1416f, sobe = cosf(a) > 0 ? cosf(a) * 6 : 0;
            fo[k][0] = sinf(a) * 11; fo[k][1] = -sobe;
            j[k][0] = fo[k][0] * .5f + 3 + sobe * .5f; j[k][1] = -10 - sobe * .6f;
        } else {
            fo[k][0] = lado * 8 - 1; fo[k][1] = 0;
            j[k][0] = lado * 6 + 2;  j[k][1] = -9;
        }
    }
    if (chute) {
        fo[1][0] = 36 / s; fo[1][1] = -20 / s; j[1][0] = 17; j[1][1] = -20;
        fo[0][0] = -6; fo[0][1] = 0; j[0][0] = -1; j[0][1] = -9;
    }
    if (tipo == HEROI && p->ground && !andando) {
        /* Chapolin fica ereto, com os pes proximos, sem guarda de lutador. */
        fo[0][0] = -4; fo[1][0] = 4;
        fo[0][1] = 0;  fo[1][1] = 0;
        j[0][0] = -3;  j[1][0] = 3;
        j[0][1] = -10; j[1][1] = -10;
    } else if (tipo == HEROI && andando) {
        fo[0][0] *= 0.62f; fo[1][0] *= 0.62f;
        j[0][0] *= 0.72f;  j[1][0] *= 0.72f;
    }

    if (mergulho) {
        if (tipo == LUTADOR) {                            /* voadora para baixo */
            fo[1][0] = 22; fo[1][1] = 6;  j[1][0] = 13; j[1][1] = -6;
            fo[0][0] = -6; fo[0][1] = -13; j[0][0] = 5; j[0][1] = -11;
        } else {                                          /* pernas recolhidas */
            fo[1][0] = -5;  fo[1][1] = -14; j[1][0] = 9; j[1][1] = -15;
            fo[0][0] = -13; fo[0][1] = -9;  j[0][0] = 0; j[0][1] = -11;
        }
    }

    /* guarda */
    cot[0][0] = -2 + inc; cot[0][1] = oy_ + 10; mao[0][0] = 7 + inc;  mao[0][1] = oy_ + 3;
    cot[1][0] = 8 + inc;  cot[1][1] = oy_ + 9;  mao[1][0] = 15 + inc; mao[1][1] = oy_ + 1;
    if (andando) { mao[0][0] += sinf(anda) * 5; mao[1][0] -= sinf(anda) * 5; }
    if (!p->ground) { mao[0][0] = -13; mao[0][1] = oy_ - 2; cot[0][0] = -10; cot[0][1] = oy_ + 5; }
    if (dor) {
        mao[0][0] = -16; mao[0][1] = oy_ - 8; cot[0][0] = -12; cot[0][1] = oy_ + 2;
        mao[1][0] = 9;   mao[1][1] = oy_ - 11; cot[1][0] = 6;  cot[1][1] = oy_ + 1;
    }
    if (prepara) { cot[1][0] = -10; cot[1][1] = oy_ + 7; mao[1][0] = -2; mao[1][1] = oy_ + 4; }
    if (armado && ev == 2 && !ativo) {                    /* calibre 12 nas duas maos */
        mao[0][0] = 2 + inc;  mao[0][1] = oy_ + 10; cot[0][0] = -7 + inc; cot[0][1] = oy_ + 9;
        mao[1][0] = 13 + inc; mao[1][1] = oy_ + 6;  cot[1][0] = 8 + inc;  cot[1][1] = oy_ + 11;
        ux = 0.93f; uy = -0.36f;
    } else if (armado && ev == 1) {                       /* segunda pistola atras */
        mao[0][0] = -13 + inc; mao[0][1] = oy_ + 9; cot[0][0] = -9 + inc; cot[0][1] = oy_ + 5;
    }
    if (tiro && tipo == LUTADOR) {                        /* as duas maos lancam o poder */
        float ax = p->up ? 6 : 22, ay = p->up ? oy_ - 18 : oy_ + 3;
        mao[1][0] = ax; mao[1][1] = ay;     cot[1][0] = p->up ? 11 : 12; cot[1][1] = oy_ + 4;
        mao[0][0] = ax - 4; mao[0][1] = ay + 6; cot[0][0] = -1;          cot[0][1] = oy_ + 10;
        ux = p->up ? 0 : 1; uy = p->up ? -1 : 0;
    } else if (tiro && armado) {
        float coice = p->atk <= 12 && p->atk > 9 ? 3 : 0;
        ux = p->up ? 0 : 1; uy = p->up ? -1 : 0;
        mao[1][0] = p->up ? 8 : 20 - coice; mao[1][1] = p->up ? oy_ - 16 + coice : oy_ + 2;
        cot[1][0] = p->up ? 11 : 10;        cot[1][1] = p->up ? oy_ - 6 : oy_ + 6;
        if (ev == 2) {
            mao[0][0] = p->up ? 6 : 5 - coice; mao[0][1] = p->up ? oy_ - 2 : oy_ + 7;
            cot[0][0] = -4; cot[0][1] = oy_ + 9;
        } else if (ev == 1) {
            mao[0][0] = p->up ? -8 : 17; mao[0][1] = p->up ? oy_ - 14 : oy_ + 10;
            cot[0][0] = p->up ? -9 : 4;  cot[0][1] = p->up ? oy_ - 3 : oy_ + 12;
        }
    } else if (mergulho) {
        mao[0][0] = -14; mao[0][1] = oy_ - 9; cot[0][0] = -10; cot[0][1] = oy_;
        if (tipo == COWBOY) {                             /* soco para baixo */
            mao[1][0] = 13; mao[1][1] = 1; cot[1][0] = 11; cot[1][1] = oy_ + 14; tm = 8;
        } else {
            mao[1][0] = -2; mao[1][1] = oy_ - 13; cot[1][0] = 8; cot[1][1] = oy_ - 5;
        }
    } else if (ativo && !chute) {
        hx = p->up ? 6 : 39 / s; hy = p->up ? oy_ - 32 / s : oy_ + 3;
        mao[1][0] = hx; mao[1][1] = hy; tm = p->strong ? 7.5f : 6;
        cot[1][0] = (inc + 3 + hx) / 2; cot[1][1] = (oy_ + 3 + hy) / 2;
    }
    if (p->defendendo) {                                  /* bracos cruzados na frente */
        cot[0][0] = 7;  cot[0][1] = oy_ + 9; mao[0][0] = 15; mao[0][1] = oy_ - 5;
        cot[1][0] = 14; cot[1][1] = oy_ + 8; mao[1][0] = 11; mao[1][1] = oy_ - 7;
        ux = 0.2f; uy = -0.98f;
    }
    if (agarrando) {                                      /* maos abertas para pegar */
        float alto = p->segura ? -6 : 0;
        cot[0][0] = 6;  cot[0][1] = oy_ + 7; mao[0][0] = 20; mao[0][1] = oy_ + 6 + alto;
        cot[1][0] = 14; cot[1][1] = oy_ + 3; mao[1][0] = 25; mao[1][1] = oy_ - 2 + alto;
        tm = 5.5f;
    }
    if (poder) {                                          /* pose de poder */
        for (k = 0; k < 2; k++) {
            float l = k ? 1 : -1;
            cot[k][0] = l * 13; cot[k][1] = oy_ + 8; mao[k][0] = l * 19; mao[k][1] = oy_ - 1;
        }
        ux = 0.5f; uy = -0.86f;
    }

    if (cova) {                                           /* onde vai a pa */
        ux = 0.5f; uy = 0.87f;                            /* apoiada no chao, a frente */
        if (!dor) { mao[1][0] = 12 + inc; mao[1][1] = oy_ - 1; cot[1][0] = 7 + inc; cot[1][1] = oy_ + 9; }
        if (prepara) { mao[1][0] = -3; mao[1][1] = oy_ - 9; cot[1][0] = -9; cot[1][1] = oy_ + 1;
                       ux = -0.95f; uy = -0.31f; }
        if (mergulho) { mao[1][0] = 10; mao[1][1] = oy_ + 14; cot[1][0] = 13; cot[1][1] = oy_ + 4;
                        ux = 0.2f; uy = 0.98f; }
        else if (avanco) { mao[1][0] = 17; mao[1][1] = oy_ + 5; cot[1][0] = 8; cot[1][1] = oy_ + 7;
                           ux = p->up ? 0.6f : 0.99f; uy = p->up ? -0.8f : 0.1f; }
        else if (ativo) { mao[1][0] = p->up ? 7 : 19; mao[1][1] = p->up ? oy_ - 14 : oy_ + 3;
                          cot[1][0] = p->up ? 12 : 11; cot[1][1] = p->up ? oy_ - 3 : oy_ + 6;
                          ux = p->up ? 0 : 1; uy = p->up ? -1 : 0; }
        if (p->defendendo) { mao[1][0] = 15; mao[1][1] = oy_ + 1; ux = 0.1f; uy = -0.99f; }
        if (p->invoca || poder) { mao[1][0] = 13; mao[1][1] = oy_ - 13; cot[1][0] = 14; cot[1][1] = oy_;
                                  ux = 0.15f; uy = -0.99f; }
    }

    if (mec) {                                            /* Chapolin: postura tranquila, marreta classica */
        ux = 0.38f; uy = -0.92f;                          /* marreta em pe, a frente do rosto */
        if (!p->atk && !p->defendendo && !agarrando && !poder && !dor) {
            cot[0][0] = -10; cot[0][1] = oy_ + 8;
            mao[0][0] = -5;  mao[0][1] = oy_ + 15;        /* mao esquerda na cintura */
            cot[1][0] = 10;  cot[1][1] = oy_ + 8;
            mao[1][0] = 18;  mao[1][1] = oy_ + 9;        /* segura o cabo sem punhos erguidos */
        }
        if (golpe_chave) {
            if (ativo) { mao[1][0] = p->up ? 8 : 20; mao[1][1] = p->up ? oy_ - 14 : oy_ + 3;
                         cot[1][0] = 11; cot[1][1] = oy_ + 5; ux = p->up ? 0 : 1; uy = p->up ? -1 : 0; }
            else { mao[1][0] = -3; mao[1][1] = oy_ - 10; cot[1][0] = -9; cot[1][1] = oy_ + 1;
                   ux = -0.95f; uy = -0.31f; }
        }
        if (p->soando) { mao[1][0] = 17; mao[1][1] = oy_ - 6; cot[1][0] = 10; cot[1][1] = oy_ + 5; }
    }

    for (k = 0; k < 2; k++) {
        if (tipo == HEROI) { j[k][1] *= 1.08f; fo[k][1] *= 1.05f; } /* pernas mais curtas */
        else { j[k][1] *= 1.4f; fo[k][1] *= 1.25f; }               /* proporcao dos demais */
    }

    if (p->pazada && p->atk) {                            /* pa desce de cima para a frente */
        float q = fminf((20 - p->atk) / 11.0f, 1.0f), a = -2.3f + q * q * 2.9f;
        ux = cosf(a); uy = sinf(a);
        mao[1][0] = 9 + ux * 16; mao[1][1] = oy_ + 2 + uy * 16;
        cot[1][0] = 7 + ux * 7;  cot[1][1] = oy_ + 5 + uy * 7;
    }
    if (avanco)                                           /* rastro fantasma do dash */
        for (k = 4; k > 0; k--) {
            float ax = -k * (p->up ? 8 : 15), ay = -24 + (p->up ? k * 9 : 0);
            circ(LX(ax), LY(ay), (17 - k * 2) * ps, RGBA(150, 90, 230, 60 - k * 9));
            circ(LX(ax + 3), LY(ay - 18), (9 - k) * ps, RGBA(150, 90, 230, 60 - k * 9));
        }

    if (ev && !p->morte) {                                /* aura da transformacao: cada personagem tem a sua */
        int ar, ag, ab;
        float bate = sinf(quadro * 0.22f) * 6, gira = quadro * 0.09f;
        tema(tipo, ev, &ar, &ag, &ab);
        for (k = 3; k > 0; k--)
            circ(x, pe - 28 * ps, (20 + k * 7.5f + bate / 3) * ps, RGBA(ar, ag, ab, ev == 2 ? 20 : 15));
        if (ev == 1 && (tipo == LUTADOR || tipo == COVEIRO)) {          /* chamas subindo em volta do corpo */
            for (k = 0; k < 7; k++) {
                float fx = (k - 3) * 6.5f, h = 20 + ((quadro * 3 + k * 37) % 22) + (k & 1 ? 8 : 0);
                float sw = sinf(quadro * 0.3f + k) * 3;
                tri(LX(fx - 4.5f), LY(-3), LX(fx + 4.5f), LY(-3), LX(fx + sw), LY(-3 - h), RGBA(ar, ag, ab, 95));
                tri(LX(fx - 2.5f), LY(-3), LX(fx + 2.5f), LY(-3), LX(fx + sw), LY(-3 - h * .6f), RGBA(255, 245, 210, 110));
            }
        } else if (ev == 1) {                                           /* brasas subindo (cowboy e heroi) */
            for (k = 0; k < 12; k++) {
                float t = (float)((quadro * 2 + k * 13) % 50);
                circ(LX(-16 + (k * 7) % 32 + sinf(t * .2f + k) * 3), LY(-4 - t * .95f), (2.0f - t / 40) * ps, RGBA(ar, ag, ab, 170 - (int)t * 3));
            }
        } else if (tipo == COWBOY) {                                    /* xerife: estrelas de lata girando */
            for (k = 0; k < 4; k++) {
                float a2 = gira + k * 1.5708f, ex = x + cosf(a2) * 31 * ps, ey = pe - (30 - sinf(a2) * 9) * ps;
                tri(ex - 5 * ps, ey, ex, ey - 8 * ps, ex + 5 * ps, ey, RGB(240, 240, 255));
                tri(ex - 5 * ps, ey, ex, ey + 8 * ps, ex + 5 * ps, ey, RGB(190, 190, 215));
                circ(ex, ey, 11 * ps, RGBA(ar, ag, ab, 28));
            }
        } else {                                                        /* raios e esferas (lutador, coveiro e heroi) */
            for (k = 0; k < 3; k++) {
                float a2 = k * 2.094f + (quadro / 4) * 1.3f;
                float ax = cosf(a2) * 14, ay = -26 + sinf(a2) * 20;
                float bx = cosf(a2) * 23 + 4, by = -26 + sinf(a2) * 28 - 4;
                linha(LX(ax), LY(ay), LX(bx), LY(by), 2, RGB((ar + 255) / 2, (ag + 255) / 2, (ab + 255) / 2));
                linha(LX(bx), LY(by), LX(cosf(a2) * 30 - 2), LY(-26 + sinf(a2) * 37), 1.5f, RGB(255, 255, 255));
            }
            for (k = 0; k < 3; k++) {
                float a2 = gira + k * 2.094f;
                float ex = x + cosf(a2) * 30 * ps, ey = pe - (30 - sinf(a2) * 9) * ps;
                circ(ex, ey, 6, RGBA(ar, ag, ab, 55)); circ(ex, ey, 2.5f, RGB(255, 255, 255));
            }
        }
    }

    if (tipo == LOBO && ev) {                             /* formas 2 e 3: de quatro */
        for (contorno = 1; contorno >= 0; contorno--) lobo_quatro(p, &o, ev);
        contorno = 0;
        return;
    }

    for (contorno = 1; contorno >= 0; contorno--) {
        if (ev == 2 && (tipo == HEROI || tipo == COWBOY)) {   /* capa */
            float v = sinf(quadro * 0.18f) * 4;
            Q(inc - 8, oy_ - 2, inc + 3, oy_ - 2, -9 - v, -3, -24 - v, -7 + v, o.det);
        }
        if (armado && ev == 2 && ativo) calibre12(inc - 4, oy_ + 6, -0.5f, -0.86f);  /* nas costas */
        braco(&o, tipo, inc - 5, oy_ + 1, cot[0][0], cot[0][1], mao[0][0], mao[0][1], 0, 4);
        if (armado && ev == 1 && !agarrando) {
            if (tiro) pistola(mao[0][0], mao[0][1], ux, uy);
            else pistola(mao[0][0], mao[0][1], poder ? -0.5f : -0.8f, poder ? -0.86f : 0.6f);
        }
        perna(&o, tipo, -3, qy, j[0][0], j[0][1], fo[0][0], fo[0][1], 0);
        /* tronco */
        if (tipo == HEROI) {
            /* silhueta baixa e arredondada do uniforme classico, nao de fisiculturista */
            Q(inc - 8.5f, oy_ - 1, inc + 8.5f, oy_ - 1, inc * .5f + 6.5f, oy_ + 11,
              inc * .5f - 6.5f, oy_ + 11, o.cor);
            Q(inc * .5f - 6.5f, oy_ + 11, inc * .5f + 6.5f, oy_ + 11, 8, qy + 2, -8, qy + 2, o.cor);
            M(inc - 5, oy_, inc + 5, oy_, 6.5f, o.cor);
        } else {
            Q(inc - 10, oy_ - 1, inc + 10, oy_ - 1, inc * .5f + 5.5f, oy_ + 10,
              inc * .5f - 5.5f, oy_ + 10, o.cor);          /* peito */
            Q(inc * .5f - 5.5f, oy_ + 10, inc * .5f + 5.5f, oy_ + 10, 7, qy + 2, -7, qy + 2, o.cor);
            M(inc - 6, oy_, inc + 6, oy_, 6, o.cor);
        }
        M2(inc + 1, oy_ - 1, inc * 1.2f + 1, cy + 4, 6, 5, o.pele2);    /* pescoco */
        if (tipo == HEROI) {                              /* gola alta: cobre o pescoco ate o queixo */
            M(inc + 0.5f, oy_ - 1, inc * 1.2f + 1.5f, cy + 7, 10.5f, o.cor);
            if (!contorno) {
                M(inc + 0.5f, oy_ - 2, inc * 1.2f + 1.5f, cy + 6, 2.2f, o.luz);
                M(inc - 4.5f, oy_ + 1.5f, inc + 5.5f, oy_ + 1.5f, 2.6f, ev == 2 ? RGB(130, 235, 255) : RGB(255, 205, 50));
            }
        }
        if (!contorno) {
            Q(inc - 10, oy_ - 1, inc - 4, oy_ - 1, -2, qy, -7, qy, o.esc);
            if (tipo != HEROI) {                          /* peitoral, abdomen e luz */
                u64 som = RGBA(10, 0, 30, 60);
                M(inc - 3, oy_ + 6, inc + 8, oy_ + 5, 1.3f, som);
                M(inc * .7f + 2, oy_ + 7, inc * .4f + 2, qy - 1, 1, som);
                M(inc * .6f - 1, oy_ + 11, inc * .6f + 5, oy_ + 11, 1, som);
                M(inc + 9, oy_, inc * .5f + 6, oy_ + 9, 1.6f, RGBA(255, 245, 225, 55));
            }
            if (p->morte || (p->hp > 0 && p->hp < 45)) {
                M(inc - 2, oy_ + 3, inc + 4, oy_ + 9, 1.5f, RGB(140, 5, 10));
                B(inc + 1, oy_ + 12, 2.2f, RGBA(140, 5, 10, 90));
            }
            if (tipo == LUTADOR) {                        /* gola do quimono */
                T(inc - 3, oy_ - 3, inc + 8, oy_ - 3, inc * .4f + 3, oy_ + 8, o.pele);
                M(inc - 4, oy_ - 3, inc * .4f + 3, oy_ + 8, 2.4f, RGB(245, 240, 230));
                M(inc + 9, oy_ - 3, inc * .4f + 3, oy_ + 8, 2.4f, RGB(245, 240, 230));
            } else if (tipo == COVEIRO) {                 /* camisa e botoes do casacao */
                T(inc - 1, oy_ - 3, inc + 8, oy_ - 3, inc * .4f + 4, oy_ + 7, RGB(220, 215, 200));
                B(inc * .5f + 3, oy_ + 9, 1.5f, RGB(230, 190, 80));
                B(inc * .3f + 3, oy_ + 13, 1.5f, RGB(230, 190, 80));
            } else if (tipo == BRUXA) {                   /* vestido e cinto */
                T(inc * .4f - 6, qy - 3, inc * .4f + 6, qy - 3, -16, qy + 17, o.cor);
                T(inc * .4f + 6, qy - 3, -16, qy + 17, 15, qy + 17, o.cor);
                M(inc * .4f - 7, qy - 3, inc * .4f + 7, qy - 3, 3, o.det);
            } else if (tipo == LOBO) {                    /* peito */
                T(inc - 4, oy_ - 2, inc + 9, oy_ - 2, inc * .4f + 3, oy_ + 10, o.pele);
            } else if (tipo == NINJA) {                   /* tiras cruzadas */
                M(inc - 6, oy_ - 1, inc + 7, oy_ + 13, 2.5f, o.det);
                M(inc + 8, oy_ - 1, inc - 4, oy_ + 13, 2.5f, o.det);
            } else if (tipo == HEROI) {                   /* escudo amarelo e iniciais CH */
                u64 amar = ev == 2 ? RGB(130, 235, 255) : RGB(255, 205, 50);
                u64 vermelho = RGB(170, 28, 32);
                float c = inc * .5f + 2;
                Q(c - 8, oy_ + 3, c + 8, oy_ + 3, c + 7, oy_ + 13, c - 7, oy_ + 13, amar);
                T(c - 7, oy_ + 13, c + 7, oy_ + 13, c, oy_ + 22, amar);
                /* brilho superior do escudo */
                M(c - 6, oy_ + 4, c + 5, oy_ + 4, 1.2f, RGB(255, 238, 135));
                /* letras CH vermelhas, legiveis mesmo no tamanho do PS2 */
                M(c - 5, oy_ + 6, c - 5, oy_ + 12, 2.0f, vermelho);
                M(c - 5, oy_ + 6, c - 1, oy_ + 6, 2.0f, vermelho);
                M(c - 5, oy_ + 9, c - 2, oy_ + 9, 2.0f, vermelho);
                M(c - 5, oy_ + 12, c - 1, oy_ + 12, 2.0f, vermelho);
                M(c + 1, oy_ + 6, c + 1, oy_ + 12, 2.0f, vermelho);
                M(c + 1, oy_ + 6, c + 5, oy_ + 6, 2.0f, vermelho);
                M(c + 5, oy_ + 6, c + 5, oy_ + 12, 2.0f, vermelho);
            } else {                                      /* colete e estrela */
                u64 col = RGB(105, 62, 34);
                Q(inc - 9, oy_ - 2, inc - 1, oy_ - 2, -1, qy, -7, qy, col);
                Q(inc + 10, oy_ - 2, inc + 6, oy_ - 2, 4, qy, 7, qy, col);
                T(inc + 6, oy_ + 2, inc + 9, oy_ + 7, inc + 3, oy_ + 7, RGB(255, 215, 70));
                T(inc + 6, oy_ + 9, inc + 9, oy_ + 4, inc + 3, oy_ + 4, RGB(255, 215, 70));
            }
        }
        perna(&o, tipo, 3, qy, j[1][0], j[1][1], fo[1][0], fo[1][1], 1);
        if (tipo == HEROI) {                              /* saiote/short curto que acompanha as pernas */
            u64 am = ev == 2 ? RGB(120, 205, 235) : RGB(255, 200, 45);
            u64 am2 = ev == 2 ? RGB(70, 150, 200) : RGB(205, 140, 30);
            for (k = 0; k < 2; k++) {
                float q = k ? 3 : -3;
                float ex = q + (j[k][0] - q) * .55f, ey = qy + (j[k][1] - qy) * .55f;
                Q(q - 5.5f, qy, q + 5.5f, qy, ex + 6, ey, ex - 6, ey, am);
                if (!contorno) M(ex - 5, ey - 1, ex + 5, ey - 1, 1.6f, am2);
            }
            Q(-8.5f, qy - 2, 8.5f, qy - 2, 8.5f, qy + 3, -8.5f, qy + 3, am);
        }
        if (tipo == COVEIRO) {                            /* abas compridas do casaco */
            float v = sinf(quadro * 0.15f) * 2 + (andando || avanco ? 6 : 0);
            Q(-7, qy, -1, qy, -6 - v * .5f, -5, -14 - v, -6, o.cor);
            Q(3, qy, 8, qy, 10, -7, 5, -7, o.esc);
        }
        /* cinto */
        M(-6, qy, 6, qy, 4.5f, tipo == COWBOY ? RGB(70, 42, 26) : mec ? RGB(150, 25, 30) : RGB(35, 30, 45));
        if (tipo == COWBOY) {
            if (!contorno) B(2, qy, 2.4f, RGB(255, 215, 90));   /* fivela */
            {                                                   /* coldre */
                M(-6, qy + 2, -8, qy + 10, 5.5f, RGB(95, 55, 30));
            }
        } else if (tipo == LUTADOR) {
            float v = sinf(quadro * 0.2f) * 2;
            M(-2, qy + 1, -6 - v, qy + 10, 3, RGB(35, 30, 45));
            M(0, qy + 1, 1 - v, qy + 11, 3, RGB(35, 30, 45));
        }
        if (tipo == COWBOY) {                             /* lenco */
            float v = sinf(quadro * 0.25f) * 2.5f;
            T(inc - 6, oy_ - 3, inc + 9, oy_ - 3, inc + 3, oy_ + 7, RGB(235, 225, 205));
            T(inc - 6, oy_ - 3, inc - 18, oy_ + v, inc - 7, oy_ + 2, RGB(235, 225, 205));
        }
        if (tipo == COVEIRO) {                            /* cachecol na cor do time */
            float v = sinf(quadro * 0.25f) * 3;
            T(inc - 4, oy_ - 4, inc - 3, oy_ + 2, inc - 21, oy_ - 1 + v, o.det);
            M(inc - 5, oy_ - 2, inc + 7, oy_ - 2, 4, o.det);
        }
        {                                                 /* cabeca menor, proporcional */
            float ax = px0, ay = py0, as = ps;
            px0 = LX(inc * 1.2f + 1); py0 = LY(cy); ps = as * (tipo == HEROI ? 0.82f : 0.74f);
            ps *= 0.88f;                              /* cabeca menor: proporcao mais real */
            cabeca(tipo, &o, 0, 0, ev, dor);
            if (!contorno) {
                M(-4.5f, 0, -5, 3, 3, o.pele2);               /* orelha */
                M(-3, 8, 5, 9, 2.5f, RGBA(40, 0, 20, 45));    /* sombra do queixo */
                if (p->morte || (p->hp > 0 && p->hp < 45)) {  /* ferido */
                    M(2, -6, 6, -3, 1.3f, RGB(150, 5, 10));
                    M(6, -3, 6, 4, 1, RGBA(150, 5, 10, 100));
                }
            }
            ps /= 0.88f;
            px0 = ax; py0 = ay; ps = as;
        }
        M2(inc + 6, oy_ + 1, cot[1][0], cot[1][1], 7, 4.8f, o.cor);
        if (armado && ev == 2 && poder) calibre12(mao[1][0], mao[1][1], 0.35f, -0.94f);
        else if (armado && ev == 2 && !ativo && !agarrando)
            calibre12(mao[0][0] + (mao[1][0] - mao[0][0]) * .25f,
                      mao[0][1] + (mao[1][1] - mao[0][1]) * .25f, ux, uy);
        braco(&o, tipo, inc + 6, oy_ + 1, cot[1][0], cot[1][1], mao[1][0], mao[1][1], 1, tm);
        if (armado && ev < 2 && !ativo && !agarrando) pistola(mao[1][0], mao[1][1], ux, uy);
        if (cova && !agarrando)
            pa(mao[1][0], mao[1][1], ux, uy, ev);
        if (mec && !agarrando && (golpe_chave || (!p->atk && !p->soando))) {
            marreta(mao[1][0], mao[1][1], ux, uy, ev);
            B(mao[1][0], mao[1][1], 3.8f, o.pele);
            if (!contorno) M(mao[1][0] - 2, mao[1][1] + 1, mao[1][0] + 2, mao[1][1] + 1, .9f, o.pele2);
        }
        if (mec && p->soando) {                           /* megafone */
            T(mao[1][0], mao[1][1], mao[1][0] + 16, mao[1][1] - 10,
              mao[1][0] + 16, mao[1][1] + 10, RGB(230, 235, 235));
            M(mao[1][0] + 16, mao[1][1] - 9, mao[1][0] + 16, mao[1][1] + 9, 4, o.cor);
        }
    }
    contorno = 0;

    /* acabamento extra de material: costuras, reflexos e pequenas placas.
       Mantem a silhueta original, mas deixa o boneco menos chapado. */
    if (!sombra && !p->morte) {
        u64 reflexo = RGBA(255, 245, 225, 62);
        u64 costura = RGBA(12, 8, 24, 72);
        M(inc - 7, oy_ - 2, inc - 3, oy_ - 4, 1.0f, reflexo);
        M(inc + 4, oy_ - 3, inc + 8, oy_ - 1, 1.0f, reflexo);
        M(inc - 4, oy_ + 8, inc + 3, oy_ + 8, 0.9f, costura);
        if (tipo != HEROI && tipo != BRUXA) {
            M(inc - 5, oy_ + 2, inc - 2, oy_ + 5, 1.0f, reflexo);
            M(inc + 6, oy_ + 2, inc + 8, oy_ + 5, 0.9f, costura);
        }
        /* brilho nas botas e pequenas linhas de acabamento nas pernas */
        M(fo[0][0] - 3, fo[0][1] - 2, fo[0][0] + 1, fo[0][1] - 2, 0.9f, reflexo);
        M(fo[1][0] - 3, fo[1][1] - 2, fo[1][0] + 1, fo[1][1] - 2, 0.9f, reflexo);
        if (ev) {
            int ar, ag, ab;
            tema(tipo, ev, &ar, &ag, &ab);
            M(inc - 8, oy_ - 5, inc + 7, oy_ - 5, 1.0f, RGBA(ar, ag, ab, 85));
        }
    }

    if (ativo) {                                          /* rastro do golpe */
        int pes = chute || (mergulho && tipo == LUTADOR);
        float ax = pes ? fo[1][0] : mao[1][0], ay = pes ? fo[1][1] - 4 : mao[1][1];
        if (cova || golpe_chave) { ax += ux * 30; ay += uy * 30; }       /* o golpe e na lamina */
        float vx = mergulho ? (pes ? 0.6f : 0.15f) : p->up ? 0 : 1;   /* direcao do golpe */
        float vy = mergulho ? (pes ? 0.8f : 0.99f) : p->up ? -1 : 0;
        for (k = 3; k > 0; k--)
            circ(LX(ax), LY(ay), (4 + k * (p->strong ? 4 : 2.5f)) * ps, RGBA(255, 240, 180, 24));
        for (k = -1; k <= 1; k++) {
            float lx = -vy * k * 7, ly = vx * k * 7;
            tri(LX(ax - vx * 26 + lx - vy * 1.5f), LY(ay - vy * 26 + ly + vx * 1.5f),
                LX(ax - vx * 26 + lx + vy * 1.5f), LY(ay - vy * 26 + ly - vx * 1.5f),
                LX(ax - vx * 8 + lx * .7f), LY(ay - vy * 8 + ly * .7f),
                RGBA(255, 255, 230, 75));
        }
    }
    if (tiro && tipo == LUTADOR && p->atk > 12) {                 /* energia juntando nas maos */
        float r = (22 - p->atk) * (ev == 2 ? 1.6f : 0.9f) + 2;
        int ar, ag, ab;
        tema(tipo, ev, &ar, &ag, &ab);
        circ(LX(mao[1][0] + ux * 5), LY(mao[1][1] + uy * 5), r * ps, RGBA(ar, ag, ab, 70));
        circ(LX(mao[1][0] + ux * 5), LY(mao[1][1] + uy * 5), r * .45f * ps, RGB(255, 255, 230));
    }
    if (tiro && armado) {                                 /* clarao do tiro */
        if (ev == 2) {
            if (p->atk <= 12 && p->atk > 7)
                clarao(mao[1][0] + ux * 30, mao[1][1] + uy * 30 - 2, 22);
        } else {
            if (p->atk <= 12 && p->atk > 9) clarao(mao[1][0] + ux * 20, mao[1][1] + uy * 20 - 2, 11);
            if (ev == 1 && p->atk <= 8 && p->atk > 5)
                clarao(mao[0][0] + ux * 20, mao[0][1] + uy * 20 - 2, 11);
            if (ev == 1 && p->atk <= 4 && p->atk > 1) clarao(mao[1][0] + ux * 20, mao[1][1] + uy * 20 - 2, 11);
        }
    }
#endif
}

/* rosto para os quadrados de selecao e para o painel */
static void retrato(float x, float y, float s, int tipo, int i, int ev)
{
    if (tipo != HEROI) { retrato3d(x, y + 2, s, tipo, i); return; }
    Roupa o = roupa(tipo, i, ev);
    px0 = x; py0 = y; ps = s; pd = i ? -1 : 1;
    for (contorno = 1; contorno >= 0; contorno--) {
        Q(-8, 8, 8, 8, 13, 19, -13, 19, o.cor);
        if (!contorno) {
            if (tipo == LUTADOR) T(-4, 9, 7, 9, 2, 17, o.pele);
            else if (tipo == COWBOY) T(-7, 8, 9, 8, 2, 18, RGB(235, 225, 205));
            else if (tipo == HEROI) T(-6, 11, 7, 11, 0.5f, 19, RGB(255, 205, 50));
            else { T(-4, 9, 7, 9, 2, 18, RGB(220, 215, 200)); M(-7, 10, 9, 10, 3.5f, o.det); }
        }
        cabeca(tipo, &o, 0, 0, ev, 0);
    }
    contorno = 0;
}
