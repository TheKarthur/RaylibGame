#ifndef GAME_STATES_H
#define GAME_STATES_H

#include "game_data.h"

// Enum para as telas do jogo
typedef enum
{
    MENU,
    MAPA,
    JOGO,
    WINNER,
    PLAYER_ELIMINATED,
    SAVE_GAME,
    LOAD_GAME,
    COUNTDOWN
} GameScreen;

// --- Funções de Exibição ---
void ShowMenu(bool gameStarded, GameData *data);
void ShowMap(GameData *data);
void ShowGame(int currentMap, GameData *data);
void ShowWinnerScreen(GameData *data);
void ShowPlayerEliminatedScreen(GameData *data);
void ShowSaveLoadScreen(GameData *data, bool isSaving);
void ShowCountdown(int currentMap, GameData *data);

// --- Funções de Atualização ---
void RestartGame(GameData *data);
void RefreshMenu(GameScreen *currentScreen, bool gameStarted, GameData *data);
void RefreshMap(GameScreen *currentScreen, int *currentMap, bool *gameStarted, GameData *data);
void RefreshGame(GameScreen *currentScreen, GameData *data);
void RefreshSaveLoadScreen(GameScreen *currentScreen, bool *gameStarted, GameData *data, bool isSaving);
void RefreshCountdown(GameScreen *currentScreen, GameData *data);

// --- Funções Auxiliares ---
bool CheckCollisionWithMapWalls(Rectangle rect, GameData *data);

#endif // GAME_STATES_H