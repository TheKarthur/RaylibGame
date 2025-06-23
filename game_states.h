#ifndef GAME_STATES_H
#define GAME_STATES_H

#include "game_data.h"

// Enum para os diferentes estados/telas do jogo
typedef enum
{
    MENU,
    MAPA,
    JOGO
} GameScreen;

// --- Protótipos das Funções de Estado ---

// Funções de exibição (Mostrar/Desenhar)
void ShowMenu(bool gameStarted, GameData *data);
void ShowMap(GameData *data);
void ShowGame(int currentMap, GameData *data);

// Funções de atualização (Lógica)
void RefreshMenu(GameScreen *currentScreen, bool gameStarted, GameData *data);
void RefreshMap(GameScreen *currentScreen, int *currentMap, bool *gameStarted, GameData *data);
void RefreshGame(GameScreen *currentScreen, GameData *data);

// --- Protótipos das Funções Auxiliares ---

// Reinicia o estado do jogo (posições, vida, etc.) ao carregar um mapa
void RestartGame(GameData *data);

// Verifica colisão de um retângulo com as paredes do mapa (usado por player.c e enemy.c)
bool CheckCollisionWithMapWalls(Rectangle rect, GameData *data);

#endif // GAME_STATES_H