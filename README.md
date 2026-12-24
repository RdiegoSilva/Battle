# CHAPOLIN FIGHT — pacote low-poly 3D

## Atualizacoes
- Os sete personagens jogaveis agora passam pelo mesmo renderizador poligonal 3D low-poly.
- Chapolin recebeu malha e detalhes 3D proprios: uniforme vermelho, short e escudo amarelos, antenas e marreta.
- As formas evoluidas do lobisomem usam uma malha quadrupede 3D.
- O renderizador usa pecas poligonais de seis lados, iluminacao por face e ordenacao por profundidade.
- Aumentado o buffer de faces para acomodar os modelos e acessorios.
- Mantidos os enums, golpes, IA, HUD, cenarios e logica de combate existentes.

## Personagens
Bruce, Cowboy, Coveiro, Chapolin, Ninja, Lobisomem e Bruxa.

## Compilacao
Em ambiente com PS2SDK e gsKit configurados:

```sh
make clean && make
```

A compilacao final precisa ser executada no ambiente PS2SDK/gsKit. Esses componentes nao estao instalados neste ambiente, portanto nao afirmo que o ELF foi gerado ou testado no console.

Atualizacao visual: roupas com pecas 3D especificas por personagem, efeitos de energia orbitais nas evolucoes e escalas de altura distintas por personagem e nivel de transformacao. A escala visual e aplicada no modelo; as areas de colisao e regras de combate permanecem as do jogo.
