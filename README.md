CHAPOLIN FIGHT — pacote atualizado

Alterações nesta versão:
- Nome exibido do primeiro personagem alterado de LUTADOR para BRUCE no seletor, HUD e tela de vitória.
- Mantidas as identificações internas do personagem (enum LUTADOR) para preservar golpes, animações, poderes e compatibilidade com a lógica existente.
- Mantido o acabamento visual 2.5D já presente: contornos, sombras, reflexos, detalhes de roupa e HUD metálico.

IMPORTANTE SOBRE OS GRÁFICOS:
O projeto atual desenha os personagens com primitivas 2D do GSKit. O resultado pode receber melhorias de volume e sombreamento, mas ainda não é um modelo 3D poligonal sólido como Digimon Rumble Arena 2. Para chegar a esse nível, será necessário criar/importar modelos 3D (malhas, materiais e animações) e implementar um renderer 3D no projeto. A imagem de referência incluída no pacote é apenas conceito visual, não é um modelo utilizável pelo jogo.

Compilação (em ambiente PS2SDK + gsKit configurado):
    make clean && make

A compilação não foi executada neste ambiente porque PS2SDK/gsKit não estão instalados.
