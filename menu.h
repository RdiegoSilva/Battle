/* menu principal, preparacao da luta e controles */
static void reiniciar(void);
static int antes_menu = 0xFFFF;

static void menu_soltar(void) { antes_menu = 0xFFFF; }

static void texto(const char *s, float x, float y, float t, u64 c)
{
    static const u16 az[26] = {
        0x2BED,0x6BAE,0x3923,0x6B6E,0x79A7,0x79A4,0x396B,0x5BED,0x7497,0x126A,
        0x5BAD,0x4927,0x5FED,0x6B6D,0x2B6A,0x6BA4,0x2B7B,0x6BAD,0x388E,0x7492,
        0x5B6F,0x5B6A,0x5BFD,0x5AAD,0x5A92,0x72A7 };
    int i;
    for (; *s; s++, x += t * 4) {
        u16 g = 0;
        if (*s >= 'A' && *s <= 'Z') g = az[*s - 'A'];
        else if (*s == '1') g = 0x2C97;
        else if (*s == '2') g = 0x62A7;
        for (i = 0; i < 15; i++)
            if (g & (1 << (14 - i)))
                rect(x + (i % 3) * t, y + (i / 3) * t, t, t, c);
    }
}
static void centro(const char *s, float y, float t, u64 c)
{
    int n = 0;
    while (s[n]) n++;
    texto(s, 320 - (n * 4 - 1) * t / 2, y, t, c);
}

static void menu_atualizar(int b1, int b2)
{
    static int antes2 = 0xFFFF;
    int novo = b1 & ~antes_menu, novo2 = b2 & ~antes2;
    int lado = ((novo & PAD_RIGHT) != 0) - ((novo & PAD_LEFT) != 0);
    antes_menu = b1; antes2 = b2;

    if (tela == TELA_MENU) {
        if (novo & PAD_UP) item = (item + 2) % 3;
        if (novo & PAD_DOWN) item = (item + 1) % 3;
        if (novo & (PAD_CROSS | PAD_START)) {
            if (item == 2) tela = TELA_CONTROLES;
            else { jogadores = item + 1; linha_sel = 0; tela = TELA_PREPARAR; }
        }
        return;
    }
    if (novo & PAD_CIRCLE) { tela = TELA_MENU; return; }
    if (tela == TELA_CONTROLES) return;

    if (novo & PAD_UP) linha_sel = (linha_sel + 2) % 3;
    if (novo & PAD_DOWN) linha_sel = (linha_sel + 1) % 3;
    if (lado) {
        if (linha_sel == 2) fase = !fase;
        else kit[linha_sel] = !kit[linha_sel];
    }
    if (jogadores == 2 && (novo2 & (PAD_LEFT | PAD_RIGHT))) kit[1] = !kit[1];
    if (novo & (PAD_CROSS | PAD_START)) { reiniciar(); tela = TELA_LUTA; }
}

static void menu_desenhar(void)
{
    static const char *op[3] = { "1 JOGADOR", "2 JOGADORES", "CONTROLES" };
    static const char *nome[2] = { "LUTADOR", "COWBOY" };
    u64 branco = RGB(255, 255, 255), ouro = RGB(255, 205, 50);
    int i;
    quadro++;
    ox = oy = 0;
    cenario();                       /* mostra a fase escolhida */
    rect(0, 0, 640, 448, RGBA(10, 5, 25, 70));
    titulo(207, 43, 10, RGB(40, 15, 35));
    titulo(203, 39, 10, ouro);

    if (tela == TELA_MENU) {
        for (i = 0; i < 3; i++)
            centro(op[i], 170 + i * 55, 6, i == item ? ouro : branco);
        texto("X", 120, 170 + item * 55, 6, ouro);
        centro("X CONFIRMAR", 400, 3, branco);
    } else if (tela == TELA_PREPARAR) {
        for (i = 0; i < 3; i++) {
            u64 c = i == linha_sel ? ouro : branco;
            float y = 120 + i * 40;
            texto(i == 0 ? "JOGADOR 1" : i == 2 ? "FASE" :
                  jogadores == 1 ? "CPU" : "JOGADOR 2", 130, y, 4, c);
            texto(i == 2 ? (fase ? "FAROESTE" : "CEU") : nome[kit[i]], 370, y, 4, c);
        }
        for (i = 0; i < 2; i++) {    /* previa dos personagens */
            Fighter p = {0};
            p.x = i ? 400 : 212; p.y = 270; p.face = i ? -1 : 1; p.ground = 1;
            lutador(&p, i);
        }
        centro("X LUTAR     CIRCULO VOLTAR", 400, 3, branco);
    } else {
        static const char *aj[7] = { "X PULAR", "QUADRADO ATACAR",
            "CIRCULO GOLPE FORTE", "COWBOY  CIRCULO ATIRA", "R1 ESQUIVAR",
            "TRIANGULO TRANSFORMAR", "SELECT VOLTA AO MENU" };
        for (i = 0; i < 7; i++) centro(aj[i], 130 + i * 34, 4, branco);
        centro("CIRCULO VOLTAR", 400, 3, ouro);
    }
}
