#ifndef GAME_DATA_H
#define GAME_DATA_H

#include <stdbool.h>
#include "types.h"

#define MAX_ENEMIES 10
#define MAX_PARTICIPANTS (1 + MAX_ENEMIES)

typedef enum
{
    AI_STATE_GOING_TO_PRE_FINISH,
    AI_STATE_GOING_TO_POST_FINISH
} EnemyAIState;

typedef struct
{
    int id;
    bool isPlayer;
    int rank;
} RankResult;

typedef enum {
    LAP_STATE_AWAY,
    LAP_STATE_ENTERED_CORRECTLY,
    LAP_STATE_EXITED_CORRECTLY,
    LAP_STATE_ENTERED_INCORRECTLY,
    LAP_STATE_EXITED_INCORRECTLY
} LapState;

typedef struct
{
    // Mapa
    char map[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];
    int mapWidth;
    int mapHeight;
    Posicao posJogadorInicial;
    Posicao posInimigoInicial[MAX_ENEMIES];
    int numEnemies;
    float tileSize;
    
    // Jogador
    Vector2 playerPixelPos;
    float playerRotation;
    Vector2 playerVelocity;
    bool playerMovingForward;
    bool playerMovingBackward;
    bool playerTurningLeft;
    bool playerTurningRight;
    bool playerOnFinishLine;
    int vidaJogador;
    int voltasConcluidas;
    Vector2 playerLastPixelPos;
    LapState playerLapState;

    // IA e Ranking do Jogador
    int playerRank; // Rank atual do jogador
    Posicao playerPathForRanking[MAX_PATH_LENGTH];
    int playerPathSizeForRanking;
    int playerCurrentPathIndexForRanking;
    float playerPathRecalculateTimerForRanking;
    EnemyAIState playerVirtualState; // <-- NOVO CAMPO AQUI

    // Inimigos
    Vector2 enemyPixelPos[MAX_ENEMIES];
    float enemyRotation[MAX_ENEMIES];
    Vector2 enemyVelocity[MAX_ENEMIES];
    float enemySpeedMultiplier[MAX_ENEMIES];
    int enemyVoltasConcluidas[MAX_ENEMIES];
    Vector2 enemyLastPixelPos[MAX_ENEMIES];
    int enemyRank[MAX_ENEMIES]; 
    LapState enemyLapState[MAX_ENEMIES];

    // IA dos Inimigos (A*)
    Posicao enemyPath[MAX_ENEMIES][MAX_PATH_LENGTH];
    int enemyPathSize[MAX_ENEMIES];
    int enemyCurrentPathIndex[MAX_ENEMIES];
    float enemyPathRecalculateTimer[MAX_ENEMIES];
    EnemyAIState enemyAIState[MAX_ENEMIES];

    // Lógica da Corrida
    bool finishLineIsVertical;
    int finishLineTileCoord;
    int finishLineStart;
    int finishLineEnd;
    bool correctCrossingIsPositive;

    // Timers e Estado
    float invincibilityTimer;
    float invincibilityDuration;
    bool isInvincible;
    float damageCooldownTimer;
    float damageCooldownDuration;

    // Janela e Debug
    int screenWidth;
    int screenHeight;
    bool debugMode;

    // Dados do Ranking
    RankResult ranking[MAX_PARTICIPANTS];

} GameData;

#endif // GAME_DATA_H