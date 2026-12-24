/* lutadores em 3D: malhas low-poly, luz por face e ordem por profundidade */
typedef struct { float x, y, z; } V3;
typedef struct { float x[3], y[3], z; u64 c; } Face;
static Face face3[700];
static int nface, ordem3[700];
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
    if (l < .001f || nface >= 700) return;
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

static void boneco3d(const Fighter *p, int i, float x, float pe, float escala)
{
    /* roupa, calca, pele, detalhe, cabelo */
    static const int tab[NKIT][5] = {
        { 0xd02828, 0x30305a, 0xf0b888, 0xffc820, 0x4a2414 },   /* bruce */
        { 0x3058c0, 0x35456a, 0xf0b888, 0x9a5a22, 0x6a3a18 },   /* cowboy */
        { 0x25202c, 0x1c1a24, 0x9cc890, 0xc01828, 0xe8e8f0 },   /* vampiro */
        { 0, 0, 0, 0, 0 },
        { 0x24242e, 0x1e1e28, 0xf0b888, 0xd02028, 0x181820 },   /* ninja */
        { 0x6a4a36, 0x4a3426, 0xc08858, 0xc02020, 0x6a3418 },   /* lobisomem */
        { 0x6a28a8, 0x40206a, 0x8cc060, 0xd02848, 0xe87018 } }; /* bruxa */
    int tipo = kit[i], k, ev = p->evo;
    const int *c = tab[tipo];
    int andando = p->ground && fabsf(p->vx) > 1, golpe = p->atk > 0, dor = p->stun > 0;
    float t = quadro * .32f, inc = dor ? -5 : golpe ? 5 : andando ? 3 : 0;
    float resp = sinf(quadro * .08f) * .7f, y = resp;
    nface = 0; m_x = x; m_y = pe; m_d = p->face; m_s = escala * (ev == 2 ? 1.3f : ev ? 1.15f : 1);

    for (k = 0; k < 2; k++) {                                   /* pernas */
        float z = k ? 5 : -5, a = t + k * 3.1416f;
        float fx = andando ? sinf(a) * 11 : k ? 6 : -6, fy = andando && cosf(a) > 0 ? cosf(a) * 6 : 0;
        if (!p->ground) { fx = k ? 8 : -9; fy = k ? 9 : 5; }
        V3 q = V(0, 24, z), j = V(fx * .5f + 3, 13 + fy * .5f, z), f_ = V(fx, 3 + fy, z);
        peca(q, j, 4.6f, 3.6f, c[1], 0); peca(j, f_, 3.6f, 2.8f, c[1], 0);
        peca(V(fx - 3, 2 + fy, z), V(fx + 6, 2 + fy, z), 3.2f, 2.4f, 0x2a2024, .5f);
    }
    V3 quad = V(0, 24, 0), peito = V(inc, 42 + y, 0);
    peca(quad, peito, 6.5f, 9.5f, c[0], 0);
    peca(V(0, 24, 0), V(inc * .15f, 27, 0), 7, 7, c[3], 1);                   /* cinto */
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
    }
    float hx = inc * 1.3f, hy = 53 + y;                                        /* cabeca */
    bola(hx, hy, 0, 10, tipo == NINJA ? c[0] : c[2], 1);
    if (tipo == NINJA) peca(V(hx + 6, hy + 2, 0), V(hx + 9.5f, hy + 2, 0), 5, 4, c[2], 8);
    for (k = 0; k < 2; k++) {                                   /* olhos e sobrancelhas */
        float z = k ? 3.8f : -3.8f;
        bola(hx + 9.4f, hy + 1.5f, z, 2, 0xffffff, 10);
        bola(hx + 11, hy + 1.3f, z, 1, 0x101018, 12);
        peca(V(hx + 10, hy + 3.5f, z * .4f), V(hx + 9, hy + 5.5f, z * 1.7f), .8f, .8f, 0x301810, 13);
    }
    if (tipo != NINJA) peca(V(hx + 9, hy - 1, 0), V(hx + (tipo == LOBO ? 16 : 12), hy - 2, 0), 3, 1.2f, c[2], 11);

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

