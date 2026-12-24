/* menu principal, preparacao da luta e controles */
static void reiniciar(void);
static int antes_menu = 0xFFFF;

static void menu_soltar(void) { antes_menu = 0xFFFF; }

/* Fonte arcade 5x7: legivel em TV e sem textura externa. */
static const unsigned char *glifo(char c)
{
    static const unsigned char g[36][7] = {
      {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
      {2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
      {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},
      {14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
      {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},
      {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},
      {14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
      {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},
      {17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
    };
    if(c>='0'&&c<='9') return g[c-'0'];
    if(c>='A'&&c<='Z') return g[10+c-'A'];
    return 0;
}
static void texto(const char *s, float x, float y, float t, u64 c)
{
    int r,col;
    for(;*s;s++,x+=6*t) { const unsigned char *a=glifo(*s); if(*s==' ') continue;
        for(r=0;r<7;r++) for(col=0;col<5;col++) if(a && (a[r]&(1<<(4-col)))) rect(x+col*t,y+r*t,t,t,c);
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
        if (novo & (PAD_UP | PAD_DOWN)) linha_sel = jogadores == 2 ? 1-linha_sel : 0;
        if (lado) { int j = jogadores == 1 ? 0 : linha_sel; kit[j] = (kit[j] + lado + NKIT) % NKIT; }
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
    texto(s, cx - (n * 4 - 1) * t / 2 + 2, y + 2, t, TINTA);
    texto(s, cx - (n * 4 - 1) * t / 2, y, t, c);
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
    escrito("JOGO PAUSADO", 320, 140, 6, RGB(255, 205, 50));
    for (i = 0; i < 3; i++) {
        float y = 190 + i * 43;
        if (i == pausa_item) moldura(204, y - 5, 232, 34, 3, RGB(255, 205, 50));
        escrito(op[i], 320, y + 3, 4, i == pausa_item ? RGB(255, 220, 90) : RGB(245, 245, 255));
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

/* quadrados dos personagens: P1 vermelho, P2 ou CPU azul */
#define QX(k) (171 + (k) * 76)
static void seletor(void)
{
    static const char *nome[NKIT] = { "LUTADOR", "COWBOY", "VAMPIRO", "CHAPOLIN" };
    u64 branco = RGB(255, 255, 255), ouro = RGB(255, 205, 50);
    u64 lado[2] = { RGB(240, 75, 60), RGB(60, 140, 255) };
    int i, k;
    escrito("SELECAO DE LUTADORES", 320, 91, 4, ouro);
    escrito("ESQUERDA E DIREITA PARA ESCOLHER", 320, 115, 2, branco);
    for (k = 0; k < NKIT; k++) {                 /* os quadrados */
        float x = QX(k), y = 156;
        int dono = kit[0] == k ? 0 : kit[1] == k ? 1 : -1;
        caixa(x, y, 70, 84);
        if (dono >= 0)
            grad(x, y, 70, 84, dono ? RGBA(60, 120, 230, 90) : RGBA(230, 70, 60, 90),
                 RGBA(20, 10, 40, 40));
        retrato(x + 35, y + 50, 1.45f, k, dono < 0 ? 0 : dono, 0);
        moldura(x, y, 70, 84, 2, RGB(160, 140, 190));
        escrito(nome[k], x + 35, 256, 2, dono >= 0 ? ouro : branco);
        if (kit[0] == k && kit[1] == k) escrito("P1 P2", x + 35, 271, 2, ouro);
    }
    for (i = 0; i < 2; i++) {                    /* cursores */
        float x = QX(kit[i]), y = 156;
        float d = (i && kit[0] == kit[1]) ? 10 : 5;
        int ativo = linha_sel == i || (i == 1 && jogadores == 2);
        u64 c = ativo && (quadro & 16) ? branco : lado[i];
        const char *etq = !i ? "P1" : jogadores == 1 ? "CPU" : "P2";
        float tx = i ? x + 56 : x + 14;
        moldura(x - d, y - d, 70 + 2 * d, 84 + 2 * d, 4, c);
        rect(tx - 21, 123, 42, 19, lado[i]);
        escrito(etq, tx, 125, 3, branco);
    }
    for (i = 0; i < 2; i++) {                    /* personagem grande de cada lado */
        float x = i ? 476 : 24;
        caixa(x, 130, 140, 160);
        moldura(x, 130, 140, 160, linha_sel == i ? 4 : 2, lado[i]);
        exibir(x + 70, 278, kit[i], 1.8f);
        escrito(!i ? "JOGADOR 1" : jogadores == 1 ? "CPU" : "JOGADOR 2", x + 70, 296, 3,
                linha_sel == i ? ouro : branco);
        escrito(kit[i] == LUTADOR ? "ENERGIA" : kit[i] == COWBOY ? "PISTOLEIRO" :
                kit[i] == COVEIRO ? "CHUVA DE MORCEGOS" : "CHAPOLIN", x + 70, 310, 2, ouro);
    }
}
/* miniaturas das fases */
static void seletor_fase(void)
{
    u64 tc = GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0);
    u64 branco = RGB(255, 255, 255), ouro = RGB(255, 205, 50);
    int k;
    escrito("FASE", 118, 347, 4, linha_sel == 2 ? ouro : branco);
    for (k = 0; k < 2; k++) {
        float x = 170 + k * 170, y = 320;
        moldura(x - 3, y - 3, 146, 76, 3, TINTA);
        gsKit_prim_sprite_texture(gs, k ? &tfaroeste : &tfundo, x, y, 0, 0,
                                  x + 140, y + 70, 512, 256, 1, tc);
        if (k) {
            rect(x + 8, y + 24, 34, 34, RGB(175, 65, 45)); rect(x + 5, y + 22, 40, 4, RGB(235, 205, 150));
            rect(x + 98, y + 14, 34, 44, RGB(205, 165, 80)); rect(x + 95, y + 12, 40, 4, RGB(235, 205, 150));
        } else {
            rect(x + 30, y + 46, 80, 5, RGB(130, 200, 75));
            tri(x + 30, y + 51, x + 110, y + 51, x + 68, y + 66, RGB(90, 60, 55));
        }
        rect(x, y + 55, 140, 15, RGBA(10, 5, 25, 90));
        escrito(k ? "FAROESTE" : "CEU", x + 70, y + 58, 2, fase == k ? ouro : branco);
        if (fase == k)
            moldura(x - 5, y - 5, 150, 80, 4, linha_sel == 2 && (quadro & 16) ? branco : ouro);
    }
}

static void menu_desenhar(void)
{
    static const char *op[5] = { "1 JOGADOR", "2 JOGADORES", "CONTROLES", "CREDITOS", "SAIR" };
    u64 branco = RGB(255, 255, 255), ouro = RGB(255, 205, 50);
    int i;
    quadro++;
    ox = oy = 0;
    camx = 640; camy = 150; cz = 0.5f;
    cenario();                       /* mostra a fase escolhida inteira */
    camera_tela();
    rect(0, 0, 640, 448, RGBA(10, 5, 25, 70));
    titulo(207, 43, 10, RGB(40, 15, 35));
    titulo(203, 39, 10, ouro);

    if (tela == TELA_MENU) {
        escrito("CHAPOLIN FIGHT", 320, 94, 6, ouro);
        for (i = 0; i < 5; i++) { float y = 145 + i * 43; caixa(205,y,230,34);
            if(i==item) moldura(201,y-4,238,42,3,ouro);
            escrito(op[i],320,y+8,3,i==item?ouro:branco); }
        exibir(92,360,3,2.1f); exibir(548,360,1,2.1f);
        escrito("X CONFIRMAR   START SELECIONAR",320,414,2,branco);
    } else if (tela == TELA_PREPARAR) {
        escrito("1  ESCOLHA OS PERSONAGENS",320,75,4,ouro); seletor();
        escrito("X AVANCAR     CIRCULO VOLTAR",320,412,3,branco);
    } else if (tela == TELA_FASE) {
        escrito("2  ESCOLHA A FASE",320,95,5,ouro); seletor_fase();
        escrito("ESQUERDA / DIREITA - ESCOLHER",320,285,2,branco);
        escrito("X INICIAR LUTA   CIRCULO VOLTAR",320,412,3,branco);
    } else if (tela == TELA_CREDITOS) {
        caixa(105,110,430,260); escrito("CREDITOS",320,135,6,ouro);
        centro("CHAPOLIN FIGHT",205,4,branco); centro("DESENVOLVIMENTO INDEPENDENTE",242,2,branco);
        centro("JOGO FEITO PARA PLAYSTATION 2",270,2,branco); centro("OBRIGADO POR JOGAR",310,3,ouro);
        escrito("CIRCULO VOLTAR",320,400,3,branco);
    } else {
        static const char *aj[9] = { "TRIANGULO PULAR", "X BATER  3 SEGUIDOS FORTE",
            "NO AR  BAIXO E X", "QUADRADO ESPECIAL", "CIRCULO AGARRAR", "L1 DEFENDER",
            "R1 TRANSFORMAR ATE FORMA 3", "R2 PODER SO NA FORMA 3", "START PAUSAR  SELECT MENU" };
        caixa(100, 112, 440, 272);
        for (i = 0; i < 9; i++) centro(aj[i], 122 + i * 29, 4, branco);
        escrito("CIRCULO VOLTAR", 320, 400, 3, ouro);
    }
}
