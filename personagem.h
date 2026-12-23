/* desenho dos personagens: contorno escuro + cores, bracos e pernas com juntas.
   Coordenadas locais: (0,0) entre os pes, +x = para frente, -y = para cima. */
static float px0, py0, ps, pd;
static int contorno;
#define TINTA RGB(22, 14, 30)
#define BORDA 1.7f

static float LX(float x) { return px0 + x * pd * ps; }
static float LY(float y) { return py0 + y * ps; }

static void B(float x, float y, float r, u64 c)
{
    circ(LX(x), LY(y), r * ps + (contorno ? BORDA : 0), contorno ? TINTA : c);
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
    u64 aco = ev == 2 ? RGB(130, 235, 255) : ev ? RGB(255, 210, 60) : RGB(170, 175, 190);
#define PA_X(d, l) (x + ux * (d) + nx * (l))
#define PA_Y(d, l) (y + uy * (d) + ny * (l))
    M(PA_X(-11, 0), PA_Y(-11, 0), PA_X(22, 0), PA_Y(22, 0), 3.6f, mad);
    M(PA_X(-11, -5), PA_Y(-11, -5), PA_X(-11, 5), PA_Y(-11, 5), 3, mad);
    Q(PA_X(20, -7), PA_Y(20, -7), PA_X(32, -8), PA_Y(32, -8),
      PA_X(32, 8), PA_Y(32, 8), PA_X(20, 7), PA_Y(20, 7), aco);
    T(PA_X(32, -8), PA_Y(32, -8), PA_X(40, 0), PA_Y(40, 0), PA_X(32, 8), PA_Y(32, 8), aco);
    if (!contorno) M(PA_X(22, -3), PA_Y(22, -3), PA_X(34, -3), PA_Y(34, -3), 1.5f, RGB(255, 255, 255));
#undef PA_X
#undef PA_Y
}

/* chave inglesa gigante do mecanico */
static void chave(float x, float y, float ux, float uy, int ev)
{
    float nx = -uy, ny = ux;
    u64 aco = ev == 2 ? RGB(130, 235, 255) : ev ? RGB(255, 210, 60) : RGB(175, 185, 200);
#define CX(d, l) (x + ux * (d) + nx * (l))
#define CY(d, l) (y + uy * (d) + ny * (l))
    M(CX(-8, 0), CY(-8, 0), CX(26, 0), CY(26, 0), 6, aco);
    B(CX(30, 0), CY(30, 0), 8, aco);
    M(CX(31, -7), CY(31, -7), CX(43, -7), CY(43, -7), 6, aco);
    M(CX(31, 7), CY(31, 7), CX(43, 7), CY(43, 7), 6, aco);
    if (!contorno) M(CX(-6, 0), CY(-6, 0), CX(7, 0), CY(7, 0), 6.5f, RGB(40, 130, 120));
#undef CX
#undef CY
}

typedef struct { u64 cor, esc, luz, det, calca, calca2, bota, pele, pele2, cabelo; } Roupa;

