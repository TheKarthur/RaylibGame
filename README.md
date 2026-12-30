# Corrida Maluca 2D (RaylibGame)

Jogo de corrida 2D desenvolvido em **C** com a biblioteca **[Raylib](https://www.raylib.com/)**, contando com oponentes controlados por inteligência artificial via algoritmo **A\***, sistema de itens, múltiplos mapas e ranking de partidas.

## Funcionalidades

- **Tela cheia responsiva** com cálculo dinâmico do tamanho dos tiles a partir da resolução do monitor.
- **Inteligência Artificial (`astar.c`, `enemy.c`)**: navegação de carros inimigos na pista utilizando busca de caminho A\*.
- **Sistema de itens e colisões (`items.c`, `collision.c`)**: caixas de itens distribuídas pela pista e detecção de colisões.
- **Mapas e persistência (`map_loader.c`, `save_load.c`, `ranking.c`)**: descoberta automática de pistas disponíveis, carregamento/salvamento de progresso e tabela de ranking.

## Estrutura do Projeto

- `main.c` — Loop principal, inicialização da Raylib e carregamento de texturas.
- `game_states.c/.h`, `game_data.h`, `types.h` — Gerenciamento de estados e estruturas globais do jogo.
- `player.c/.h`, `enemy.c/.h`, `astar.c/.h` — Lógica do jogador e IA dos adversários.
- `map_loader.c/.h`, `map_renderer.c/.h` — Carregamento e renderização dos mapas.
- `race_logic.c/.h`, `collision.c/.h`, `items.c/.h` — Regras de corrida, física/colisão e itens.
- `ranking.c/.h`, `save_load.c/.h`, `utils.c/.h` — Ranking, persistência e utilitários.
- `assets/` — Texturas e recursos gráficos do jogo.

## Como compilar e executar

Requer **Raylib** e um compilador C (como GCC / MinGW / w64devkit):

```bash
make
```

Ajuste `RAYLIB_PATH` e `COMPILER_PATH` no `Makefile` conforme o caminho de instalação da Raylib no seu sistema.
