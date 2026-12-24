CHAPOLIN FIGHT - ajuste de fonte e desempenho

Alteracoes:
- Fonte suavizada por atlas de textura anti-aliased (font_atlas.h), sem fonte bitmap 5x7.
- Logotipo CHAPOLIN redesenhado usando a nova fonte.
- Circulos usam vertices pre-calculados, evitando sinf/cosf repetidos em cada primitiva.
- Linhas usam aproximacao de comprimento para evitar sqrtf em cada chamada.
- Reduzidos efeitos decorativos de fundo por frame (passaros, brilhos e vagalumes).
- Os dois lutadores sao atualizados em todos os frames para movimento consistente.

Compilar no ambiente PS2SDK: make clean && make
Observacao: o ambiente de edicao nao possui PS2SDK/GSKit para executar uma compilacao real nem validar FPS no PCSX2.
