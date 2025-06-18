#ifndef GAME_DATA_H
#define GAME_DATA_H

#include <stdbool.h>
#include "types.h"

#define MAX_ENEMIES 10

typedef enum
{
    AI_STATE_GOING_TO_PRE_FINISH,
    AI_STATE_GOING_TO_POST_FINISH
} EnemyAIState;

typedef struct
{
    char map[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];
    int mapWidth;
    int mapHeight;

    Posicao posJogadorInicial;

    // Player
    Vector2 playerPixelPos;
    float playerRotation;
    Vector2 playerVelocity;

    // Enemies
    Vector2 enemyPixelPos[MAX_ENEMIES];
    float enemyRotation[MAX_ENEMIES];
    Vector2 enemyVelocity[MAX_ENEMIES];
    float enemySpeedMultiplier[MAX_ENEMIES];
    int enemyVoltasConcluidas[MAX_ENEMIES];
    Vector2 enemyLastPixelPos[MAX_ENEMIES];
    Posicao posInimigoInicial[MAX_ENEMIES];
    int numEnemies;

    // A* AI Data
    Posicao enemyPath[MAX_ENEMIES][MAX_PATH_LENGTH];
    int enemyPathSize[MAX_ENEMIES];
    int enemyCurrentPathIndex[MAX_ENEMIES];
    float enemyPathRecalculateTimer[MAX_ENEMIES];
    EnemyAIState enemyAIState[MAX_ENEMIES];

    // Player Input & State Flags
    bool playerMovingForward;
    bool playerMovingBackward;
    bool playerTurningLeft;
    bool playerTurningRight;
    bool playerOnFinishLine; 

    // Game State
    int vidaJogador;
    int voltasConcluidas;

    // Ranking Data
    int playerRank;
    int enemyRank[MAX_ENEMIES];
    int trackDistance[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];
    float rankingUpdateTimer;

    // Finish Line Data
    bool finishLineIsVertical;
    int finishLineTileCoord;
    int finishLineStart;
    int finishLineEnd;
    bool correctCrossingIsPositive;
    Vector2 playerLastPixelPos;

    // Timers & Cooldowns
    float invincibilityTimer;
    float invincibilityDuration;
    bool isInvincible;
    float damageCooldownTimer;
    float damageCooldownDuration;

    // Screen & Debug
    int screenWidth;
    int screenHeight;
    bool debugMode;

} GameData;

#endif // GAME_DATA_H