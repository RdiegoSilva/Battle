CHAPOLIN FIGHT - pacote com upgrade visual

Upgrade aplicado:
- HUD com painéis metálicos, bordas duplas, brilho e barras segmentadas.
- Identificação do personagem exibida no painel de cada jogador.
- Acabamento extra nos lutadores: reflexos, costuras e detalhes de material.
- Mantidos os personagens, controles, arenas, animações e lógica de combate.

O projeto continua usando renderização 2D por primitivas do GSKit, com aparência
2.5D/era PS2. Não é um renderer 3D poligonal real como Digimon Rumble Arena 2.
Para compilar, use um ambiente PS2SDK + gsKit configurado e execute:

    make clean && make

Observação: este ambiente não possui PS2SDK/gsKit instalado; portanto a compilação
final e a validação visual no PCSX2 precisam ser feitas no ambiente do projeto.
