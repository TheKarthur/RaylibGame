#include <stdio.h>
#include <stdbool.h>
#include <raylib.h>
#include <math.h>
#include "map_renderer.h"
#include "game_states.h"
#include "map_loader.h"
#include "utils.h"
#include "game_data.h"

// --- Função para detectar os arquivos de mapa automaticamente ---
void DiscoverAvailableMaps(GameData *data)
{
    data->availableMaps = 0;
    char filename[32];
    int mapCounter = 1;

    while (true)
    {
        sprintf(filename, "pista%d.txt", mapCounter);
        // FileExists é uma função da Raylib que checa se o arquivo existe
        if (FileExists(filename))
        {
            data->availableMaps++;
            mapCounter++;
        }
        else
        {
            break; // Para o loop quando não encontrar o próximo arquivo
        }
    }
    printf("Encontrado(s) %d mapa(s).\n", data->availableMaps);
}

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

    // Calcula o tamanho dos tiles com base na resolução real
    float tileSizeX = (float)gameData.settings.screenWidth / MAX_MAP_WIDTH;
    float tileSizeY = (float)gameData.settings.screenHeight / MAX_MAP_HEIGHT;
    gameData.map.tileSize = fminf(tileSizeX, tileSizeY);

    SetTargetFPS(60);

    // Carregamento de todas as texturas
    gameData.playerCarTexture = LoadTexture("resources/PlayerCar.png");
    gameData.enemyCarTexture = LoadTexture("resources/EnemyCar.png");
    gameData.trackTexture = LoadTexture("resources/Track.png");
    gameData.wallTexture = LoadTexture("resources/Wall.png");
    gameData.finishLineTexture = LoadTexture("resources/FinishLine.png");
    gameData.itemBoxTexture = LoadTexture("resources/ItemBox.png");

    // --- AJUSTE: Detecta mapas e inicializa a seleção ---
    DiscoverAvailableMaps(&gameData);
    gameData.selectedMapIndex = 0;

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