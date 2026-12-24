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
    if (novo & (PAD_CIRCLE | PAD_TRIANGLE)) { tela = (tela == TELA_FASE) ? TELA_PREPARAR : TELA_MENU; return; }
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
        if (lado) fase = (fase + lado + 3) % 3;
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

static void exibir(float x, float pe, int tipo, int i, float escala)   /* boneco parado no menu */
{
    Fighter p = {0};
    p.face = i ? -1 : 1; p.ground = 1;
    rect(x - 16 * escala, pe - 3, 32 * escala, 6, RGBA(0, 0, 0, 60));
    int ant = kit[i];            /* boneco() le o personagem de kit[lado] */
    kit[i] = tipo;
    boneco(&p, i, x, pe, escala);
    kit[i] = ant;
}

static void cabecalho(const char *t, const char *rodape)
{
    rect(0, 16, 640, 44, RGBA(10, 5, 25, 100));
    rect(0, 58, 640, 2, RGB(255, 205, 50));
    escrito(t, 320, 28, 3, RGB(255, 205, 50));
    rect(0, 402, 640, 30, RGBA(10, 5, 25, 100));
    escrito(rodape, 320, 410, 2, RGB(245, 245, 255));
}
/* botao do rodape: 0 direcional, 1 X, 2 triangulo */
static void icone(float x, float y, int q)
{
    u64 borda = RGB(170, 175, 200);
    if (!q) { rect(x - 4, y - 11, 8, 22, borda); rect(x - 11, y - 4, 22, 8, borda); return; }
    circ(x, y, 12, borda); circ(x, y, 10, RGB(20, 20, 40));
    if (q == 1) {
        linha(x - 5, y - 5, x + 5, y + 5, 3, RGB(130, 160, 255));
        linha(x + 5, y - 5, x - 5, y + 5, 3, RGB(130, 160, 255));
    } else {
        u64 v = RGB(70, 220, 160);
        linha(x, y - 7, x + 6, y + 4, 2, v); linha(x + 6, y + 4, x - 6, y + 4, 2, v);
        linha(x - 6, y + 4, x, y - 7, 2, v);
    }
}
/* aba inclinada do topo */
static void aba(float x, float y, float w, float h, u64 c)
{
    rect(x + 10, y, w - 20, h, c);
    tri(x, y, x + 10, y, x + 10, y + h, c);
    tri(x + w - 10, y, x + w, y + h, x + w - 10, y + h, c);
}
/* tela de escolha: sete cartoes altos em fundo azul metalico */
static void seletor(void)
{
    static const char *nome[NKIT] = { "BRUCE", "COWBOY", "VAMPIRO", "CHAPOLIN", "NINJA", "LOBISOMEM", "BRUXA" };
    u64 branco = RGB(255, 255, 255), metal = RGB(105, 112, 150), fio = RGB(175, 180, 210);
    u64 cor[2] = { RGB(215, 35, 45), RGB(45, 90, 215) };
    u64 tc = GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0);
    int i, k;
    grad(0, 0, 640, 448, RGB(18, 18, 62), RGB(28, 30, 100));
    for (i = 0; i < 448; i += 6) rect(0, i, 640, 1, RGBA(0, 0, 0, 30));

    /* barra do topo e abas */
    rect(0, 46, 640, 14, metal); rect(0, 46, 640, 2, fio);
    aba(2, 30, 198, 36, metal);
    aba(8, 33, 68, 30, cor[0]);   escrito("P1", 41, 40, 2.6f, branco);
    aba(70, 33, 124, 30, TINTA);  escrito(nome[kit[0]], 132, 40, 2, branco);
    aba(198, 30, 204, 36, metal);
    aba(202, 33, 68, 30, cor[1]); escrito(jogadores == 1 ? "CPU" : "P2", 235, 40, 2.4f, branco);
    aba(264, 33, 134, 30, TINTA); escrito(nome[kit[1]], 330, 40, 2, branco);

    for (k = 0; k < NKIT; k++) {
        float x = 10 + k * 90, y = 84;
        if (k == MECANICO) {
            grad(x, y, 82, 188, RGB(40, 46, 100), RGB(22, 24, 62));
            retrato(x + 41, y + 112, 1.6f, k, kit[1] == k, 0);
        } else {
            float u = (k < MECANICO ? k : k - 1) * 84;
            gsKit_prim_sprite_texture(gs, &tretratos, x, y, u, 0,
                                      x + 82, y + 188, u + 82, 188, 1, tc);
        }
        rect(x, y + 188, 82, 36, TINTA);
        rect(x + 3, y + 192, 76, 28, kit[0] == k ? RGB(130, 20, 30) : RGB(28, 28, 52));
        escrito(nome[k], x + 41, y + 200, k == 5 ? 1.35f : 1.5f, branco);
        moldura(x - 1, y - 1, 84, 226, 2, metal);
    }
    for (i = 1; i >= 0; i--) {                   /* brilho da escolha */
        float x = 10 + kit[i] * 90, d = i && kit[0] == kit[1] ? 5 : 0;
        u64 c = cor[i];
        moldura(x - 7 - d, 77 - d, 96 + 2 * d, 238 + 2 * d, 3, i ? RGBA(45, 90, 215, 45) : RGBA(255, 40, 60, 45));
        moldura(x - 4 - d, 80 - d, 90 + 2 * d, 232 + 2 * d, 3, c);
        if (linha_sel == i && (quadro & 16))
            moldura(x - 2 - d, 82 - d, 86 + 2 * d, 228 + 2 * d, 2, branco);
    }

    /* paineis de baixo */
    aba(0, 320, 220, 14, metal);
    aba(30, 336, 580, 48, RGBA(8, 8, 35, 80));
    escrito(linha_sel ? (jogadores == 1 ? "ESCOLHENDO A CPU" : "ESCOLHENDO P2") : "ESCOLHENDO P1",
            320, 352, 2, fio);
    rect(0, 402, 640, 46, metal); rect(0, 402, 640, 2, fio);
    rect(0, 408, 640, 34, RGB(30, 32, 60));
    icone(54, 425, 0);  texto("SELECIONAR", 80, 418, 2, branco);
    icone(272, 425, 1); texto("CONFIRMAR", 298, 418, 2, branco);
    icone(486, 425, 2); texto("VOLTAR", 512, 418, 2, branco);
}
/* miniaturas das fases */
static void seletor_fase(void)
{
    static const char *nome[3] = { "CEU", "FAROESTE", "CEMITERIO" };
    static const char *desc[3] = { "ILHAS FLUTUANTES", "CIDADE COM DOIS ANDARES", "NOITE ENTRE OS TUMULOS" };
    u64 tc = GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0);
    u64 branco = RGB(255, 255, 255), ouro = RGB(255, 205, 50);
    int k;
    for (k = 0; k < 3; k++) {
        float x = 25 + k * 205, y = 126;
        moldura(x - 3, y - 3, 186, 136, 3, TINTA);
        if (k < 2)
            gsKit_prim_sprite_texture(gs, k ? &tfaroeste : &tfundo, x, y, 0, 0,
                                      x + 180, y + 130, 512, 256, 1, tc);
        if (k == 0) {
            rect(x + 40, y + 80, 100, 7, RGB(130, 200, 75));
            tri(x + 40, y + 87, x + 140, y + 87, x + 92, y + 112, RGB(90, 60, 55));
        } else if (k == 1) {
            rect(x, y + 104, 180, 26, RGB(190, 122, 80));
            rect(x + 20, y + 56, 46, 50, RGB(175, 65, 45)); rect(x + 114, y + 40, 48, 66, RGB(205, 165, 80));
        } else {
            grad(x, y, 180, 130, RGB(8, 8, 28), RGB(55, 35, 75));
            circ(x + 135, y + 32, 18, RGB(225, 230, 215));
            rect(x, y + 104, 180, 26, RGB(35, 30, 45));
            tumulo(x + 35, y + 105, 24, 40, 0); tumulo(x + 90, y + 105, 22, 34, 1);
            tumulo(x + 145, y + 105, 24, 38, 0); caveira(x + 63, y + 112, 6);
        }
        if (fase != k) rect(x, y, 180, 130, RGBA(5, 5, 18, 70));
        else moldura(x - 6, y - 6, 192, 142, 4, quadro & 16 ? branco : ouro);
        caixa(x + 10, 278, 160, 30);
        escrito(nome[k], x + 90, 285, 2, fase == k ? ouro : branco);
    }
    escrito(desc[fase], 320, 350, 2, branco);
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
        exibir(100, 364, MECANICO, 0, 2.0f); exibir(540, 364, COWBOY, 1, 2.0f);
        escrito("CIMA/BAIXO ESCOLHER    X CONFIRMAR", 320, 410, 2, branco);
    } else if (tela == TELA_PREPARAR) {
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
