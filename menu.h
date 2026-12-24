/* menu principal, preparacao da luta e controles */
static void reiniciar(void);
static int antes_menu = 0xFFFF;

static void menu_soltar(void) { antes_menu = 0xFFFF; }

/* Fonte suave proporcional por atlas de textura (nao bitmap 8-bit). */
static void texto(const char *s, float x, float y, float t, u64 c)
{
    for (; *s; ++s) {
        unsigned char ch = (unsigned char)*s;
        int idx;
        float u, v;
        if (ch == ' ') { x += 6 * t; continue; }
        if (ch < 32 || ch > 95) ch = '?';
        idx = (int)ch - 32;
        u = (float)(idx & 7) * 16.0f;
        v = (float)(idx >> 3) * 16.0f;
        gsKit_prim_sprite_texture(gs, &tfonte, x, y, u, v,
                                  x + 5.7f * t, y + 7.2f * t,
                                  u + 16, v + 16, 1,
                                  c);
        x += 6 * t;
    }
}
static void centro(const char *s, float y, float t, u64 c)
{ int n=0; while(s[n]) n++; texto(s,320-(n*6-1)*t/2,y,t,c); }

static void menu_atualizar(int b1, int b2)
{
    static int antes2 = 0xFFFF;
    int novo = b1 & ~antes_menu, novo2 = b2 & ~antes2;
    int lado = ((novo & PAD_RIGHT) != 0) - ((novo & PAD_LEFT) != 0);
    antes_menu = b1; antes2 = b2;
    if (tela == TELA_MENU) {
        if (novo & PAD_UP) item = (item + 4) % 5;
        if (novo & PAD_DOWN) item = (item + 1) % 5;
        if (novo & (PAD_CROSS | PAD_START)) {
            if (item == 2) tela = TELA_CONTROLES;
            else if (item == 3) tela = TELA_CREDITOS;
            else if (item == 4) item = 0;
            else { jogadores = item + 1; linha_sel = 0; tela = TELA_PREPARAR; }
        }
        return;
    }
    if (novo & PAD_CIRCLE) { tela = (tela == TELA_FASE) ? TELA_PREPARAR : TELA_MENU; return; }
    if (tela == TELA_CONTROLES || tela == TELA_CREDITOS) return;
    if (tela == TELA_PREPARAR) {
        if (novo & (PAD_UP | PAD_DOWN)) linha_sel = 1 - linha_sel;
        if (lado) { int j = linha_sel; kit[j] = (kit[j] + lado + NKIT) % NKIT; }
        if (jogadores == 2 && (novo2 & (PAD_LEFT | PAD_RIGHT)))
            kit[1] = (kit[1] + ((novo2 & PAD_RIGHT) ? 1 : NKIT-1)) % NKIT;
        if (novo & (PAD_CROSS | PAD_START)) tela = TELA_FASE;
        return;
    }
    if (tela == TELA_FASE) {
        if (lado) fase = !fase;
        if (novo & (PAD_CROSS | PAD_START)) { reiniciar(); tela = TELA_LUTA; }
    }
}

static void moldura(float x, float y, float w, float h, float e, u64 c)
{
    rect(x, y, w, e, c); rect(x, y + h - e, w, e, c);
    rect(x, y + e, e, h - 2 * e, c); rect(x + w - e, y + e, e, h - 2 * e, c);
}
static void escrito(const char *s, float cx, float y, float t, u64 c)
{
    int n = 0;
    while (s[n]) n++;
    texto(s, cx - (n * 6 - 1) * t / 2 + 2, y + 2, t, TINTA);
    texto(s, cx - (n * 6 - 1) * t / 2, y, t, c);
}
static void caixa(float x, float y, float w, float h)
{
    moldura(x - 3, y - 3, w + 6, h + 6, 3, TINTA);
    grad(x, y, w, h, RGBA(55, 35, 85, 110), RGBA(15, 10, 35, 118));
}
static void pausa_desenhar(void)
{
    static const char *op[3] = { "CONTINUAR", "REINICIAR", "SAIR AO MENU" };
    int i;
    /* O HUD de desenhar() termina restaurando a camera do mundo.
       A pausa e uma interface fixa: forca coordenadas 640x448 antes
       de desenhar o fundo escuro e o painel centralizado. */
    camera_tela();
    ox = oy = 0;
    rect(0, 0, 640, 448, RGBA(5, 5, 18, 185));
    caixa(174, 112, 292, 226);
    escrito("JOGO PAUSADO", 320, 140, 3, RGB(255, 205, 50));
    for (i = 0; i < 3; i++) {
        float y = 190 + i * 43;
        if (i == pausa_item) moldura(204, y - 5, 232, 34, 3, RGB(255, 205, 50));
        escrito(op[i], 320, y + 2, 3, i == pausa_item ? RGB(255, 220, 90) : RGB(245, 245, 255));
    }
    escrito("START PAUSA", 320, 318, 2, RGB(180, 180, 205));
}

