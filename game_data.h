// game_data.h
#ifndef GAME_DATA_H
#define GAME_DATA_H

#include <stdbool.h>
#include "types.h"

// Define um número máximo de inimigos que seu jogo pode ter
#define MAX_ENEMIES 10 // <--- NOVO DEFINE: Limite máximo de inimigos

typedef struct
{
    char map[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];
    int mapWidth;
    int mapHeight;

    Posicao posJogadorInicial;

    // player
    Vector2 playerPixelPos;
    float playerRotation;
    Vector2 playerVelocity;

    // inimigos
    Vector2 enemyPixelPos[MAX_ENEMIES];
    float enemyRotation[MAX_ENEMIES];
    Vector2 enemyVelocity[MAX_ENEMIES];
    Posicao posInimigoInicial[MAX_ENEMIES];
    int numEnemies;

    bool playerMovingForward;
    bool playerMovingBackward;
    bool playerTurningLeft;
    bool playerTurningRight;

    bool playerOnFinishLine;

    int vidaJogador;
    int voltasConcluidas;

    float invincibilityTimer;
    float invincibilityDuration;
    bool isInvincible;

    float damageCooldownTimer;
    float damageCooldownDuration;

    int screenWidth;
    int screenHeight;

    bool debugMode;

} GameData;

#endif // GAME_DATA_H