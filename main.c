#include <stdio.h>
#include <stdbool.h>
#include <raylib.h>
#include <math.h>
#include "map_renderer.h"
#include "game_states.h"
#include "map_loader.h"
#include "utils.h"
#include "game_data.h"


int main(void)
{
    SetConfigFlags(FLAG_FULLSCREEN_MODE);
    GameData gameData = {0};

    gameData.settings.screenWidth = 1366;
    gameData.settings.screenHeight = 768;
    gameData.settings.debugMode = true;

    float tileSizeX = (float)gameData.settings.screenWidth / MAX_MAP_WIDTH;
    float tileSizeY = (float)gameData.settings.screenHeight / MAX_MAP_HEIGHT;

    gameData.map.tileSize = fminf(tileSizeX, tileSizeY);

    InitWindow(gameData.settings.screenWidth, gameData.settings.screenHeight, "Corrida Maluca 2D");
    SetTargetFPS(60);

    gameData.playerCarTexture = LoadTexture("resources/PlayerCar.png");
    gameData.enemyCarTexture = LoadTexture("resources/EnemyCar.png");
    gameData.trackTexture = LoadTexture("resources/Track.png");
    gameData.wallTexture = LoadTexture("resources/Wall.png");
    gameData.finishLineTexture = LoadTexture("resources/FinishLine.png");
    gameData.itemBoxTexture = LoadTexture("resources/ItemBox.png");

    GameScreen currentScreen = MENU;
    int currentMap = 0;
    bool gameStarted = false;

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

    UnloadTexture(gameData.playerCarTexture);
    UnloadTexture(gameData.enemyCarTexture);
    UnloadTexture(gameData.trackTexture);     
    UnloadTexture(gameData.wallTexture);      
    UnloadTexture(gameData.finishLineTexture); 
    UnloadTexture(gameData.itemBoxTexture);

    CloseWindow();
    return 0;
}