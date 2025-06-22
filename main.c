// main.c
#include <stdio.h>   // Para printf
#include <stdbool.h> // Para o tipo bool
#include <raylib.h>  // Para as funções da Raylib (InitWindow, SetTargetFPS, etc.)
#include <math.h> // Adicionado para fminf

// Inclusões dos módulos do seu jogo
#include "game_states.h" // Funções de estado do jogo (Mostrar/Atualizar telas)
#include "map_loader.h"  // Funções para carregar mapas
#include "utils.h"       // Funções utilitárias
#include "game_data.h"   // A estrutura principal do estado do jogo (inclui types.h)

int main(void)
{
    // Instância principal da struct GameData
    GameData gameData;

    // --- CONFIGURAÇÃO PARA TELA CHEIA ---
    // 1. Define a flag de tela cheia
    SetConfigFlags(FLAG_FULLSCREEN_MODE);

    // 2. Obtém as dimensões do monitor principal
    gameData.screenWidth = 1366;
    gameData.screenHeight = 768;

    // CONTROLE DO MODO DEBUG:
    gameData.debugMode = true; //-- Altere para 'false' para DESABILITAR os retângulos de colisão e outros visuais de debug.
                               //     Mantenha 'true' para ativá-los durante o desenvolvimento.

    float tileSizeX = (float)gameData.screenWidth / MAX_MAP_WIDTH;
    float tileSizeY = (float)gameData.screenHeight / MAX_MAP_HEIGHT;

    gameData.tileSize = fminf(tileSizeX, tileSizeY);

    // Inicializa a janela da Raylib usando as dimensões do monitor
    InitWindow(gameData.screenWidth, gameData.screenHeight, "RaylibGame"); // Título atualizado
    SetTargetFPS(60);                                                      // Define 60 frames por segundo

    // Variáveis de controle de fluxo do jogo
    TelaJogo telaAtual = MENU;
    int mapaAtual = 0;         // Guarda qual mapa está sendo jogado (1 ou 2)
    bool jogoIniciado = false; // Flag para saber se um jogo já foi iniciado (para opção "Continuar Jogo")

    // --- Inicializações INICIAIS para os membros de GameData ---
    // Estes serão resetados completamente por ReiniciarJogo quando um mapa for carregado.
    gameData.mapWidth = 0;
    gameData.mapHeight = 0;
    gameData.posJogadorInicial = (Posicao){-1, -1};
    gameData.numEnemies = 0;
    gameData.playerPixelPos = (Vector2){0.0f, 0.0f};
    gameData.playerRotation = 0.0f;
    gameData.playerVelocity = (Vector2){0.0f, 0.0f};

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        gameData.enemyPixelPos[i] = (Vector2){0.0f, 0.0f};
        gameData.enemyRotation[i] = 0.0f;
        gameData.enemyVelocity[i] = (Vector2){0.0f, 0.0f};
        gameData.posInimigoInicial[i] = (Posicao){-1, -1}; // Inicializa as posições iniciais do array
    }

    gameData.playerMovingForward = false;
    gameData.playerMovingBackward = false;
    gameData.playerTurningLeft = false;
    gameData.playerTurningRight = false;
    gameData.playerOnFinishLine = false;
    gameData.vidaJogador = 0;      // Será setado para 100 por ReiniciarJogo
    gameData.voltasConcluidas = 0; // Será setado para 0 por ReiniciarJogo
    gameData.invincibilityTimer = 0.0f;
    gameData.invincibilityDuration = 1.0f; // Duração padrão da invencibilidade
    gameData.isInvincible = false;
    gameData.damageCooldownTimer = 0.0f;
    gameData.damageCooldownDuration = 0.5f;

    // TODO: Carregar texturas do jogo aqui (ex: texturas dos carros, dos tiles)
    // Exemplo: Texture2D playerTexture = LoadTexture("resources/player.png");
    // Lembre-se de UNLOADTEXTURE() antes de CloseWindow() para liberar a memória

    // Loop principal do jogo
    while (!WindowShouldClose())
    { // Continua enquanto a janela não deve ser fechada
        // --- ETAPA DE ATUALIZAÇÃO (Lógica do Jogo) ---
        // A lógica de atualização é baseada na tela atual
        switch (telaAtual)
        {
        case MENU:
            AtualizarMenu(&telaAtual, jogoIniciado, &gameData); // Passa o ponteiro para gameData
            break;
        case MAPA:
            AtualizarMapa(&telaAtual, &mapaAtual, &jogoIniciado, &gameData); // Passa o ponteiro para gameData
            break;
        case JOGO:
            AtualizarJogo(&telaAtual, &gameData); // Passa o ponteiro para gameData
            break;
        }

        // --- ETAPA DE DESENHO (Renderização) ---
        BeginDrawing();                            // Inicia o modo de desenho na Raylib
        ClearBackground((Color){30, 30, 30, 255}); // Limpa a tela com um fundo escuro

        // A lógica de desenho também é baseada na tela atual
        switch (telaAtual)
        {
        case MENU:
            MostrarMenu(jogoIniciado, &gameData); // Passa o ponteiro para gameData
            break;
        case MAPA:
            MostrarMapa(&gameData); // Passa o ponteiro para gameData
            break;
        case JOGO:
            MostrarJogo(mapaAtual, &gameData); // Passa o ponteiro para gameData
            break;
        }

        EndDrawing(); // Finaliza o modo de desenho
    }

    // TODO: Descarregar texturas e outros recursos alocados aqui
    // Ex: UnloadTexture(playerTexture);

    CloseWindow(); // Fecha a janela e libera os recursos da Raylib
    return 0;      // Retorna 0 para indicar sucesso
}