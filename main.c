// main.c
#include <stdio.h>
#include <stdbool.h>
#include <raylib.h>

#include "game_states.h" // Inclui definicoes de telas, constantes e funcoes de estado
#include "map_loader.h"  // Inclui funcoes de carregamento de mapa (e agora, map_loader.h inclui types.h e game_data.h)
#include "utils.h"       // Inclui funcoes utilitarias
#include "game_data.h"   // Inclui a struct GameData (e agora, game_data.h inclui types.h)
// REMOVIDO: Nao precisamos mais de includes redundantes,
// pois map_loader.h e game_data.h ja incluem types.h.
// #include "types.h" // Nao eh mais estritamente necessario aqui se game_data.h o inclui

// As constantes screenWidth e screenHeight sao declaradas como extern em game_states.h
// e definidas em game_states.c. Aqui elas sao acessiveis.

int main(void) {
    InitWindow(screenWidth, screenHeight, "raylib - Jogo com GameData"); // Titulo atualizado
    SetTargetFPS(60);

    TelaJogo telaAtual = MENU;
    int mapaAtual = 0;
    bool jogoIniciado = false;

    // A instancia principal da struct GameData
    GameData gameData;

    // Inicializacoes iniciais para a GameData
    // É uma boa prática inicializar todos os membros da struct
    // com valores default ou invalidos antes do primeiro uso.
    gameData.mapWidth = 0;
    gameData.mapHeight = 0;
    gameData.posJogadorInicial = (Posicao){-1, -1};
    gameData.posInimigoInicial = (Posicao){-1, -1};
    gameData.posJogadorAtual = (Posicao){-1, -1};
    gameData.posInimigoAtual = (Posicao){-1, -1};
    gameData.vidaJogador = 0; // Será setado para 100 por ReiniciarJogo
    gameData.voltasConcluidas = 0; // Será setado para 0 por ReiniciarJogo

    // TODO: Carregar texturas do jogo aqui
    // Ex: Texture2D playerTexture = LoadTexture("resources/player.png");
    // Lembre-se de UnloadTexture() antes de CloseWindow()

    while (!WindowShouldClose()) {
        switch (telaAtual) {
            case MENU:
                AtualizarMenu(&telaAtual, jogoIniciado);
                break;
            case MAPA:
                AtualizarMapa(&telaAtual, &mapaAtual, &jogoIniciado, &gameData);
                break;
            case JOGO:
                AtualizarJogo(&telaAtual, &gameData);
                break;
        }

        BeginDrawing();
        ClearBackground((Color){30, 30, 30, 255}); // Um fundo escuro

        switch (telaAtual) {
            case MENU:
                MostrarMenu(jogoIniciado);
                break;
            case MAPA:
                MostrarMapa();
                break;
            case JOGO:
                MostrarJogo(mapaAtual, &gameData);
                break;
        }

        EndDrawing();
    }

    // TODO: Descarregar texturas e outros recursos aqui
    // Ex: UnloadTexture(playerTexture);

    CloseWindow();
    return 0;
}