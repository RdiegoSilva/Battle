#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <math.h>
#include <string.h>

#define RGB(r,g,b) GS_SETREG_RGBAQ(r,g,b,0x80,0x00)
#define W 28
#define H 44

typedef struct {
    float x, y, vx, vy;
    int face, jumps, ground;
    int atk, strong, up, hit;   /* ataque em andamento */
    int stun, dodge, cool;
    int hp, vidas, barra, evo; /* forma: 0 padrao, 1 e 2 (dura ate morrer) */
    u16 old;
    int arma;                   /* o ataque atual e um tiro */
    int baixo;                  /* golpe para baixo no ar */
    int trans;                  /* transformando: nao leva dano */
    struct { float x, y, vx, vy; int vida, peso, teleg; } bala[6];   /* peso: chumbos ou bola grande */
    int defendendo; float guarda;       /* L1 */
    int combo, combo_t;                 /* 3 socos seguidos: o ultimo e forte */
    int agarra, segura, preso;          /* CIRCULO */
    int dash, dash_ar, duracao;         /* coveiro: avanco do QUADRADO */
    int super, invoca, mordidas;        /* coveiro: super (R2) */
    struct { float x, y, vx, vy; int vida, espera; } morcego[18];
    int recarga, soando, paralisado;    /* mecanico: megafone (R2) */
    int extra_t, pazada;                /* vampiro: 2o dash e golpe de pa */
    int uivo, voo, chuva;               /* lobisomem e bruxa */
    struct { float x, y, vx, vy; int vida; } pocao[2], poca[2], cav[8];
    int eco, cortes;                    /* ninja: golpe do clone e super */
    int esp, esp_cd, veneno;            /* L1+QUADRADO e feitico */
    struct { float x, y, vx; int vida; } feit;
    int morte;                          /* quadros desde que caiu sem vida */
} Fighter;

static GSGLOBAL *gs;
static char padbuf[2][256] __attribute__((aligned(64)));
static Fighter f[2];
static int vencedor = -1;
enum { TELA_MENU, TELA_PREPARAR, TELA_FASE, TELA_CONTROLES, TELA_CREDITOS, TELA_LUTA };
enum { LUTADOR, COWBOY, COVEIRO, MECANICO, NINJA, LOBO, BRUXA, NKIT };
/* O quarto lutador recebeu o visual do Chapolin; mantem o nome antigo para compatibilidade. */
#define HEROI MECANICO
static int tela = TELA_MENU, fase = 0, kit[2] = { LUTADOR, COWBOY };
static int item = 0, linha_sel = 0, jogadores = 1;
static int pausado = 0, pausa_item = 0, start_ant = 0;

/* o mundo tem 1280 de largura: o dobro da tela */
#define MUNDO 1280
#define NPLAT 6
static const float plat[3][NPLAT][3] = { /* x1, x2, y; a primeira e o chao */
    { {220, 1060, 350}, {290, 440, 260}, {840, 990, 260},       /* ceu */
      {545, 735, 180}, {20, 150, 290}, {1130, 1260, 290} },
    { {-20, 1300, 350}, {0, 340, 245}, {470, 810, 245},         /* faroeste */
      {940, 1280, 245}, {260, 400, 150}, {680, 800, 150} },
    { {-20, 1300, 350}, {130, 330, 255}, {950, 1150, 255},         /* cemiterio */
      {540, 740, 205}, {340, 450, 140}, {830, 940, 140} }
};
#define PREPARO 7                       /* aviso antes do dash do coveiro */
#define MORTE 140                       /* duracao da animacao de morte */
#define TRANS 60                        /* duracao da transformacao (1 segundo) */

#include "gfx.h"
#include "menu.h"
#include "ia.h"

static void nascer(int i)
{
    Fighter *p = &f[i];
    p->x = i ? 740 : 512;  p->y = 150;
    p->vx = p->vy = 0;     p->face = i ? -1 : 1;
    p->atk = p->stun = p->cool = 0;
    p->arma = p->baixo = p->trans = 0;      /* a forma nao volta ao zero aqui */
    p->defendendo = p->combo = p->combo_t = p->agarra = p->segura = p->preso = 0;
    p->guarda = 100;
    f[!i].segura = f[!i].preso = 0;
    p->dash = p->dash_ar = p->invoca = p->mordidas = 0;
    p->soando = p->paralisado = p->morte = p->extra_t = p->pazada = p->eco = p->cortes = p->uivo = p->chuva = 0;
    p->voo = 70;
    p->esp = p->esp_cd = p->veneno = 0; p->feit.vida = 0;
    memset(p->pocao, 0, sizeof p->pocao); memset(p->poca, 0, sizeof p->poca); memset(p->cav, 0, sizeof p->cav);
    memset(p->morcego, 0, sizeof p->morcego);
    memset(p->bala, 0, sizeof p->bala);
    p->hp = 100;
    p->jumps = 1;          p->dodge = 60; /* invencivel ao voltar */
}

