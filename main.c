#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <raylib.h>
#include <math.h>
#include "map_renderer.h"
#include "game_states.h"
#include "map_loader.h"
#include "utils.h"
#include "game_data.h"

int main(void)
{
    GameData gameData = {0};

    // --- AJUSTE: Lógica de Tela Cheia Robusta ---
    // Configura a flag para tela cheia antes de criar a janela
    SetConfigFlags(FLAG_FULLSCREEN_MODE);
    // Inicializa a janela (com 0, 0 Raylib usa a dimensão do monitor)
    InitWindow(0, 0, "Corrida Maluca 2D");

    // Obtém as dimensões reais do monitor e as armazena
    gameData.settings.screenWidth = GetScreenWidth();
    gameData.settings.screenHeight = GetScreenHeight();
    gameData.settings.debugMode = false;
    printf("Resolução do monitor: %dx%d\n", gameData.settings.screenWidth, gameData.settings.screenHeight);

    // Calcula o tamanho dos tiles com base na resolução real
    float tileSizeX = (float)gameData.settings.screenWidth / MAX_MAP_WIDTH;
    float tileSizeY = (float)gameData.settings.screenHeight / MAX_MAP_HEIGHT;
    gameData.map.tileSize = fminf(tileSizeX, tileSizeY);

    SetTargetFPS(60);

    // Carregamento de todas as texturas
    gameData.playerCarTexture = LoadTexture("assets/textures/PlayerCar.png");
    gameData.enemyCarTexture = LoadTexture("assets/textures/EnemyCar.png");
    gameData.trackTexture = LoadTexture("assets/textures/Track.png");
    gameData.wallTexture = LoadTexture("assets/textures/Wall.png");
    gameData.finishLineTexture = LoadTexture("assets/textures/FinishLine.png");
    gameData.itemBoxTexture = LoadTexture("assets/textures/ItemBox.png");

    // --- AJUSTE: Detecta mapas e inicializa a seleção ---
    DiscoverAvailableMaps(&gameData);
    gameData.selectedMapIndex = 0;

    
    gameData.countdownTimer = 0.0f;     // comneça o temporizador
    gameData.isCountingDown = false;   
    strcpy(gameData.countdownMessage, "");

    GameScreen currentScreen = MENU;
    int currentMap = 0;
    bool gameStarted = false;

    // Loop principal do jogo
    while (!WindowShouldClose())
    {
        // --- ETAPA DE ATUALIZAÇÃO ---
        switch (currentScreen)
        {
        case MENU:
            RefreshMenu(&currentScreen, gameStarted, &gameData);
            break;
        case MAPA:
            RefreshMap(&currentScreen, &currentMap, &gameStarted, &gameData);
            break;
        case JOGO:
            RefreshGame(&currentScreen, &gameData);
            break;
        case WINNER:
            if (IsKeyPressed(KEY_ENTER))
            {
                currentScreen = MENU;
                gameStarted = false;
            }
            break;
        case PLAYER_ELIMINATED:
            if (IsKeyPressed(KEY_ENTER))
            {
                currentScreen = MENU;
                gameStarted = false;
            }
            break;
        case SAVE_GAME:
            RefreshSaveLoadScreen(&currentScreen, &gameStarted, &gameData, true);
            break;
        case LOAD_GAME:
            RefreshSaveLoadScreen(&currentScreen, &gameStarted, &gameData, false);
            break;
        case COUNTDOWN: 
            RefreshCountdown(&currentScreen, &gameData);
            break;
        }

        // --- ETAPA DE DESENHO ---
        BeginDrawing();
        ClearBackground((Color){30, 30, 30, 255});

        switch (currentScreen)
        {
        case MENU:
            ShowMenu(gameStarted, &gameData);
            break;
        case MAPA:
            ShowMap(&gameData);
            break;
        case JOGO:
            ShowGame(currentMap, &gameData);
            break;
        case WINNER:
            ShowWinnerScreen(&gameData);
            break;
        case PLAYER_ELIMINATED:
            ShowPlayerEliminatedScreen(&gameData);
            break;
        // <-- ADICIONADO: Desenho para as novas telas -->
        case SAVE_GAME:
            ShowSaveLoadScreen(&gameData, true);
            break;
        case LOAD_GAME:
            ShowSaveLoadScreen(&gameData, false);
            break;
        case COUNTDOWN:
            ShowCountdown(&gameData);
            break;
        }

        EndDrawing();
    }
    // Descarrega todas as texturas
    UnloadTexture(gameData.playerCarTexture);
    UnloadTexture(gameData.enemyCarTexture);
    UnloadTexture(gameData.trackTexture);
    UnloadTexture(gameData.wallTexture);
    UnloadTexture(gameData.finishLineTexture);
    UnloadTexture(gameData.itemBoxTexture);

    CloseWindow();
    return 0;
}