/* lutadores em 3D: malhas low-poly, luz por face e ordem por profundidade */
typedef struct { float x, y, z; } V3;
typedef struct { float x[3], y[3], z; u64 c; } Face;
/* Buffer dimensionado para os sete modelos e seus acessorios low-poly. */
static Face face3[1400];
static int nface, ordem3[1400];
static float m_x, m_y, m_s, m_d;              /* origem, escala, lado */
static V3 V(float x, float y, float z) { V3 v = { x, y, z }; return v; }
static V3 virar(V3 v) { return V(v.x * .72f - v.z * .69f, v.y, v.x * .69f + v.z * .72f); }

static void tri3(V3 a, V3 b, V3 c, V3 meio, int cor, float vies)
{
    if (sombra) cor = 0x181830;
    a = virar(a); b = virar(b); c = virar(c); meio = virar(meio);
    V3 u = V(b.x - a.x, b.y - a.y, b.z - a.z), w = V(c.x - a.x, c.y - a.y, c.z - a.z);
    V3 n = V(u.y * w.z - u.z * w.y, u.z * w.x - u.x * w.z, u.x * w.y - u.y * w.x);
    float l = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
    if (l < .001f || nface >= 1400) return;
    if (n.x * (a.x - meio.x) + n.y * (a.y - meio.y) + n.z * (a.z - meio.z) < 0) l = -l;
    n.x /= l; n.y /= l; n.z /= l;
    if (n.z <= 0) return;                               /* face de costas */
    float luz = n.x * m_d * -.35f + n.y * .55f + n.z * .6f;
    luz = .5f + .65f * (luz > 0 ? luz : 0);
    int r = ((cor >> 16) & 255) * luz, g = ((cor >> 8) & 255) * luz, bl = (cor & 255) * luz;
    Face *f3 = &face3[nface++];
    V3 p[3] = { a, b, c };
    for (int k = 0; k < 3; k++) { f3->x[k] = m_x + m_d * p[k].x * m_s; f3->y[k] = m_y - p[k].y * m_s; }
    f3->z = (a.z + b.z + c.z) / 3 + vies;
    f3->c = RGB(r > 255 ? 255 : r, g > 255 ? 255 : g, bl > 255 ? 255 : bl);
}
/* tronco de cone de 6 lados entre a e b, com tampas (raio 0 = ponta) */
static void peca(V3 a, V3 b, float ra, float rb, int cor, float vies)
{
    static const float co[6] = { 1, .5f, -.5f, -1, -.5f, .5f };
    static const float se[6] = { 0, .866f, .866f, 0, -.866f, -.866f };
    V3 d = V(b.x - a.x, b.y - a.y, b.z - a.z);
    float l = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (l < .001f) return;
    d.x /= l; d.y /= l; d.z /= l;
    V3 h = fabsf(d.y) < .9f ? V(0, 1, 0) : V(1, 0, 0);
    V3 u = V(d.y * h.z - d.z * h.y, d.z * h.x - d.x * h.z, d.x * h.y - d.y * h.x);
    float lu = sqrtf(u.x * u.x + u.y * u.y + u.z * u.z);
    u.x /= lu; u.y /= lu; u.z /= lu;
    V3 v = V(d.y * u.z - d.z * u.y, d.z * u.x - d.x * u.z, d.x * u.y - d.y * u.x);
    V3 meio = V((a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2), A[6], B[6];
    for (int k = 0; k < 6; k++) {
        float ex = u.x * co[k] + v.x * se[k], ey = u.y * co[k] + v.y * se[k], ez = u.z * co[k] + v.z * se[k];
        A[k] = V(a.x + ex * ra, a.y + ey * ra, a.z + ez * ra);
        B[k] = V(b.x + ex * rb, b.y + ey * rb, b.z + ez * rb);
    }
    for (int k = 0; k < 6; k++) {
        int j = (k + 1) % 6;
        tri3(A[k], A[j], B[k], meio, cor, vies); tri3(A[j], B[j], B[k], meio, cor, vies);
        tri3(a, A[k], A[j], meio, cor, vies);    tri3(b, B[k], B[j], meio, cor, vies);
    }
}
static void bola(float x, float y, float z, float r, int cor, float vies)
{
    peca(V(x, y - r, z), V(x, y - r * .45f, z), r * .55f, r, cor, vies);
    peca(V(x, y - r * .45f, z), V(x, y + r * .45f, z), r, r, cor, vies);
    peca(V(x, y + r * .45f, z), V(x, y + r, z), r, r * .55f, cor, vies);
}
/* Cabeca facetada: mandibula estreita, bochechas largas e testa angular. */
static void cabeca3d(float x, float y, float z, int cor, float vies)
{
    static const float cs[8] = { 1, .7071f, 0, -.7071f, -1, -.7071f, 0, .7071f };
    static const float sn[8] = { 0, .7071f, 1, .7071f, 0, -.7071f, -1, -.7071f };
    V3 a[8], b[8], c[8], centro = V(x, y, z);
    int k, j;
    for (k = 0; k < 8; k++) {
        a[k] = V(x + cs[k] * 6.0f, y - 9.0f, z + sn[k] * 5.7f);
        b[k] = V(x + cs[k] * 8.5f, y - 1.0f, z + sn[k] * 7.0f);
        c[k] = V(x + cs[k] * 7.2f, y + 7.0f, z + sn[k] * 6.0f);
    }
    for (k = 0; k < 8; k++) {
        j = (k + 1) & 7;
        tri3(a[k], a[j], b[k], centro, cor, vies);
        tri3(a[j], b[j], b[k], centro, cor, vies);
        tri3(b[k], b[j], c[k], centro, cor, vies);
        tri3(b[j], c[j], c[k], centro, cor, vies);
    }
    tri3(c[0], c[1], c[2], centro, cor, vies);
    tri3(c[0], c[2], c[3], centro, cor, vies);
    tri3(c[0], c[3], c[4], centro, cor, vies);
    tri3(c[0], c[4], c[5], centro, cor, vies);
    tri3(c[0], c[5], c[6], centro, cor, vies);
    tri3(c[0], c[6], c[7], centro, cor, vies);
}

static void boneco3d(const Fighter *p, int i, float x, float pe, float escala)
{
    /* roupa, calca, pele, detalhe, cabelo */
    static const int tab[NKIT][5] = {
        { 0xd02828, 0x30305a, 0xf0b888, 0xffc820, 0x4a2414 },   /* bruce */
        { 0x3058c0, 0x35456a, 0xf0b888, 0x9a5a22, 0x6a3a18 },   /* cowboy */
        { 0x25202c, 0x1c1a24, 0x9cc890, 0xc01828, 0xe8e8f0 },   /* vampiro */
        { 0xc82028, 0x9c1820, 0xe8ae8b, 0xffd43b, 0x3c2628 },   /* Chapolin */
        { 0x24242e, 0x1e1e28, 0xf0b888, 0xd02028, 0x181820 },   /* ninja */
        { 0x6a4a36, 0x4a3426, 0xc08858, 0xc02020, 0x6a3418 },   /* lobisomem */
        { 0x6a28a8, 0x40206a, 0x8cc060, 0xd02848, 0xe87018 } }; /* bruxa */
    int tipo = kit[i], k, ev = p->evo;
    const int *c = tab[tipo];
    int andando = p->ground && fabsf(p->vx) > 1, golpe = p->atk > 0, dor = p->stun > 0;
    int chapolin = tipo == HEROI;
    float t = quadro * .32f, inc = dor ? -5 : golpe ? 5 : andando ? 3 : 0;
    float resp = sinf(quadro * .08f) * .7f, y = resp;
    /* Silhuetas distintas: lobisomem e bruxa mais altos; Chapolin mais baixo. */
    static const float altura[NKIT] = { 1.00f, 1.03f, 1.02f, .94f, .98f, 1.12f, 1.08f };
    nface = 0; m_x = x; m_y = pe; m_d = p->face;
    m_s = escala * altura[tipo] * (ev == 2 ? 1.12f : ev ? 1.06f : 1.0f);

    /* As duas evolucoes do lobisomem usam uma malha quadrupede low-poly. */
    if (tipo == LOBO && ev) {
        float passo = andando ? sinf(t) * 5.5f : 0;
        float frente = golpe ? 5 : 0;
        /* tronco alongado, peito e cauda */
        peca(V(-13, 27, 0), V(12, 35, 0), 8.5f, 9.5f, c[0], 0);
        peca(V(7, 34, 0), V(19, 31, 0), 7.5f, 6.0f, c[2], 1);
        peca(V(-12, 31, 0), V(-25, 39 + sinf(t) * 2, 0), 5.0f, 1.0f, c[4], -2);
        /* quatro patas articuladas, duas em cada lado do corpo */
        for (k = 0; k < 4; k++) {
            float z = (k & 1) ? 6.5f : -6.5f;
            float base = (k < 2) ? -9 : 9;
            float swing = (k & 1 ? -passo : passo) + ((k == 2 || k == 3) ? frente : 0);
            V3 q = V(base, 29, z), jo = V(base + swing * .45f, 15, z);
            V3 pe_ = V(base + swing, 3, z);
            peca(q, jo, 5.0f, 3.6f, k < 2 ? c[0] : c[2], 0);
            peca(jo, pe_, 3.6f, 2.5f, c[0], 0);
            peca(V(pe_.x - 2, 2, z), V(pe_.x + 5, 2, z), 3.0f, 2.2f, 0x30242a, .5f);
        }
        /* pescoco, cabeca lupina, focinho, orelhas e olhos */
        peca(V(10, 34, 0), V(18, 43, 0), 6.0f, 5.8f, c[0], 2);
        bola(21, 44, 0, 7.5f, c[2], 5);
        peca(V(22, 42, 0), V(31, 40 + (p->uivo ? 3 : 0), 0), 4.8f, 2.8f, c[2], 7);
        peca(V(17, 48, -4), V(14, 59, -5), 3.8f, 0, c[0], 6);
        peca(V(17, 48, 4), V(14, 59, 5), 3.8f, 0, c[0], 6);
        bola(26, 41, 0, 2.0f, 0x201018, 10);
        bola(23, 46, -5, 2.0f, ev == 2 ? 0xff3020 : 0xffcf30, 11);
        bola(23, 46, 5, 2.0f, ev == 2 ? 0xff3020 : 0xffcf30, 11);
        peca(V(26, 37, -2), V(29, 34, -2), 1.2f, 0, 0xf4eee0, 10);
        peca(V(26, 37, 2), V(29, 34, 2), 1.2f, 0, 0xf4eee0, 10);
        for (k = 0; k < nface; k++) {
            int j = k;
            while (j && face3[ordem3[j - 1]].z > face3[k].z) { ordem3[j] = ordem3[j - 1]; j--; }
            ordem3[j] = k;
        }
        for (k = 0; k < nface; k++) {
            Face *q = &face3[ordem3[k]];
            tri(q->x[0], q->y[0], q->x[1], q->y[1], q->x[2], q->y[2], q->c);
        }
        return;
    }

    for (k = 0; k < 2; k++) {                                   /* pernas */
        float z = k ? 5 : -5, a = t + k * 3.1416f;
        float fx = andando ? sinf(a) * 11 : k ? 6 : -6, fy = andando && cosf(a) > 0 ? cosf(a) * 6 : 0;
        if (!p->ground) { fx = k ? 8 : -9; fy = k ? 9 : 5; }
        V3 q = V(0, 24, z), j = V(fx * .5f + 3, 13 + fy * .5f, z), f_ = V(fx, 3 + fy, z);
        peca(q, j, 4.6f, 3.6f, c[1], 0); peca(j, f_, 3.6f, 2.8f, c[1], 0);
        peca(V(fx - 3, 2 + fy, z), V(fx + 6, 2 + fy, z), 3.2f, 2.4f, 0x2a2024, .5f);
    }
    V3 quad = V(0, 24, 0), peito = V(inc, chapolin ? 40 + y : 42 + y, 0);
    peca(quad, peito, chapolin ? 7.5f : 6.5f, chapolin ? 9.0f : 9.5f, c[0], 0);
    peca(V(0, 24, 0), V(inc * .15f, 27, 0), chapolin ? 8.2f : 7, chapolin ? 8.2f : 7, c[3], 1); /* cinto */
    if (chapolin) {
        /* short amarelo sobre as pernas, modelado em prismas curtos */
        peca(V(-7, 25, -5), V(-7, 16, -5), 3.4f, 4.0f, c[3], 1);
        peca(V( 7, 25,  5), V( 7, 16,  5), 3.4f, 4.0f, c[3], 1);
        peca(V(-7, 25, -5), V( 7, 25, 5), 3.2f, 3.2f, c[3], 1);
    }
    /* Pecas de roupa especificas: lapelas, colete, casacao e faixas em volume. */
    if (tipo == LUTADOR) {
        peca(V(-5, 43, -8), V(1, 31, -8), 2.1f, 1.0f, 0xf0ece0, 3);
        peca(V(5, 43, 8), V(-1, 31, 8), 2.1f, 1.0f, 0xf0ece0, 3);
        peca(V(-9, 30, -8), V(-9, 26, -8), 2.0f, 1.6f, 0xd8d4c8, 2);
        peca(V(9, 30, 8), V(9, 26, 8), 2.0f, 1.6f, 0xd8d4c8, 2);
    } else if (tipo == COWBOY) {
        peca(V(-6, 43, -8), V(-5, 27, -8), 3.0f, 3.8f, 0x70401f, 2);
        peca(V(6, 43, 8), V(5, 27, 8), 3.0f, 3.8f, 0x70401f, 2);
        peca(V(-8, 38, -9), V(8, 38, 9), 1.2f, 1.2f, 0xd9a64a, 4);
        peca(V(-8, 25, -8), V(-10, 17, -8), 2.0f, 2.8f, 0x50301f, 2);
    } else if (tipo == COVEIRO) {
        peca(V(-7, 44, -8), V(-8, 18, -8), 4.0f, 5.0f, c[0], 2);
        peca(V(7, 44, 8), V(8, 18, 8), 4.0f, 5.0f, c[0], 2);
        peca(V(-7, 43, -9), V(0, 35, -10), 3.0f, 1.2f, 0xe0ded0, 4);
        peca(V(7, 43, 9), V(0, 35, 10), 3.0f, 1.2f, 0xe0ded0, 4);
        for (k = 0; k < 3; k++) bola(inc + 2, 36 - k * 5, 10.5f, 1.0f, 0xd6b66a, 7);
    } else if (tipo == NINJA) {
        peca(V(-7, 42, -8), V(6, 29, -8), 1.8f, 1.5f, c[3], 4);
        peca(V(7, 42, 8), V(-6, 29, 8), 1.8f, 1.5f, c[3], 4);
        peca(V(-8, 28, -8), V(8, 28, 8), 2.0f, 1.8f, c[3], 3);
    } else if (tipo == BRUXA) {
        peca(V(-7, 27, -5), V(-13, 8, -5), 5.5f, 8.5f, c[0], 1);
        peca(V(7, 27, 5), V(13, 8, 5), 5.5f, 8.5f, c[0], 1);
        peca(V(-8, 34, -9), V(8, 34, 9), 2.0f, 1.5f, c[3], 5);
        peca(V(-12, 10, -5), V(12, 10, 5), 2.0f, 2.0f, c[1], 2);
    } else if (tipo == LOBO) {
        for (k = -1; k <= 1; k += 2) {
            peca(V(-3, 43, k * 8), V(-9, 51, k * 10), 3.0f, 0, c[4], 4);
            peca(V(3, 39, k * 8), V(9, 46, k * 10), 2.5f, 0, c[4], 4);
        }
    }
    for (k = 0; k < 2; k++) {                                   /* bracos */
        float z = k ? 10 : -10;
        V3 o = V(inc, 40 + y, z), cot = V(inc + (k ? 3 : -3), 31 + y, z * 1.15f);
        V3 m = V(inc + (k ? 12 : 7), 34 + y, z);
        if (p->defendendo) m = V(inc + 11, 46 + y, z * .5f);
        else if (golpe && k) { cot = V(inc + 12, 39, 8); m = V(inc + 25, 39, 6); }
        peca(o, cot, 3.8f, 3, c[0], 0); peca(cot, m, 3, 2.4f, tipo == LOBO ? c[2] : c[0], 0);
        bola(m.x, m.y, m.z, tipo == LOBO ? 4.2f : 3.2f, c[2], .5f);
        if (k && tipo == COWBOY && p->arma && golpe)
            peca(m, V(m.x + 10, m.y + 1, m.z), 2, 1.6f, 0x9098a8, 2);
        if (k && tipo == COVEIRO && golpe) {                     /* pa */
            peca(m, V(m.x + 12, m.y, m.z), 1.2f, 1.2f, 0x805030, 2);
            peca(V(m.x + 12, m.y, m.z), V(m.x + 20, m.y, m.z), 5, 3, 0x9098a8, 2);
        }
        if (k && chapolin) {
            /* cabo e cabeca vermelha/amarela da marreta classica */
            peca(V(m.x - 3, m.y - 2, m.z), V(m.x + 8, m.y + 12, m.z), 1.7f, 1.7f, 0xffd43b, 2);
            peca(V(m.x + 5, m.y + 9, m.z), V(m.x + 14, m.y + 20, m.z), 4.5f, 4.5f, 0xd82028, 3);
            peca(V(m.x + 5, m.y + 9, m.z), V(m.x + 14, m.y + 20, m.z), 5.2f, 5.2f, 0xffd43b, 2.5f);
        }
    }
    float hx = inc * 1.3f, hy = 53 + y;                                        /* cabeca */
    cabeca3d(hx, hy, 0, tipo == NINJA ? c[0] : c[2], 1);
    if (tipo == NINJA) peca(V(hx + 6, hy + 2, 0), V(hx + 9.5f, hy + 2, 0), 5, 4, c[2], 8);
    if (chapolin) {
        /* capuz vermelho envolvendo a cabeca e duas antenas com esferas amarelas */
        peca(V(hx, hy - 5, -5), V(hx, hy + 8, -5), 10.8f, 10.2f, c[0], 4);
        peca(V(hx, hy - 5, 5), V(hx, hy + 8, 5), 10.8f, 10.2f, c[0], 4);
        for (k = -1; k <= 1; k += 2) {
            float sway = sinf(quadro * .18f + k) * 1.6f;
            peca(V(hx + k * 4, hy + 8, k * 3), V(hx + k * (5 + sway), hy + 18, k * 4), 1.0f, .8f, 0xc8c8c8, 8);
            peca(V(hx + k * (5 + sway), hy + 18, k * 4), V(hx + k * (6 + sway), hy + 23, k * 4), .8f, .8f, 0xc8c8c8, 8);
            bola(hx + k * (6 + sway), hy + 25, k * 4, 2.8f, c[3], 10);
        }
    }
    for (k = 0; k < 2; k++) {                                   /* olhos e sobrancelhas */
        float z = k ? 3.8f : -3.8f;
        bola(hx + 7.7f, hy + 1.5f, z, 1.8f, 0xffffff, 10);
        bola(hx + 9.0f, hy + 1.3f, z, .9f, 0x101018, 12);
        peca(V(hx + 8.5f, hy + 3.5f, z * .4f), V(hx + 7.8f, hy + 5.5f, z * 1.7f), .7f, .7f, 0x301810, 13);
    }
    if (tipo != NINJA) peca(V(hx + 8, hy - 1, 0), V(hx + (tipo == LOBO ? 15 : 11), hy - 2, 0), 2.2f, .8f, c[2], 11);

    if (chapolin) {
        /* escudo amarelo no peito: placa poligonal frontal */
        peca(V(inc + 5, 37 + y, 0), V(inc + 5, 30 + y, 0), 4.8f, 3.2f, c[3], 12);
        peca(V(inc + 5, 35 + y, 1), V(inc + 5, 32 + y, 1), 2.0f, 1.2f, 0xc82028, 13);
    }
    if (tipo == LUTADOR || tipo == NINJA) {                     /* faixa */
        peca(V(hx, hy + 4, 0), V(hx, hy + 7.5f, 0), 10.3f, 9.3f, c[tipo == NINJA ? 3 : 0], 6);
        peca(V(hx - 9, hy + 5, 0), V(hx - 21, hy - 1 + sinf(t), 0), 2.2f, .8f, c[tipo == NINJA ? 3 : 0], 0);
    }
    if (tipo == LUTADOR || tipo == LOBO)                        /* cabelo espetado */
        for (k = 0; k < 5; k++)
            peca(V(hx - 2, hy + 7, (k - 2) * 3), V(hx - 14 + (k & 1) * 12, hy + 19 - (k & 1) * 2, (k - 2) * 5), 4.5f, 0, c[4], 5);
    if (tipo == LOBO) for (k = -1; k < 2; k += 2)
        peca(V(hx, hy + 7, k * 7), V(hx - 1, hy + 18, k * 10), 3.5f, 0, c[2], 7);
    if (tipo == COWBOY || tipo == COVEIRO || tipo == BRUXA) {   /* chapeus */
        float alto = tipo == BRUXA ? 24 : tipo == COVEIRO ? 16 : 10;
        float topo = tipo == BRUXA ? 0 : tipo == COVEIRO ? 7 : 5.5f;
        int cor = tipo == COWBOY ? c[3] : tipo == BRUXA ? c[1] : c[0];
        peca(V(hx, hy + 7, 0), V(hx, hy + 9, 0), 16, 15, cor, 8);
        peca(V(hx, hy + 9, 0), V(hx - (tipo == BRUXA ? 7 : 0), hy + 9 + alto, 0), 8.5f, topo, cor, 9);
        peca(V(hx, hy + 9, 0), V(hx, hy + 12, 0), 8.8f, 8.2f, tipo == COWBOY ? c[0] : c[3], 10);
    }
    if (tipo == COVEIRO || tipo == BRUXA)                       /* cabelo comprido */
        for (k = -1; k < 2; k++)
            peca(V(hx - 6, hy + 3, k * 7), V(hx - 14, hy - (tipo == BRUXA ? 16 : 6), k * 9), 4, 1, c[4], 0);
    if (tipo == COVEIRO) peca(V(inc - 7, 43 + y, 0), V(-15, 8, 0), 6, 13, c[3], -6);   /* capa */
    else if (tipo != LUTADOR) peca(V(inc, 42 + y, 0), V(inc, 45 + y, 0), 8, 6, c[3], 3); /* lenco */
    else peca(V(inc + 8, 39 + y, 0), V(inc + 8, 32 + y, 0), 5, 0, c[3], 8);             /* emblema */

    /* Efeito 3D da transformacao: arcos de energia e fagulhas orbitando o corpo. */
    if (ev && !p->morte) {
        int aura = tipo == HEROI ? (ev == 2 ? 0x70dfff : 0xffb52e) :
                   tipo == COWBOY ? (ev == 2 ? 0xffef9a : 0xe7b84d) :
                   tipo == COVEIRO ? (ev == 2 ? 0xb8a5ff : 0x8a62c8) :
                   tipo == NINJA ? (ev == 2 ? 0x70eaff : 0xb52c42) :
                   tipo == LOBO ? (ev == 2 ? 0xff4b38 : 0xd0a05c) :
                   tipo == BRUXA ? (ev == 2 ? 0x74f0c8 : 0x9d58e8) :
                   (ev == 2 ? 0xffe77a : 0xff7438);
        float pulse = 1.0f + sinf(quadro * .22f) * .12f;
        for (k = 0; k < 8; k++) {
            float a = t * .22f + k * .785398f;
            float xx = cosf(a) * 17.0f * pulse, zz = sinf(a) * 10.0f;
            float yy = 10.0f + (float)((quadro * 2 + k * 11) % 42);
            peca(V(xx, yy, zz), V(xx + cosf(a) * 2.5f, yy + 7.0f, zz + sinf(a) * 2.0f), 1.5f, .15f, aura, 16);
        }
        for (k = 0; k < 4; k++) {
            float a = -t * .16f + k * 1.570796f;
            float xx = cosf(a) * 15.0f, zz = sinf(a) * 9.0f;
            bola(xx, 22.0f + (float)((quadro + k * 17) % 34), zz, 1.35f, aura, 18);
        }
    }

    for (k = 0; k < nface; k++) {                               /* longe primeiro */
        int j = k;
        while (j && face3[ordem3[j - 1]].z > face3[k].z) { ordem3[j] = ordem3[j - 1]; j--; }
        ordem3[j] = k;
    }
    for (k = 0; k < nface; k++) {
        Face *q = &face3[ordem3[k]];
        tri(q->x[0], q->y[0], q->x[1], q->y[1], q->x[2], q->y[2], q->c);
    }
}