static void reiniciar(void)
{
    int i;
    pausado = 0; pausa_item = 0;
    for (i = 0; i < 2; i++) { f[i].vidas = 3; f[i].barra = 0; f[i].evo = 0; f[i].super = 0; f[i].old = 0xFFFF; nascer(i); }
    for (i = 0; i < 48; i++) fa[i].vida = 0;
    limpar_sangue();
    ia[0] = ia[1] = (IA){0};
    tremor = 0;
    camx = 640; camy = 260; cz = 0.7f;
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

static void acertar(Fighter *p, Fighter *o, int dano, float base,
                    float escala, int up, int dir)
{
    float forca;
    if (o->morte) return;               /* corpo caido nao apanha */
    if (p->evo == 1) dano = dano * 3 / 2;
    if (p->evo == 2) dano = dano * 19 / 10;
    if (o->evo == 1) dano = dano * 85 / 100;        /* formas altas aguentam mais */
    if (o->evo == 2) dano = dano * 65 / 100;
    if (kit[o - f] == NINJA) dano = dano * 5 / 4;   /* fragil */
    if (kit[p - f] == LOBO && p->evo == 2) dano = dano * 6 / 5;
    if (o->defendendo) {                /* defendeu: gasta a guarda em vez de vida */
        o->guarda -= dano * 2;
        o->vx = dir * 2.0f;
        faiscas(o->x + W / 2, o->y + H / 2);
        tremor = 3;
        return;
    }
    if (o->segura) { o->segura = 0; f[o == &f[0]].preso = 0; }    /* solta quem segurava */
    o->agarra = o->dash = o->invoca = 0;
    o->soando = o->paralisado = 0;
    o->esp = 0;                         /* golpe cancela o poder */
    o->hp -= dano;
    if (kit[p - f] == LOBO && p->evo == 2 && !p->morte) {          /* rouba vida */
        p->hp += dano / 3;
        if (p->hp > 100) p->hp = 100;
    }
    if (o->hp < 0) o->hp = 0;
    forca = base + (100 - o->hp) * escala;
    if (o->evo) forca *= o->evo == 2 ? 0.55f : 0.7f;
    o->vx = up ? dir * 1.5f : dir * forca;
    o->vy = up ? -forca : -forca * 0.45f;
    o->stun = 8 + (int)forca;
    if (o->evo == 2) o->stun = o->stun * 3 / 4;
    o->atk = 0;
    o->baixo = 0;
    if ((kit[p - f] == COVEIRO && !p->mordidas) || (kit[p - f] == NINJA && !p->cortes) || kit[p - f] == LOBO ||
        (kit[p - f] == BRUXA && !p->chuva)) {   /* bater carrega o super */
        p->super += dano * 3;
        if (p->super > 100) p->super = 100;
    }
    if (p->evo < 2) p->barra += dano * 2;
    if (o->evo < 2) o->barra += dano;
    if (p->barra > 100) p->barra = 100;
    if (o->barra > 100) o->barra = 100;
    faiscas(o->x + W / 2, o->y + H / 2);
}

/* solta uma bala saindo da arma */
static void disparar(Fighter *p, float espalha, float vel, int vida, float alt, int peso)
{
    int k;
    for (k = 0; k < 6; k++)
        if (!p->bala[k].vida) {
            p->bala[k].x = p->x + W / 2 + p->face * (p->up ? 4 : 36);
            p->bala[k].y = p->up ? p->y - 14 : p->y + 7 + alt;
            p->bala[k].vx = p->up ? espalha : p->face * vel;
            p->bala[k].vy = p->up ? -vel : espalha;
            p->bala[k].vida = vida;
            p->bala[k].peso = peso;
            return;
        }
}

/* super do Vampiro: uma revoada de morcegos avanca em ondas */
static void chuva(Fighter *p)
{
    int k, n = 12 + p->evo * 3;
    for (k = 0; k < n; k++) {
        p->morcego[k].x = p->x + W / 2 + p->face * 24;
        p->morcego[k].y = p->y + 18;
        /* velocidades variadas para formar uma revoada, nao uma linha reta */
        p->morcego[k].vx = p->face * (6.0f + (k % 4) * 0.55f);
        p->morcego[k].vy = ((k % 5) - 2) * 0.42f;
        p->morcego[k].espera = k * 3;
        p->morcego[k].vida = 60;
    }
    p->mordidas = 9;            /* no maximo 9 acertos por super */
    p->super = 0; p->invoca = 30; p->cool = 30;
}

static void morcegos(Fighter *p, Fighter *o)
{
    int k, vivos = 0;
    for (k = 0; k < 18; k++) {
        if (!p->morcego[k].vida) continue;
        vivos++;
        if (p->morcego[k].espera) { p->morcego[k].espera--; continue; }
        p->morcego[k].vida--;
        p->morcego[k].x += p->morcego[k].vx;
        /* ondulacao vertical em seno: cada morcego usa fase diferente */
        {
            float t = (float)(60 - p->morcego[k].vida);
            float fase = t * 0.34f + (float)k * 0.82f;
            p->morcego[k].y += p->morcego[k].vy + sinf(fase) * 2.35f;
        }
        if (p->mordidas > 1 && !o->dodge && !o->trans &&
            p->morcego[k].x > o->x - 10 && p->morcego[k].x < o->x + W + 10 &&
            p->morcego[k].y > o->y - 8 && p->morcego[k].y < o->y + H + 8) {
            p->morcego[k].vida = 0;
            p->mordidas--;
            if (!o->defendendo && p->hp < 100) p->hp++;       /* suga vida */
            acertar(p, o, 3, 1.5f, 0.01f, 0, p->face);
        }
    }
    if (!vivos) p->mordidas = 0;
}

static void atualizar(int i, int btn)
{
    Fighter *p = &f[i], *o = &f[!i];
    int novo = btn & ~p->old, k, n = 0, dir = 1, cima = 0;
    float vel = p->evo == 2 ? 5.8f : p->evo ? 5.0f : 3.8f, antes;
    if (kit[i] == NINJA) vel += 1.2f;
    p->old = btn;

    if (p->cool) p->cool--;
    if (p->combo_t) p->combo_t--;
    if (p->dodge) p->dodge--;
    if (p->extra_t) p->extra_t--;
    if (p->morte) {             /* sem controle e intocavel */
        btn = novo = 0;
        p->dodge = 2; p->stun = 100;
        if (p->ground) p->vx *= 0.82f;
    }

    if (p->trans) {             /* parado no lugar, onde estiver, ate terminar */
        p->trans--;
        if (p->trans == TRANS / 2) { p->evo++; tremor = 8; }
        p->vx = p->vy = 0;
        p->defendendo = 0;
    } else if (p->preso) {      /* agarrado: quem segura move */
        p->vx = p->vy = 0;
        p->defendendo = 0;
    } else if (p->stun) {
        p->stun--; p->defendendo = 0;
        if (p->paralisado) { p->paralisado--; p->vx = 0; }
    }
    else if (p->dash) {         /* avanco do coveiro: reto e sem gravidade */
        p->dash--;
        if (p->dash >= p->duracao) p->vx = p->vy = 0;          /* preparando */
        else {
            p->vx = p->face * (p->up ? 9.0f : 15.0f);
            p->vy = p->up ? -10.0f : 0;
        }
        if (!p->dash) { p->vx *= 0.3f; p->vy *= 0.4f; p->atk = 0; }
    }
    else if (p->invoca) { p->invoca--; p->vx = 0; }
    else if (p->segura || p->esp) p->vx = 0;
    else if ((btn & PAD_L1) && (novo & PAD_SQUARE) && p->ground && !p->atk && !p->agarra &&
             !p->cool && !p->esp_cd) {                           /* poder de cada um */
        p->defendendo = 0; p->baixo = p->up = 0;
        p->arma = kit[i] == MECANICO; p->strong = 1; p->hit = 1;  /* so a pose; o dano vem abaixo */
        p->atk = 26; p->cool = 34; p->esp = 22; p->esp_cd = 240;
    }
    else if ((btn & PAD_L1) && p->ground && !p->atk && !p->agarra) {     /* defesa */
        p->defendendo = 1;
        p->vx *= 0.6f;
        if (btn & PAD_LEFT)  p->face = -1;
        if (btn & PAD_RIGHT) p->face =  1;
        p->guarda -= 0.3f;
    } else {
        p->defendendo = 0;
        p->vx *= 0.7f;
        if (btn & PAD_LEFT)  { p->vx = -vel; p->face = -1; }
        if (btn & PAD_RIGHT) { p->vx =  vel; p->face =  1; }
        if (novo & PAD_TRIANGLE) {
            if (p->ground) p->vy = -10.5f;
            else if (p->jumps > 0) { p->vy = -9.5f; p->jumps--; } /* pulo duplo */
        }
        if (!p->cool && !p->ground && (btn & PAD_DOWN) && (novo & PAD_CROSS)) {
            p->baixo = 1; p->arma = 0; p->strong = 1; p->up = 0;   /* golpe para baixo */
            p->atk = 30; p->cool = 40; p->hit = 0;
            p->vy = 12.0f;
        } else if (!p->cool && (kit[i] == COVEIRO || kit[i] == LOBO) && (novo & PAD_SQUARE) &&
                   (p->ground || !p->dash_ar || p->extra_t)) {     /* dash */
            p->pazada = 0;
            p->up = (btn & PAD_UP) != 0;
            p->arma = 1; p->baixo = p->strong = p->hit = 0;
            p->dash = p->up ? 8 : p->evo == 2 ? 15 : p->evo ? 13 : 11;
            p->dash += PREPARO; p->atk = p->dash + 1;
            p->duracao = p->dash - PREPARO;
            if (p->extra_t) { p->extra_t = 0; p->cool = 32; }      /* 2o dash */
            else if (p->evo && kit[i] == COVEIRO) { p->extra_t = p->dash + 45; p->cool = 0; } /* formas 2 e 3 */
            else p->cool = 42;
            if (!p->ground) p->dash_ar = 1;
        } else if (!p->cool && (novo & (PAD_CROSS | PAD_SQUARE))) {
            p->pazada = 0;
            p->arma = (novo & PAD_SQUARE) != 0;                    /* especial */
            p->up = (btn & PAD_UP) != 0;
            p->strong = 0;
            if (!p->arma) {
                p->combo = p->combo_t ? p->combo + 1 : 0;
                if (p->combo == 2) { p->strong = 1; p->combo = 0; p->combo_t = 0; }
                else p->combo_t = 34;
            }
            p->baixo = 0;
            p->atk = p->arma || p->strong ? 22 : 12;
            p->cool = p->atk + (p->arma ? (p->evo == 2 ? 30 : 17) : p->strong ? 16 : 6);
            if (p->arma && kit[i] == COWBOY && p->evo == 1) p->cool = p->atk + 8;   /* recarga rapida */
            if (p->arma && kit[i] == LUTADOR && p->evo == 2) p->cool = p->atk + 16;
            if (p->arma && kit[i] == MECANICO) { p->atk = 26; p->cool = 48; }
            p->hit = 0;
        } else if (!p->cool && kit[i] == COVEIRO && p->evo && (btn & PAD_UP) && (novo & PAD_CIRCLE)) {
            p->pazada = p->strong = 1; p->arma = p->up = p->baixo = p->hit = 0;
            p->atk = 20; p->cool = 36;                              /* pazada */
        } else if (!p->cool && kit[i] == NINJA && p->evo && (btn & PAD_UP) && (novo & PAD_CIRCLE)) {
            faiscas(p->x + W / 2, p->y + H / 2);            /* teleporte: surge nas costas */
            p->x = fminf(fmaxf(o->x - o->face * 40, 0), MUNDO - W);
            p->y = o->y; p->vy = 0; p->face = o->x >= p->x ? 1 : -1;
            p->cool = 14; p->dodge = 12; p->atk = 0;
            faiscas(p->x + W / 2, p->y + H / 2);
        } else if (!p->cool && p->ground && (novo & PAD_CIRCLE)) {  /* agarrar */
            p->agarra = 14; p->cool = 36; p->atk = 0;
        }
        if ((novo & PAD_R2) && p->evo == 2 && kit[i] == COVEIRO && p->super >= 100 && !p->mordidas && !p->atk)
            chuva(p);
        if ((novo & PAD_R2) && p->evo == 2 && kit[i] == MECANICO && p->super >= 100 && !p->atk) {
            p->super = 0; p->soando = p->invoca = 24; p->cool = 30;
        }
        if ((novo & PAD_R2) && p->evo == 2 && kit[i] == NINJA && p->super >= 100 && !p->cortes && !p->atk) {
            p->super = 0; p->cortes = p->cool = 48; p->dodge = 50;
        }
        if ((novo & PAD_R2) && p->evo == 2 && p->super >= 100 && !p->atk) {
            if (kit[i] == LOBO) { p->super = 0; p->uivo = p->invoca = 30; p->cool = 40; }
            else if (kit[i] == BRUXA && !p->chuva) { p->super = 0; p->chuva = 96; p->cool = 30; }
        }
        if ((novo & PAD_R1) && p->barra >= 100 && p->evo < 2) {
            p->dash = 0;
            p->trans = TRANS;
            p->barra = 0; p->atk = 0; p->arma = p->baixo = p->agarra = 0; p->vx = p->vy = 0;
        }
        if (p->baixo)           /* chute vai na diagonal, soco cai quase reto */
            p->vx = p->face * (kit[i] == LUTADOR ? 5.0f : 1.5f);
    }

    if (p->guarda <= 0) {                               /* guarda quebrada: tonto */
        p->guarda = 40; p->defendendo = 0; p->stun = 70;
    } else if (!p->defendendo && p->guarda < 100) p->guarda += 0.25f;

    if (p->agarra) {
        p->agarra--;
        if (p->agarra >= 3 && p->agarra <= 8 && !o->preso && !o->morte && !o->trans && !o->dodge &&
            (o->x - p->x) * p->face > -8 && (o->x - p->x) * p->face < 48 &&
            fabsf(o->y - p->y) < 24) {                  /* pegou (passa pela defesa) */
            p->agarra = 0; p->segura = 26;
            o->preso = 1; o->atk = o->agarra = o->segura = o->stun = 0;
            o->baixo = o->defendendo = o->paralisado = o->soando = 0;
        }
    }
    if (p->segura) {
        p->segura--;
        o->x = p->x + p->face * 24;
        if (fase != 0) o->x = fminf(fmaxf(o->x, 0), MUNDO - W);
        o->y = p->y - 8;
        o->face = -p->face;
        if (!p->segura) {                               /* arremesso: frente, tras ou cima */
            int d = (btn & (p->face > 0 ? PAD_LEFT : PAD_RIGHT)) ? -p->face : p->face;
            o->preso = 0;
            acertar(p, o, 11, 7.5f, 0.08f, (btn & PAD_UP) != 0, d);
            p->cool = 14;
        }
    }

    if (p->esp_cd) p->esp_cd--;
    if (p->esp && --p->esp == 10) {
        float d = (o->x - p->x) * p->face, dy = fabsf(o->y - p->y);
        int livre = !o->dodge && !o->trans;
        switch (kit[i]) {
        case LUTADOR:   /* soco explosivo */
            if (livre && d > -10 && d < 80 && dy < 40) acertar(p, o, 18, 9.0f, 0.08f, 0, p->face);
            break;
        case COWBOY:    /* leque de balas */
            for (k = -2; k <= 2; k++) disparar(p, k * 0.8f, 12.0f, 40, 0, 1);
            break;
        case COVEIRO:   /* mordida que rouba vida */
            if (livre && d > -10 && d < 56 && dy < 30) {
                if (!o->defendendo) { p->hp += 14; if (p->hp > 100) p->hp = 100; }
                acertar(p, o, 14, 4.0f, 0.05f, 0, p->face);
            }
            break;
        case MECANICO:  /* marretada forte */
            if (livre && d > -12 && d < 90 && dy < 46) acertar(p, o, 24, 13.0f, 0.1f, 0, p->face);
            break;
        case NINJA:     /* some e corta pelas costas */
            faiscas(p->x + W / 2, p->y + H / 2);
            p->x = fminf(fmaxf(o->x - o->face * 34, fase ? 0 : 225), fase ? MUNDO - W : 1025);
            p->y = o->y; p->face = o->x >= p->x ? 1 : -1; p->dodge = 12;
            if (livre) acertar(p, o, 13, 5.0f, 0.05f, 0, p->face);
            break;
        case LOBO:      /* uivo que empurra para os dois lados */
            if (livre && fabsf(o->x - p->x) < 100 && dy < 60)
                acertar(p, o, 13, 10.0f, 0.09f, 0, o->x >= p->x ? 1 : -1);
            break;
        case BRUXA:     /* duas pocoes */
            for (k = 0; k < 2; k++) {
                p->pocao[k].x = p->x + W / 2 + p->face * 20; p->pocao[k].y = p->y;
                p->pocao[k].vx = p->face * (k ? 3.5f : 6.5f); p->pocao[k].vy = -5.0f;
                p->pocao[k].vida = 90;
            }
            break;
        }
        tremor = 8;
    }
    if (p->feit.vida) {                 /* feitico da bruxa */
        p->feit.vida--; p->feit.x += p->feit.vx;
        if (!o->morte && !o->dodge && !o->trans && fabsf(p->feit.x - o->x - W / 2) < 22 &&
            fabsf(p->feit.y - o->y - H / 2) < 28) {
            p->feit.vida = 0;
            if (!o->defendendo) o->veneno = 180;          /* 3 segundos */
            acertar(p, o, 5, 3.0f, 0.02f, 0, p->face);
        }
    }
    if (o->veneno && !o->morte && !(--o->veneno % 30)) { o->hp -= 3; if (o->hp < 0) o->hp = 0; }

    if (!p->trans && !p->preso && !p->dash) p->vy += 0.5f;
    if (kit[i] == BRUXA && p->evo && !p->ground && !p->stun && !p->jumps && p->voo > 0 &&
        (btn & PAD_TRIANGLE)) { p->vy = -2.2f; p->voo--; }              /* vassoura */
    if (p->vy > (p->baixo ? 13 : 11)) p->vy = p->baixo ? 13 : 11;
    antes = p->y;
    p->x += p->vx;
    p->y += p->vy;
    p->ground = 0;
    if (fase != 0) { /* faroeste e cemiterio: paredes, sem buraco */
        if (p->x < 0) p->x = 0;
        if (p->x > MUNDO - W) p->x = MUNDO - W;
    }
    for (k = 0; k < NPLAT; k++) {
        if (k && (btn & PAD_DOWN) && !p->baixo) continue; /* descer da plataforma */
        if (p->vy >= 0 && antes + H <= plat[fase][k][2] && p->y + H >= plat[fase][k][2] &&
            p->x + W > plat[fase][k][0] && p->x < plat[fase][k][1]) {
            p->y = plat[fase][k][2] - H;
            p->vy = 0; p->ground = 1; p->jumps = p->evo == 2 || (kit[i] == LOBO && p->evo) ? 2 : 1;
            p->voo = 70;
            p->dash_ar = 0;
            if (p->baixo) { p->baixo = 0; p->atk = 0; p->cool = 14; }
        }
    }

    if (p->atk) {
        int ativo = !p->arma && !p->baixo && (p->strong ? p->atk <= 10 : p->atk <= 8);
        p->atk--;
        if (p->arma && (kit[i] == COVEIRO || kit[i] == LOBO)) {   /* dash: acerta quem atravessa */
            if (p->dash && p->dash < p->duracao && !p->hit && !o->dodge && !o->trans &&
                p->x - (p->evo == 2 ? 32 : 14) < o->x + W && p->x + W + (p->evo == 2 ? 32 : 14) > o->x &&
                p->y - (p->up ? 20 : 0) < o->y + H && p->y + H > o->y) {
                acertar(p, o, 10, 4.0f, 0.06f, p->up, p->face);
                p->hit = 1;
            }
        } else if (p->arma && kit[i] == MECANICO) {     /* chave gigante: joga longe */
            if (p->atk <= 12 && !p->hit && !o->dodge && !o->trans) {
                float am = p->evo ? 68 : 52;            /* marreta maior nas formas 2 e 3 */
                float ax = p->up ? p->x - 16 : (p->face > 0 ? p->x + W : p->x - am);
                float ay = p->up ? p->y - 46 : p->y;
                float aw = p->up ? W + 32 : am, ah = p->up ? 46 : 34;
                if (ax < o->x + W && ax + aw > o->x && ay < o->y + H && ay + ah > o->y) {
                    acertar(p, o, 12, 11.0f, 0.1f, p->up, p->face);
                    p->hit = 1;
                }
            }
        } else if (p->arma && kit[i] == BRUXA) {        /* feitico */
            if (p->atk == 12) {
                p->feit.x = p->x + W / 2 + p->face * 24; p->feit.y = p->y + H / 2 - 4;
                p->feit.vx = p->face * (p->evo == 2 ? 11.0f : 8.5f); p->feit.vida = 55;
            }
        } else if (p->arma && kit[i] == NINJA) {        /* shuriken (o clone joga junto) */
            if (p->atk == 12) {
                disparar(p, 0, 13.0f, 35, 0, 1);
                if (p->evo == 2) disparar(p, 0, 13.0f, 35, -16, 1);
            }
        } else if (p->arma) {
            float vel_b = kit[i] == COWBOY ? 12.0f : 9.5f;
            if (p->evo == 2) {
                if (p->atk == 12) {
                    if (kit[i] == COWBOY)               /* calibre 12: 5 chumbos */
                        for (k = -2; k <= 2; k++) disparar(p, k * 1.1f, 13.0f, 30, 0, 1);
                    else disparar(p, 0, 10.0f, 28, 0, 5);       /* bola de energia gigante */
                }
            } else if (p->atk == 12)
                disparar(p, 0, vel_b, 42, 0, 1);
            else if (p->evo == 1 && p->atk == 6)        /* segundo tiro */
                disparar(p, 0, vel_b, 42, 7, 1);
        }
        if (p->baixo && !p->hit && !o->dodge && !o->trans) {
            float ax = p->face > 0 ? p->x - 4 : p->x - 14;          /* area abaixo dos pes */
            if (ax < o->x + W && ax + W + 18 > o->x &&
                p->y + H - 16 < o->y + H && p->y + H + 16 > o->y) {
                acertar(p, o, 9, 4.0f, 0.06f, 0, p->face);
                p->hit = 1; p->baixo = 0; p->atk = 0;
                p->vy = -7.0f;                                      /* quica para tras */
                p->vx = -p->face * 3.0f;
            }
        }
        if (!p->atk) p->baixo = 0;
        if (ativo && !p->hit && !o->dodge && !o->trans) {
            float alc = kit[i] == COVEIRO ? (p->evo == 2 ? 68 : 48)   /* a pa alcanca mais */
                      : kit[i] == LUTADOR && p->evo ? 46 : 36;
            float ax = p->up ? p->x - 8 : (p->face > 0 ? p->x + W : p->x - alc);
            float ay = p->up ? p->y - (alc - 4) : p->y + 10;
            float aw = p->up ? W + 16 : alc, ah = p->up ? alc - 4 : 22;
            if (ax < o->x + W && ax + aw > o->x && ay < o->y + H && ay + ah > o->y) {
                if (p->pazada && o->defendendo) o->guarda -= 40;    /* pesa na guarda */
                acertar(p, o, p->strong ? 14 : 6, p->strong ? 6.0f : 2.5f,
                        p->strong ? 0.09f : 0.035f, p->up, p->face);
                p->hit = 1;
                if (kit[i] == NINJA && p->evo == 2) p->eco = 10;
                faiscas(o->x + W / 2, o->y + H / 2);
            }
        }
    }

    for (k = 0; k < 2; k++) {                           /* pocoes e pocas */
        if (p->pocao[k].vida) {
            float px, py, antes_y = p->pocao[k].y;
            int j, quebrou = 0;
            p->pocao[k].vida--;
            p->pocao[k].vy += 0.35f;
            px = p->pocao[k].x += p->pocao[k].vx;
            py = p->pocao[k].y += p->pocao[k].vy;
            if (!o->dodge && !o->trans && px > o->x - 8 && px < o->x + W + 8 && py > o->y && py < o->y + H) {
                acertar(p, o, 8, 3.0f, 0.03f, 0, p->face);
                quebrou = 1; py = o->y + H;
            }
            for (j = 0; j < NPLAT && !quebrou; j++)
                if (p->pocao[k].vy > 0 && antes_y <= plat[fase][j][2] && py >= plat[fase][j][2] &&
                    px > plat[fase][j][0] && px < plat[fase][j][1]) { quebrou = 1; py = plat[fase][j][2]; }
            if (quebrou) {
                p->pocao[k].vida = 0;
                p->poca[k].x = px; p->poca[k].y = py; p->poca[k].vida = 180;
            }
        }
        if (p->poca[k].vida && !(--p->poca[k].vida % 20) && !o->dodge && !o->trans && !o->morte &&
            fabsf(o->x + W / 2 - p->poca[k].x) < 34 && fabsf(o->y + H - p->poca[k].y) < 14) {
            o->hp -= 2;                                 /* veneno */
            if (o->hp < 0) o->hp = 0;
        }
    }
    if (p->chuva && !(--p->chuva % 12)) {               /* chuva de caveiras */
        k = p->chuva / 12;
        p->cav[k].x = o->x + W / 2 + (k % 3 - 1) * 45;
        p->cav[k].y = o->y - 230; p->cav[k].vida = 60;
    }
    for (k = 0; k < 8; k++)
        if (p->cav[k].vida) {
            p->cav[k].vida--;
            p->cav[k].y += 7.0f;
            if (!o->dodge && !o->trans && fabsf(p->cav[k].x - (o->x + W / 2)) < 20 &&
                fabsf(p->cav[k].y - (o->y + H / 2)) < 24) {
                acertar(p, o, 4, 2.0f, 0.02f, 0, p->face);
                p->cav[k].vida = 0;
            }
        }
    if (p->uivo && --p->uivo == 15 && !o->dodge && !o->trans &&    /* uivo empurra */
        fabsf(o->x - p->x) < 220 && fabsf(o->y - p->y) < 120)
        acertar(p, o, 9, 9.0f, 0.06f, 0, o->x >= p->x ? 1 : -1);

    if (p->eco && !--p->eco && !o->dodge && !o->trans &&      /* golpe do clone */
        fabsf(o->x - p->x) < 100 && fabsf(o->y - p->y) < 50)
        acertar(p, o, 4, 3.0f, 0.03f, 0, p->face);
    if (p->cortes && !(--p->cortes % 9) && !o->dodge && !o->trans)
        acertar(p, o, 3, 2.0f, 0.01f, 0, p->face);

    if (kit[i] == MECANICO) {
        if (p->super < 100 && ++p->recarga >= 3) { p->recarga = 0; p->super++; } /* 5 segundos */
        if (p->soando && --p->soando == 12) {           /* a onda paralisa; defesa bloqueia */
            float frente = (o->x - p->x) * p->face;
            if (frente > -10 && frente < 340 && fabsf(o->y - p->y) < 50 &&
                !o->dodge && !o->trans && !o->morte && !o->defendendo) {
                if (o->segura) { o->segura = 0; p->preso = 0; }
                o->stun = o->paralisado = 130;
                o->atk = o->agarra = o->dash = o->invoca = o->baixo = o->soando = 0;
                o->vx = 0;
            }
        }
    }

    for (k = 0; k < 6; k++) {                           /* balas voando */
        if (!p->bala[k].vida) continue;
        p->bala[k].vida--;
        p->bala[k].x += p->bala[k].vx; p->bala[k].y += p->bala[k].vy;
        float r = p->bala[k].peso > 1 ? 18 : 6;
        if (!o->dodge && !o->trans && p->bala[k].x > o->x - r && p->bala[k].x < o->x + W + r &&
            p->bala[k].y > o->y - r && p->bala[k].y < o->y + H + r) {
            cima = p->bala[k].vy < -6;
            dir = p->bala[k].vx < 0 ? -1 : 1;
            p->bala[k].vida = 0;
            n += p->bala[k].peso;
        }
    }
    morcegos(p, o);

    if (n) {                        /* chumbos que acertam juntos somam */
        if (p->evo == 2) acertar(p, o, 3 * n, 3.0f + n * 1.2f, 0.05f, cima, dir);
        else acertar(p, o, (p->evo ? 6 : 8) * n, 3.0f, 0.045f, cima, dir);
    }

    int fora = p->x < -100 || p->x > MUNDO + 100 || p->y > 620 || p->y < -300;
    if (p->hp <= 0 && !p->morte && !fora) {     /* comeca a morrer */
        p->morte = 1;
        if (p->segura) o->preso = 0;
        if (p->preso) o->segura = 0;
        p->segura = p->preso = p->agarra = p->atk = p->arma = p->baixo = 0;
        p->trans = p->dash = p->invoca = p->mordidas = p->defendendo = 0;
        p->cortes = p->eco = p->uivo = p->chuva = 0;
        p->soando = p->paralisado = 0;
        faiscas(p->x + W / 2, p->y + H / 3);
        tremor = 10;
    } else if (fora || (p->morte && ++p->morte > MORTE)) {
        if (--p->vidas <= 0) vencedor = !i;
        else {
            if (p->evo) p->evo--;               /* morreu: volta so uma forma */
            nascer(i);
        }
    }
}

static volatile int vblanks = 0;
static int contar_vblank(int causa)
{
    (void)causa;
    vblanks++;
    ExitHandler();
    return 0;
}

int main(void)
{
    int i, anda, acum = 0, velocidade = 70, quadros_fps = 0, inicio_fps = 0, fps = 60;
    int mostrar_fps = 0, l2_ant = 0, pausa_ant = 0;
    SifInitRpc(0);
    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:PADMAN", 0, NULL);
    padInit(0);
    padPortOpen(0, 0, padbuf[0]);
    padPortOpen(1, 0, padbuf[1]);

    /* fila de desenho maior: os graficos novos usam mais formas */
    gs = gsKit_init_global_custom(GS_RENDER_QUEUE_OS_POOLSIZE * 3, GS_RENDER_QUEUE_PER_POOLSIZE);
    gs->PSM = GS_PSM_CT24;
    gs->ZBuffering = GS_SETTING_OFF;
    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gs->Mode = GS_MODE_NTSC;            /* 60 Hz, mesmo em console PAL */
    gs->Interlace = GS_INTERLACED;
    gs->Field = GS_FIELD;
    gs->Width = 640;
    gs->Height = 448;
    gsKit_init_screen(gs);
    gfx_init();
    gsKit_mode_switch(gs, GS_ONESHOT);
    reiniciar();
    gsKit_add_vsync_handler(contar_vblank);

    while (1) {
        {
            int b[2];
            b[0] = ler_pad(0);
            b[1] = ler_pad(1);
            if (b[0] < 0) b[0] = 0;
            if (b[0] & ~l2_ant & PAD_L2) mostrar_fps = !mostrar_fps;
            l2_ant = b[0];

            if (tela != TELA_LUTA) {
                start_ant = (b[0] & PAD_START) != 0;
                menu_atualizar(b[0], b[1] < 0 ? 0 : b[1]);
            } else {
                int start_novo = (b[0] & PAD_START) && !start_ant;
                start_ant = (b[0] & PAD_START) != 0;
                if (start_novo) pausado = !pausado;
                if (pausado) {
                    /* esquerda/direita na pausa: velocidade da luta */
                    if (b[0] & ~pausa_ant & PAD_LEFT && velocidade > 50) velocidade -= 10;
                    if (b[0] & ~pausa_ant & PAD_RIGHT && velocidade < 100) velocidade += 10;
                    if (b[0] & ~pausa_ant & PAD_UP) pausa_item = (pausa_item + 2) % 3;
                    if (b[0] & ~pausa_ant & PAD_DOWN) pausa_item = (pausa_item + 1) % 3;
                    if (b[0] & PAD_CROSS) {
                        if (pausa_item == 0) pausado = 0;
                        else if (pausa_item == 1) reiniciar();
                        else { pausado = 0; tela = TELA_MENU; menu_soltar(); }
                    }
                } else if (!start_novo) {
                    acum += velocidade;             /* a luta anda em % dos quadros */
                    anda = acum >= 100;
                    if (anda) acum -= 100;
                    if (jogadores == 1) b[1] = anda ? cpu(1) : 0;
                    else if (b[1] < 0) b[1] = 0;
                    if ((b[0] | b[1]) & PAD_SELECT) {
                        tela = TELA_MENU; menu_soltar();
                    } else if (vencedor >= 0) {
                        if ((b[0] | b[1]) & PAD_START) reiniciar();
                    } else if (anda) {
                        /* Atualiza os dois lutadores em todos os frames; evita movimento em meia velocidade. */
                        for (i = 0; i < 2; i++)
                            if (vencedor < 0) atualizar(i, b[i]);
                    }
                }
            }
            pausa_ant = b[0];
        }
        if (tela == TELA_LUTA) { desenhar(); if (pausado) {
            char v[] = "< VELOCIDADE 000 >";
            v[13] = velocidade >= 100 ? '1' : ' '; v[14] = '0' + velocidade / 10 % 10;
            pausa_desenhar();
            float sx = camx, sy = camy, sz = cz;
            camera_tela(); ox = oy = 0;
            escrito(v, 320, 350, 2, RGB(255, 255, 255));
            camx = sx; camy = sy; cz = sz;
        } }
        else menu_desenhar();
        quadros_fps++;
        if (vblanks - inicio_fps >= 60) {
            fps = quadros_fps * 60 / (vblanks - inicio_fps);
            quadros_fps = 0; inicio_fps = vblanks;
        }
        if (mostrar_fps) {                              /* L2 liga/desliga */
            char t[7] = { 'F', 'P', 'S', ' ', '0' + fps / 10 % 10, '0' + fps % 10, 0 };
            float sx = camx, sy = camy, sz = cz;        /* nao mexe na camera da luta */
            camera_tela(); ox = oy = 0;
            texto(t, 280, 62, 2, RGB(255, 255, 255));
            camx = sx; camy = sy; cz = sz;
        }
        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
    }
    return 0;
}
