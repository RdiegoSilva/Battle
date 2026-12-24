/* inteligencia da CPU: ronda mantendo distancia, ataca na abertura e recua */
enum { RONDAR, ATACAR, FUGIR };
typedef struct {
    int modo, tempo, t;
    int viu, reacao;      /* demora para reagir a um golpe */
    int bala, abertura, colado, tiro, saltar, ultimo, apanhou, defesa;
} IA;
static IA ia[2];
static u32 semente = 12345;
static int sorte(int n) { semente = semente * 1103515245u + 12345u; return (semente >> 16) % n; }

static void mudar(IA *a, int modo, int tempo) { a->modo = modo; a->tempo = tempo; }

static int pensar(int eu)
{
    IA *a = &ia[eu];
    Fighter *p = &f[eu], *o = &f[!eu];
    float dx = o->x - p->x, dy = o->y - p->y, adx = fabsf(dx);
    int dir = dx >= 0 ? PAD_RIGHT : PAD_LEFT, longe = dx >= 0 ? PAD_LEFT : PAD_RIGHT;
    int protegido = o->dodge || o->trans;        /* nao adianta atacar */
    int pronto = !p->cool, b = 0, k, vindo = 0;
    int no_chao_baixo = fase == 0 && p->ground && p->y + H >= 345;
    int ao_alcance = adx > 4 && adx < 62 && fabsf(dy) < 28;
    float min = fase ? 0 : 228, max = fase ? MUNDO - W : 1025;   /* limites seguros */

    a->t++;
    if (fase == 0 && !p->ground && (p->x < 215 || p->x > 1050)) {   /* voltar para a arena */
        b = p->x < MUNDO / 2 ? PAD_RIGHT : PAD_LEFT;
        if (kit[eu] == COVEIRO && p->vy > 4 && !p->dash_ar && !p->jumps && !p->cool)
            return b | PAD_UP | PAD_SQUARE;                  /* dash para cima */
        if (p->vy > 2 && (a->t & 8)) b |= PAD_TRIANGLE;
        return b;
    }
    if (p->stun) { a->apanhou = 1; a->saltar = 0; return 0; }
    if (a->apanhou) {   /* acabou de apanhar: revida, escapa por cima ou esquiva */
        int r = sorte(100);
        a->apanhou = 0;
        mudar(a, FUGIR, 25 + sorte(30));
        if (pronto && adx < 62 && fabsf(dy) < 30 && !protegido && r < 30) return PAD_CROSS | dir;
        if (adx < 90 && r < 85) { a->defesa = 14 + sorte(14); return PAD_L1 | dir; }
        if (adx < 90) a->saltar = 34;
        if (a->saltar) return PAD_TRIANGLE | dir;
    }

    if (a->defesa) { a->defesa--; return PAD_L1 | dir; }   /* segurando a defesa */

    if (pronto && !p->esp_cd && p->ground && !protegido && adx < 75 && fabsf(dy) < 30 && sorte(60) == 0)
        return dir | PAD_L1 | PAD_SQUARE;                      /* poder */

    /* transformar quando for seguro */
    if (p->barra >= 100 && p->evo < 2 && (adx > 100 || o->stun || sorte(90) == 0))
        b |= PAD_R1;

    /* defesa: reage ao golpe com um pequeno atraso, e nem sempre */
    if (!o->atk || (o->arma && !o->dash && kit[!eu] != HEROI)) { a->viu = 0; a->reacao = 0; }
    else if (!a->viu) { a->viu = 1; a->reacao = 9 + sorte(9); }
    if (a->reacao && --a->reacao == 0 && pronto && adx < 90 && fabsf(dy) < 50) {
        int r = sorte(100);
        mudar(a, FUGIR, 16);
        if (r < 45) { a->defesa = 16 + sorte(10); return PAD_L1 | dir; }
        if (r < 75) return b | PAD_TRIANGLE | longe;
    }
    for (k = 0; k < 6; k++)                               /* balas chegando */
        if (o->bala[k].vida && fabsf(o->bala[k].x - p->x) < 130 &&
            (o->bala[k].x < p->x) == (o->bala[k].vx > 0) &&
            fabsf(o->bala[k].y - (p->y + H / 2)) < 30) vindo = 1;
    if (!vindo) a->bala = 0;
    else if (!a->bala) {
        a->bala = 1;
        if (sorte(100) < 45) b |= PAD_TRIANGLE;
    }

    /* abertura: o adversario errou ou esta atordoado */
    if (o->stun || (o->cool > 5 && !o->atk)) {
        if (!a->abertura && pronto && !protegido && adx < 160 && fabsf(dy) < 45 && sorte(100) < 45)
            mudar(a, ATACAR, 40);
        a->abertura = 1;
    } else a->abertura = 0;

    if (--a->tempo <= 0) {
        if (a->modo == ATACAR) mudar(a, FUGIR, 30 + sorte(30));
        else if (a->modo == FUGIR) mudar(a, RONDAR, 30 + sorte(50));
        else {   /* mais forte = mais ousada; pouca vida = mais cautelosa */
            int ousadia = 50 + (p->evo - o->evo) * 20 - (p->hp < 30 ? 20 : 0);
            if (sorte(100) < ousadia) mudar(a, ATACAR, 70);
            else mudar(a, RONDAR, 25 + sorte(40));
        }
    }
    if (protegido && a->modo == ATACAR) mudar(a, FUGIR, 25);

    /* se voce chegar perto, ela revida */
    if (!ao_alcance) a->colado = 0;
    else if (pronto && !protegido && ++a->colado > 12 + sorte(12)) {
        a->colado = 0;
        mudar(a, FUGIR, 30 + sorte(25));
        return b | PAD_CROSS | dir;
    }

    if (pronto && !p->ground && !protegido && dy > 20 && dy < 110 && adx < 45 && sorte(100) < 1)
        return b | PAD_DOWN | PAD_CROSS;               /* golpe de cima para baixo */

    /* agarra quem esta defendendo ou parado na frente */
    if (pronto && p->ground && !protegido && !o->preso && adx < 46 && fabsf(dy) < 22 &&
        sorte(100) < (o->defendendo ? 14 : 1)) {
        mudar(a, FUGIR, 30 + sorte(25));
        return b | PAD_CIRCLE | dir;
    }

    if (a->modo == ATACAR) {
        if (adx > 46) b |= dir;
        if (dy < -45 && a->t % 24 < 2) b |= PAD_TRIANGLE;
        if (dy > 60) b |= PAD_DOWN;
        if (pronto && !protegido) {
            int golpe = 0;
            if (adx < 28 && dy < -30 && dy > -72) golpe = PAD_UP | PAD_CROSS;
            else if (ao_alcance)
                golpe = dir | PAD_CROSS;
            if (golpe) { b |= golpe; mudar(a, FUGIR, 35 + sorte(35)); }
        }
    } else if (a->modo == RONDAR) {
        float ideal = p->evo == 2 ? 140 : kit[eu] == COWBOY ? 200 : 130;
        if (adx < ideal - 25) b |= longe;
        else if (adx > ideal + 35) b |= dir;
        else if ((a->t / 14) % 4 == 0) b |= dir;          /* ameaca e volta */
        else if ((a->t / 14) % 4 == 2) b |= longe;
        if (sorte(140) == 0) b |= PAD_TRIANGLE;
    } else {
        if (adx < 210) b |= longe;
        else if (p->face != (dx >= 0 ? 1 : -1)) b |= dir;  /* vira para olhar */
        /* encurralada: pula por cima de voce */
        if (adx < 110 && ((longe == PAD_LEFT && p->x < min + 30) ||
                          (longe == PAD_RIGHT && p->x > max - 30)) && !a->saltar) {
            a->saltar = 34;
            b |= PAD_TRIANGLE;
        } else if (fase != 0 && adx < 90 && p->ground && sorte(45) == 0)
            b |= PAD_TRIANGLE;                               /* foge para o outro andar */
    }
    if (a->saltar) {
        a->saltar--;
        b = (b & ~(PAD_LEFT | PAD_RIGHT)) | (a->saltar > 8 ? dir : 0);
        if (a->saltar == 20) b |= PAD_TRIANGLE;              /* pulo duplo */
    }

    if (kit[eu] == COVEIRO && p->evo == 2 && p->super >= 100 && !p->mordidas && pronto && !protegido && adx < 360 && fabsf(dy) < 30)
        b = (b & ~(PAD_LEFT | PAD_RIGHT)) | dir | PAD_R2;   /* chuva de morcegos */

    if (kit[eu] == NINJA && pronto && !protegido) {
        if (p->evo == 2 && p->super >= 100) b |= PAD_R2;
        else if (p->evo && adx > 90 && adx < 300 && sorte(90) == 0) b |= PAD_UP | PAD_CIRCLE;
    }

    if ((kit[eu] == LOBO || kit[eu] == BRUXA) && p->evo == 2 && p->super >= 100 && pronto &&
        !protegido && (kit[eu] == BRUXA || adx < 200)) b |= PAD_R2;
    if (kit[eu] == BRUXA && p->evo && !p->ground && p->vy > 3) b |= PAD_TRIANGLE;

    /* atira quando esta alinhada; a 12 so de perto */
    if (a->tiro) a->tiro--;
    float longe_max = kit[eu] == COVEIRO || kit[eu] == LOBO ? 170 : kit[eu] == BRUXA ? 240 : p->evo == 2 ? 230 : 420;
    float destino = p->x + (dx >= 0 ? 190 : -190);       /* onde o dash termina */
    if (kit[eu] != HEROI && pronto && !a->tiro && !protegido && adx > (kit[eu] == COVEIRO ? 50 : 90) && adx < longe_max &&
        fabsf(dy) < 26 && !a->saltar &&
        ((kit[eu] != COVEIRO && kit[eu] != LOBO) || fase != 0 || (destino > 225 && destino < 1050))) {
        b = (b & ~(PAD_LEFT | PAD_RIGHT)) | dir | PAD_SQUARE;
        a->tiro = 140 + sorte(110);
    }

    if (kit[eu] == HEROI && pronto && !protegido && fabsf(dy) < 30) {
        if (p->evo == 2 && p->super >= 100 && adx > 40 && adx < 180)
            b = (b & ~(PAD_LEFT | PAD_RIGHT)) | dir | PAD_R2;
        else if (adx < 70 && !a->tiro) {
            b = (b & ~(PAD_LEFT | PAD_RIGHT)) | dir | PAD_SQUARE;
            a->tiro = 70 + sorte(60);
        }
    }

    if (p->atk) b &= ~(PAD_LEFT | PAD_RIGHT);             /* termina o golpe antes de virar */

    if (!a->saltar && no_chao_baixo) {                    /* nao cair da arena */
        if (p->x < min) b &= ~PAD_LEFT;
        if (p->x > max) b &= ~PAD_RIGHT;
    }
    return b;
}

static int cpu(int eu)
{
    const int toques = PAD_CROSS | PAD_SQUARE | PAD_CIRCLE | PAD_TRIANGLE | PAD_R1 | PAD_R2;
    int b = pensar(eu);
    b &= ~(ia[eu].ultimo & toques);      /* solta o botao antes de apertar de novo */
    ia[eu].ultimo = b;
    return b;
}