static Roupa roupa(int tipo, int i, int ev)
{
    static const u8 base[2][3] = { {215, 55, 50}, {45, 105, 220} };
    int r = base[i][0], g = base[i][1], b = base[i][2];
    Roupa o;
    o.det = RGB(r, g, b);                /* a forma 3 mantem a cor do time nos detalhes */
    if (ev == 1) { r = 240; g = 180; b = 30; }
    if (ev == 2) { r = 225; g = 232; b = 255; }
    else o.det = RGB(r, g, b);
    if (tipo == COVEIRO && !ev) { r = r * 45 / 100 + 20; g = g * 45 / 100 + 14; b = b * 45 / 100 + 28; }
    o.cor = RGB(r, g, b);
    o.esc = RGB(r * 6 / 10, g * 6 / 10, b * 6 / 10);
    o.luz = RGB((r + 255) / 2, (g + 255) / 2, (b + 255) / 2);
    o.calca  = tipo == COWBOY ? RGB(70, 90, 140) : o.cor;
    o.calca2 = tipo == COWBOY ? RGB(48, 62, 100) : o.esc;
    o.bota   = tipo == COWBOY ? RGB(120, 70, 35) : RGB(55, 48, 70);
    o.pele  = RGB(245, 195, 150);
    o.pele2 = RGB(200, 145, 112);
    o.cabelo = ev == 2 ? RGB(140, 240, 255) : ev ? RGB(255, 235, 90) : RGB(60, 38, 40);
    if (tipo == COVEIRO) {
        o.calca = RGB(52, 46, 66); o.calca2 = RGB(34, 30, 46); o.bota = RGB(36, 30, 40);
        o.pele = RGB(196, 212, 184); o.pele2 = RGB(142, 162, 140);
        if (!ev) o.cabelo = RGB(215, 215, 228);
    }
    if (tipo == MECANICO) {                               /* macacao */
        o.calca = RGB(40, 130, 120); o.calca2 = RGB(26, 88, 84); o.bota = RGB(95, 65, 45);
        o.pele = RGB(170, 115, 80); o.pele2 = RGB(130, 85, 60);
    }
    return o;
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
    } else if (tipo == MECANICO) {                        /* capacete e oculos */
        Q(x - 11, y - 6, x - 8, y - 14, x + 6, y - 15, x + 11, y - 6, o->cor);
        M(x - 10, y - 6, x + 14, y - 6, 3.5f, o->esc);
        B(x + 1, y - 10, 4, RGB(90, 70, 60)); B(x + 8, y - 10, 3.5f, RGB(90, 70, 60));
        if (!contorno) { B(x + 1, y - 10, 2.4f, RGB(150, 240, 230)); B(x + 8, y - 10, 2, RGB(150, 240, 230)); }
    } else {
        u64 couro = ev == 2 ? o->cor : RGB(135, 85, 42);
        u64 claro = ev == 2 ? RGB(255, 255, 255) : RGB(180, 122, 65);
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
        B(x + 5.2f, y, 1.7f, ev == 2 ? RGB(130, 240, 255) : ev ? RGB(255, 220, 60) : RGB(140, 255, 120));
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

static void perna(const Roupa *o, int tipo, float qx, float qy, float jx, float jy,
                  float fx, float fy, int frente)
{
    u64 c = frente ? o->calca : o->calca2;
    M2(qx, qy + 1, jx, jy, 10, 6.5f, c);                  /* coxa */
    M2(jx, jy, fx, fy - 4, 6.5f, 4.5f, c);                /* canela */
    M2(jx, jy + 1, (jx + fx) / 2 - 1, (jy + fy) / 2 - 2, 5, 6.8f, c);   /* panturrilha */
    M(fx, fy - 7, fx, fy - 3, 8, o->bota);                /* cano */
    M(fx, fy - 3, fx + 6, fy - 2.5f, 5.5f, o->bota);      /* pe */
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
}

/* desenha o boneco de p com os pes em (x,pe); i = lado (0 vermelho, 1 azul) */
static void boneco(const Fighter *p, int i, float x, float pe, float escala)
{
    int ev = p->evo, tipo = kit[i], k;
    float s = ev == 2 ? 1.3f : ev ? 1.2f : 1.0f;
    Roupa o = roupa(tipo, i, ev);
    float anda = quadro * 0.32f;
    int andando = p->ground && fabsf(p->vx) > 1, dor = p->stun > 0 || p->preso;
    int armado = tipo == COWBOY, agarrando = p->agarra > 0 || p->segura > 0;
    int mec = tipo == MECANICO, golpe_chave = mec && p->atk && p->arma;
    int tiro = p->atk && p->arma && tipo != COVEIRO && !mec;
    int cova = tipo == COVEIRO, avanco = p->dash > 0;
    int mergulho = p->atk && p->baixo;                    /* golpe para baixo */
    int ativo = (p->atk && !p->arma && (p->baixo || p->atk <= (p->strong ? 10 : 8))) || avanco
                || (golpe_chave && p->atk <= 12);
    int prepara = p->atk && !ativo && !tiro && !(cova && p->arma);
    int poder = p->trans > 0;
    float ux = 0.85f, uy = 0.5f;                          /* para onde a arma aponta */
    int chute = tipo == LUTADOR && ativo && p->strong && !p->up && !mergulho;
    float resp = andando ? -fabsf(sinf(anda)) * 2 : sinf(quadro * 0.08f) * 1.0f;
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

    if (mec) {                                            /* onde vai a chave */
        ux = -0.5f; uy = -0.87f;                          /* apoiada no ombro */
        if (golpe_chave) {
            if (ativo) { mao[1][0] = p->up ? 8 : 20; mao[1][1] = p->up ? oy_ - 14 : oy_ + 3;
                         cot[1][0] = 11; cot[1][1] = oy_ + 5; ux = p->up ? 0 : 1; uy = p->up ? -1 : 0; }
            else { mao[1][0] = -3; mao[1][1] = oy_ - 10; cot[1][0] = -9; cot[1][1] = oy_ + 1;
                   ux = -0.95f; uy = -0.31f; }
        }
        if (p->soando) { mao[1][0] = 17; mao[1][1] = oy_ - 6; cot[1][0] = 10; cot[1][1] = oy_ + 5; }
    }

    for (k = 0; k < 2; k++) { j[k][1] *= 1.4f; fo[k][1] *= 1.25f; }   /* pernas longas */

    if (avanco)                                           /* rastro fantasma do dash */
        for (k = 4; k > 0; k--) {
            float ax = -k * (p->up ? 8 : 15), ay = -24 + (p->up ? k * 9 : 0);
            circ(LX(ax), LY(ay), (17 - k * 2) * ps, RGBA(150, 90, 230, 60 - k * 9));
            circ(LX(ax + 3), LY(ay - 18), (9 - k) * ps, RGBA(150, 90, 230, 60 - k * 9));
        }

    if (ev == 2) {                                        /* forma 3: energia, raios e asas duplas */
        float bate = sinf(quadro * 0.2f) * 7, gira = quadro * 0.09f;
        for (k = 3; k > 0; k--)
            circ(x, pe - 28 * ps, (21 + k * 8 + bate / 3) * ps, RGBA(110, 170, 255, 20));
        for (k = 0; k < 4; k++) {
            float c = k * 7 + bate;
            tri(LX(-4), LY(oy_ + k * 2), LX(-52 + k * 6), LY(oy_ - 36 + c),
                LX(-13), LY(oy_ + 7 + k * 3), RGBA(150, 230, 255, 90));
            tri(LX(4), LY(oy_ + k * 2), LX(46 - k * 6), LY(oy_ - 36 + c),
                LX(11), LY(oy_ + 7 + k * 3), RGBA(190, 150, 255, 60));
        }
        for (k = 0; k < 3; k++) {                         /* raios */
            float a = k * 2.094f + (quadro / 4) * 1.3f;
            float ax = cosf(a) * 14, ay = -26 + sinf(a) * 20;
            float bx = cosf(a) * 23 + 4, by = -26 + sinf(a) * 28 - 4;
            linha(LX(ax), LY(ay), LX(bx), LY(by), 2, RGB(190, 245, 255));
            linha(LX(bx), LY(by), LX(cosf(a) * 30 - 2), LY(-26 + sinf(a) * 37), 1.5f,
                  RGB(255, 255, 255));
        }
        for (k = 0; k < 3; k++) {                         /* esferas em volta */
            float a = gira + k * 2.094f;
            float ex = x + cosf(a) * 30 * ps, ey = pe - (30 - sinf(a) * 9) * ps;
            circ(ex, ey, 6, RGBA(120, 220, 255, 45)); circ(ex, ey, 2.5f, RGB(235, 255, 255));
        }
    } else if (ev) {                                      /* aura e asas */
        float bate = sinf(quadro * 0.25f) * 8;
        for (k = 3; k > 0; k--)
            circ(x, pe - 28 * ps, (19 + k * 7 + bate / 3) * ps, RGBA(255, 210, 60, 16));
        for (k = 0; k < 3; k++) {
            tri(LX(-4), LY(oy_ + k * 4), LX(-44 + k * 7), LY(oy_ - 24 + k * 13 + bate),
                LX(-16), LY(oy_ + 12 + k * 4), RGBA(255, 250, 215, 95));
            tri(LX(4), LY(oy_ + k * 4), LX(40 - k * 7), LY(oy_ - 24 + k * 13 + bate),
                LX(14), LY(oy_ + 12 + k * 4), RGBA(255, 250, 215, 55));
        }
    }

    for (contorno = 1; contorno >= 0; contorno--) {
        if (ev == 2) {                                    /* capa */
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
        Q(inc - 10, oy_ - 1, inc + 10, oy_ - 1, inc * .5f + 5.5f, oy_ + 10,
          inc * .5f - 5.5f, oy_ + 10, o.cor);                /* peito */
        Q(inc * .5f - 5.5f, oy_ + 10, inc * .5f + 5.5f, oy_ + 10, 7, qy + 2, -7, qy + 2, o.cor);
        M(inc - 6, oy_, inc + 6, oy_, 6, o.cor);
        M2(inc + 1, oy_ - 1, inc * 1.2f + 1, cy + 4, 6, 5, o.pele2);    /* pescoco */
        if (!contorno) {
            Q(inc - 10, oy_ - 1, inc - 4, oy_ - 1, -2, qy, -7, qy, o.esc);
            if (tipo == LUTADOR) {                        /* gola do quimono */
                T(inc - 3, oy_ - 3, inc + 8, oy_ - 3, inc * .4f + 3, oy_ + 8, o.pele);
                M(inc - 4, oy_ - 3, inc * .4f + 3, oy_ + 8, 2.4f, RGB(245, 240, 230));
                M(inc + 9, oy_ - 3, inc * .4f + 3, oy_ + 8, 2.4f, RGB(245, 240, 230));
            } else if (tipo == COVEIRO) {                 /* camisa e botoes do casacao */
                T(inc - 1, oy_ - 3, inc + 8, oy_ - 3, inc * .4f + 4, oy_ + 7, RGB(220, 215, 200));
                B(inc * .5f + 3, oy_ + 9, 1.5f, RGB(230, 190, 80));
                B(inc * .3f + 3, oy_ + 13, 1.5f, RGB(230, 190, 80));
            } else if (tipo == MECANICO) {                /* peitilho e alcas */
                Q(inc - 6, oy_ + 6, inc + 7, oy_ + 6, 7, qy, -7, qy, o.calca);
                M(inc - 6, oy_ + 6, inc - 8, oy_ - 2, 2.5f, o.calca);
                M(inc + 7, oy_ + 6, inc + 8, oy_ - 2, 2.5f, o.calca);
            } else {                                      /* colete e estrela */
                u64 col = RGB(105, 62, 34);
                Q(inc - 9, oy_ - 2, inc - 1, oy_ - 2, -1, qy, -7, qy, col);
                Q(inc + 10, oy_ - 2, inc + 6, oy_ - 2, 4, qy, 7, qy, col);
                T(inc + 6, oy_ + 2, inc + 9, oy_ + 7, inc + 3, oy_ + 7, RGB(255, 215, 70));
                T(inc + 6, oy_ + 9, inc + 9, oy_ + 4, inc + 3, oy_ + 4, RGB(255, 215, 70));
            }
        }
        perna(&o, tipo, 3, qy, j[1][0], j[1][1], fo[1][0], fo[1][1], 1);
        if (tipo == COVEIRO) {                            /* abas compridas do casaco */
            float v = sinf(quadro * 0.15f) * 2 + (andando || avanco ? 6 : 0);
            Q(-7, qy, -1, qy, -6 - v * .5f, -5, -14 - v, -6, o.cor);
            Q(3, qy, 8, qy, 10, -7, 5, -7, o.esc);
        }
        /* cinto */
        M(-6, qy, 6, qy, 4.5f, tipo == COWBOY ? RGB(70, 42, 26) : RGB(35, 30, 45));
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
            px0 = LX(inc * 1.2f + 1); py0 = LY(cy); ps = as * 0.74f;
            cabeca(tipo, &o, 0, 0, ev, dor);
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
        if (mec && !agarrando && (golpe_chave || (!p->atk && !p->soando)))
            chave(mao[1][0], mao[1][1], ux, uy, ev);
        if (mec && p->soando) {                           /* megafone */
            T(mao[1][0], mao[1][1], mao[1][0] + 16, mao[1][1] - 10,
              mao[1][0] + 16, mao[1][1] + 10, RGB(230, 235, 235));
            M(mao[1][0] + 16, mao[1][1] - 9, mao[1][0] + 16, mao[1][1] + 9, 4, o.cor);
        }
    }
    contorno = 0;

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
        circ(LX(mao[1][0] + ux * 5), LY(mao[1][1] + uy * 5), r * ps, RGBA(255, 220, 120, 70));
        circ(LX(mao[1][0] + ux * 5), LY(mao[1][1] + uy * 5), r * .45f * ps, RGB(255, 255, 230));
    }
    if (tiro && armado) {                                 /* clarao do tiro */
        if (ev == 2) {
            if (p->atk <= 12 && p->atk > 7)
                clarao(mao[1][0] + ux * 30, mao[1][1] + uy * 30 - 2, 22);
        } else {
            if (p->atk <= 12 && p->atk > 8) clarao(mao[1][0] + ux * 20, mao[1][1] + uy * 20 - 2, 11);
            if (ev == 1 && p->atk <= 6 && p->atk > 2)
                clarao(mao[0][0] + ux * 20, mao[0][1] + uy * 20 - 2, 11);
        }
    }
}

/* rosto para os quadrados de selecao e para o painel */
static void retrato(float x, float y, float s, int tipo, int i, int ev)
{
    Roupa o = roupa(tipo, i, ev);
    px0 = x; py0 = y; ps = s; pd = i ? -1 : 1;
    for (contorno = 1; contorno >= 0; contorno--) {
        Q(-8, 8, 8, 8, 13, 19, -13, 19, o.cor);
        if (!contorno) {
            if (tipo == LUTADOR) T(-4, 9, 7, 9, 2, 17, o.pele);
            else if (tipo == COWBOY) T(-7, 8, 9, 8, 2, 18, RGB(235, 225, 205));
            else if (tipo == MECANICO) Q(-6, 12, 7, 12, 9, 19, -9, 19, o.calca);
            else { T(-4, 9, 7, 9, 2, 18, RGB(220, 215, 200)); M(-7, 10, 9, 10, 3.5f, o.det); }
        }
        cabeca(tipo, &o, 0, 0, ev, 0);
    }
    contorno = 0;
}