static void exibir(float x, float pe, int i, float escala)   /* boneco parado no menu */
{
    Fighter p = {0};
    p.face = i ? -1 : 1; p.ground = 1;
    rect(x - 16 * escala, pe - 3, 32 * escala, 6, RGBA(0, 0, 0, 60));
    boneco(&p, i, x, pe, escala);
}

static void cabecalho(const char *t, const char *rodape)
{
    rect(0, 16, 640, 44, RGBA(10, 5, 25, 100));
    rect(0, 58, 640, 2, RGB(255, 205, 50));
    escrito(t, 320, 28, 3, RGB(255, 205, 50));
    rect(0, 402, 640, 30, RGBA(10, 5, 25, 100));
    escrito(rodape, 320, 410, 2, RGB(245, 245, 255));
}
/* quatro cartoes em cima, os dois escolhidos embaixo */
static void seletor(void)
{
    static const char *nome[NKIT] = { "LUTADOR", "COWBOY", "VAMPIRO", "CHAPOLIN" };
    static const char *classe[NKIT] = { "ENERGIA", "PISTOLEIRO", "CHUVA DE MORCEGOS", "MARRETA BIONICA" };
    u64 branco = RGB(255, 255, 255), ouro = RGB(255, 205, 50);
    u64 cor[2] = { RGB(240, 75, 60), RGB(60, 140, 255) };
    int i, k;
    for (k = 0; k < NKIT; k++) {
        float x = 94 + k * 116, y = 86;
        int dono = kit[0] == k ? 0 : kit[1] == k ? 1 : -1;
        caixa(x, y, 104, 112);
        retrato(x + 52, y + 54, 1.7f, k, dono < 0 ? 0 : dono, 0);
        rect(x, y + 92, 104, 20, TINTA);
        escrito(nome[k], x + 52, y + 95, 2, dono >= 0 ? ouro : branco);
        moldura(x, y, 104, 112, 2, RGB(160, 140, 190));
    }
    for (i = 0; i < 2; i++) {                    /* cursores e etiquetas */
        float x = 94 + kit[i] * 116, d = i && kit[0] == kit[1] ? 7 : 4;
        float tx = x + (i ? 82 : 22);
        moldura(x - d, 86 - d, 104 + 2 * d, 112 + 2 * d, 3,
                linha_sel == i && (quadro & 16) ? branco : cor[i]);
        rect(tx - 22, 65, 44, 18, cor[i]);
        escrito(!i ? "P1" : jogadores == 1 ? "CPU" : "P2", tx, 67, 2, branco);
    }
    for (i = 0; i < 2; i++) {                    /* paineis grandes */
        float x = i ? 334 : 46;
        caixa(x, 214, 260, 178);
        moldura(x, 214, 260, 178, linha_sel == i ? 4 : 2, cor[i]);
        escrito(!i ? "JOGADOR 1" : jogadores == 1 ? "CPU" : "JOGADOR 2", x + 130, 222, 2,
                linha_sel == i ? ouro : branco);
        exibir(x + 130, 366, kit[i], 1.6f);
        escrito(classe[kit[i]], x + 130, 373, 2, ouro);
        if (linha_sel == i || (i && jogadores == 2)) {
            escrito("<", x + 30, 290, 4, ouro);
            escrito(">", x + 230, 290, 4, ouro);
        }
    }
    escrito("VS", 320, 294, 2, ouro);
}
/* miniaturas das fases */
static void seletor_fase(void)
{
    u64 tc = GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0);
    u64 branco = RGB(255, 255, 255), ouro = RGB(255, 205, 50);
    int k;
    for (k = 0; k < 2; k++) {
        float x = 40 + k * 300, y = 116;
        moldura(x - 3, y - 3, 266, 156, 3, TINTA);
        gsKit_prim_sprite_texture(gs, k ? &tfaroeste : &tfundo, x, y, 0, 0,
                                  x + 260, y + 150, 512, 256, 1, tc);
        if (k) {
            rect(x, y + 120, 260, 30, RGB(190, 122, 80));
            rect(x + 24, y + 62, 62, 58, RGB(175, 65, 45)); rect(x + 18, y + 58, 74, 7, RGB(235, 205, 150));
            rect(x + 170, y + 44, 66, 76, RGB(205, 165, 80)); rect(x + 164, y + 40, 78, 7, RGB(235, 205, 150));
        } else {
            rect(x + 60, y + 92, 140, 8, RGB(130, 200, 75));
            tri(x + 60, y + 100, x + 200, y + 100, x + 132, y + 134, RGB(90, 60, 55));
            rect(x + 24, y + 58, 56, 6, RGB(130, 200, 75));
            rect(x + 180, y + 58, 56, 6, RGB(130, 200, 75));
        }
        if (fase != k) rect(x, y, 260, 150, RGBA(5, 5, 18, 70));
        else moldura(x - 6, y - 6, 272, 162, 4, quadro & 16 ? branco : ouro);
        caixa(x + 30, 284, 200, 34);
        escrito(k ? "FAROESTE" : "CEU", x + 130, 290, 3, fase == k ? ouro : branco);
    }
    escrito(fase ? "CIDADE COM DOIS ANDARES" : "ILHAS FLUTUANTES", 320, 350, 2, branco);
}

