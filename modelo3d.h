/* Substitua/expanda o bloco de estruturas e malha em modelo3d.h */
#include <stdlib.h>

typedef struct { float x, y, z; } V3;
typedef struct {
    float x[3], y[3], z;
    float u[3], v[3];
    u64 c;
    const GSTEXTURE *tex; /* NULL = cor solida; != NULL = pronto p/ UV no gfx.h */
} Face;

#define MAX_FACE3 2800
static Face face3[MAX_FACE3];
static int nface, ordem3[MAX_FACE3];
static float m_x, m_y, m_s, m_d;

static V3 V(float x, float y, float z) { V3 v = { x, y, z }; return v; }
static V3 virar(V3 v) { return V(v.x * .72f - v.z * .69f, v.y, v.x * .69f + v.z * .72f); }

static int clamp255(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }

static int shade_cor(int cor, float luz, float rim)
{
    int r = (cor >> 16) & 255;
    int g = (cor >> 8) & 255;
    int b = cor & 255;
    /* Leve contraste + realce de borda (rim light) para simular tecido/pele */
    float k = 0.28f + 0.88f * luz;
    int rr = (int)(r * k + rim * 42.0f);
    int gg = (int)(g * k + rim * 38.0f);
    int bb = (int)(b * k + rim * 34.0f);
    return (clamp255(rr) << 16) | (clamp255(gg) << 8) | clamp255(bb);
}

static void tri3_uv(V3 a, V3 b, V3 c, V3 meio, int cor, float vies,
                    const GSTEXTURE *tex, float u0, float v0, float u1, float v1, float u2, float v2)
{
    if (sombra) cor = 0x181830;
    a = virar(a); b = virar(b); c = virar(c); meio = virar(meio);

    V3 u = V(b.x - a.x, b.y - a.y, b.z - a.z);
    V3 w = V(c.x - a.x, c.y - a.y, c.z - a.z);
    V3 n = V(u.y * w.z - u.z * w.y, u.z * w.x - u.x * w.z, u.x * w.y - u.y * w.x);
    float l = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
    if (l < .001f || nface >= MAX_FACE3) return;

    if (n.x * (a.x - meio.x) + n.y * (a.y - meio.y) + n.z * (a.z - meio.z) < 0) l = -l;
    n.x /= l; n.y /= l; n.z /= l;
    if (n.z <= 0.0f) return;

    /* Luz direcional + preenchimento + contorno luminoso suave */
    V3 dir = V(m_d * -0.42f, 0.58f, 0.69f);
    float dl = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    dir.x /= dl; dir.y /= dl; dir.z /= dl;

    float ndotl = n.x * dir.x + n.y * dir.y + n.z * dir.z;
    if (ndotl < 0.0f) ndotl = 0.0f;
    float rim = powf(1.0f - fminf(n.z, 1.0f), 2.2f);
    int c_lit = sombra ? cor : shade_cor(cor, ndotl, rim);

    Face *f3 = &face3[nface++];
    V3 p[3] = { a, b, c };
    for (int k = 0; k < 3; k++) {
        f3->x[k] = m_x + m_d * p[k].x * m_s;
        f3->y[k] = m_y - p[k].y * m_s;
    }
    f3->z = (a.z + b.z + c.z) / 3.0f + vies;
    f3->tex = tex;
    f3->u[0] = u0; f3->v[0] = v0;
    f3->u[1] = u1; f3->v[1] = v1;
    f3->u[2] = u2; f3->v[2] = v2;
    f3->c = RGB((c_lit >> 16) & 255, (c_lit >> 8) & 255, c_lit & 255);
}

static void tri3(V3 a, V3 b, V3 c, V3 meio, int cor, float vies)
{
    tri3_uv(a, b, c, meio, cor, vies, NULL, 0, 0, 0, 0, 0, 0);
}

/* Mao 3D articulada: palma + polegar + 4 dedos com juntas */
static void mao3d(V3 pulso, V3 dir, V3 cima, int cor_pele, int cor_det,
                  int aberta, int garra, int tem_luva, float vies)
{
    float dl = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (dl < 0.001f) return;
    dir.x /= dl; dir.y /= dl; dir.z /= dl;

    V3 lado = V(dir.y * cima.z - dir.z * cima.y,
                dir.z * cima.x - dir.x * cima.z,
                dir.x * cima.y - dir.y * cima.x);
    float ll = sqrtf(lado.x * lado.x + lado.y * lado.y + lado.z * lado.z);
    if (ll < 0.001f) lado = V(0, 0, 1);
    else { lado.x /= ll; lado.y /= ll; lado.z /= ll; }

    /* Palma */
    V3 palma_fim = V(pulso.x + dir.x * 4.2f, pulso.y + dir.y * 4.2f, pulso.z + dir.z * 4.2f);
    peca(pulso, palma_fim, 2.5f, 2.9f, tem_luva ? cor_det : cor_pele, vies);

    /* Polegar */
    float ang_p = aberta ? 0.85f : 0.45f;
    V3 p_dir = V(dir.x * cosf(ang_p) + lado.x * sinf(ang_p),
                 dir.y * cosf(ang_p) + lado.y * sinf(ang_p),
                 dir.z * cosf(ang_p) + lado.z * sinf(ang_p));
    V3 p_mid = V(pulso.x + dir.x * 1.6f + p_dir.x * 2.2f,
                 pulso.y + dir.y * 1.6f + p_dir.y * 2.2f,
                 pulso.z + dir.z * 1.6f + p_dir.z * 2.2f);
    V3 p_tip = V(p_mid.x + p_dir.x * 1.8f - cima.x * 0.6f,
                 p_mid.y + p_dir.y * 1.8f - cima.y * 0.6f,
                 p_mid.z + p_dir.z * 1.8f - cima.z * 0.6f);
    peca(V(pulso.x + dir.x * 1.5f, pulso.y + dir.y * 1.5f, pulso.z + dir.z * 1.5f),
         p_mid, 1.2f, 1.0f, cor_pele, vies + 0.4f);
    peca(p_mid, p_tip, 1.0f, 0.65f, cor_pele, vies + 0.5f);

    /* 4 dedos (indicador ao mindinho) */
    float curl = aberta ? 0.15f : garra ? 0.75f : 1.25f;
    for (int f = 0; f < 4; f++) {
        float off = (f - 1.5f) * 1.45f;
        float comp = (f == 1 || f == 2) ? 1.05f : (f == 0 ? 0.95f : 0.78f);
        V3 base = V(palma_fim.x + lado.x * off,
                    palma_fim.y + lado.y * off,
                    palma_fim.z + lado.z * off);
        V3 d1 = V(dir.x * cosf(curl) - cima.x * sinf(curl),
                  dir.y * cosf(curl) - cima.y * sinf(curl),
                  dir.z * cosf(curl) - cima.z * sinf(curl));
        V3 j1 = V(base.x + d1.x * 2.2f * comp,
                  base.y + d1.y * 2.2f * comp,
                  base.z + d1.z * 2.2f * comp);
        float c2 = curl + (aberta ? 0.1f : 0.55f);
        V3 d2 = V(dir.x * cosf(c2) - cima.x * sinf(c2),
                  dir.y * cosf(c2) - cima.y * sinf(c2),
                  dir.z * cosf(c2) - cima.z * sinf(c2));
        V3 tip = V(j1.x + d2.x * 1.7f * comp,
                   j1.y + d2.y * 1.7f * comp,
                   j1.z + d2.z * 1.7f * comp);
        peca(base, j1, 0.95f * comp, 0.8f * comp, cor_pele, vies + 0.3f);
        peca(j1, tip, 0.8f * comp, 0.52f * comp, cor_pele, vies + 0.4f);
    }
}

static int cmp_face_idx(const void *pa, const void *pb)
{
    int ia = *(const int *)pa;
    int ib = *(const int *)pb;
    float za = face3[ia].z;
    float zb = face3[ib].z;
    return (za < zb) ? -1 : (za > zb) ? 1 : 0;
}

static void desenhar_faces(void)
{
    for (int k = 0; k < nface; k++) ordem3[k] = k;
    qsort(ordem3, (size_t)nface, sizeof(int), cmp_face_idx);
    for (int k = 0; k < nface; k++) {
        Face *q = &face3[ordem3[k]];
        /* Se quiser usar UV no gsKit, troque por gsKit_prim_triangle_goraud_texture_3d */
        tri(q->x[0], q->y[0], q->x[1], q->y[1], q->x[2], q->y[2], q->c);
    }
}