static void menu_desenhar(void)
{
    static const char *op[5] = { "1 JOGADOR", "2 JOGADORES", "CONTROLES", "CREDITOS", "SAIR" };
    static const char *botao[9] = { "TRIANGULO", "X", "BAIXO + X", "QUADRADO", "CIRCULO",
                                    "L1", "R1", "R2", "START/SELECT" };
    static const char *acao[9] = { "PULAR", "BATER (3 = FORTE)", "GOLPE NO AR", "ESPECIAL", "AGARRAR",
                                   "DEFENDER", "TRANSFORMAR (ATE 3)", "PODER (SO FORMA 3)", "PAUSA / MENU" };
    u64 branco = RGB(255, 255, 255), ouro = RGB(255, 205, 50);
    int i;
    quadro++;
    ox = oy = 0;
    camx = 640; camy = 150; cz = 0.5f;
    cenario();                       /* mostra a fase escolhida inteira */
    camera_tela();
    rect(0, 0, 640, 448, RGBA(10, 5, 25, 70));

    if (tela == TELA_MENU) {
        titulo(0, 35, 10, RGB(40, 15, 35));
        titulo(0, 31, 10, ouro);
        escrito("FIGHT", 320, 86, 4, branco);
        for (i = 0; i < 5; i++) {
            float y = 136 + i * 46;
            caixa(200, y, 240, 34);
            if (i == item) {
                rect(200, y, 240, 34, RGB(175, 45, 45));
                moldura(197, y - 3, 246, 40, 3, ouro);
            }
            escrito(op[i], 320, y + 7, 3, i == item ? ouro : branco);
        }
        exibir(100, 364, 3, 2.0f); exibir(540, 364, 1, 2.0f);
        escrito("CIMA/BAIXO ESCOLHER    X CONFIRMAR", 320, 410, 2, branco);
    } else if (tela == TELA_PREPARAR) {
        cabecalho("ESCOLHA O LUTADOR", "CIMA/BAIXO LADO   X AVANCAR   O VOLTAR");
        seletor();
    } else if (tela == TELA_FASE) {
        cabecalho("ESCOLHA A FASE", "ESQ/DIR FASE   X LUTAR   O VOLTAR");
        seletor_fase();
    } else if (tela == TELA_CREDITOS) {
        cabecalho("CREDITOS", "O VOLTAR");
        caixa(120, 130, 400, 200);
        escrito("CHAPOLIN FIGHT", 320, 160, 3, ouro);
        escrito("DESENVOLVIMENTO INDEPENDENTE", 320, 208, 2, branco);
        escrito("JOGO FEITO PARA PLAYSTATION 2", 320, 236, 2, branco);
        escrito("OBRIGADO POR JOGAR", 320, 286, 2, ouro);
    } else {
        cabecalho("CONTROLES", "O VOLTAR");
        caixa(80, 78, 480, 308);
        for (i = 0; i < 9; i++) {
            float y = 88 + i * 33;
            if (i & 1) rect(84, y - 6, 472, 30, RGBA(255, 255, 255, 14));
            texto(botao[i], 100, y + 2, 2, ouro);
            texto(acao[i], 290, y + 2, 2, branco);
        }
    }
}
