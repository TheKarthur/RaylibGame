#ifndef GAME_DATA_H
#define GAME_DATA_H

#include <stdbool.h>
#include "types.h"

// Define um número máximo de inimigos que seu jogo pode ter
#define MAX_ENEMIES 10

// NOVO: Define os estados possíveis para a IA do inimigo
typedef enum
{
    AI_STATE_GOING_TO_PRE_FINISH, // Fase 1: Indo para o ponto ANTES da chegada
    AI_STATE_GOING_TO_POST_FINISH // Fase 2: Indo para o ponto DEPOIS da chegada
} EnemyAIState;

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

    Vector2 enemyPixelPos[MAX_ENEMIES];
    float enemyRotation[MAX_ENEMIES];
    Vector2 enemyVelocity[MAX_ENEMIES];
    float enemySpeedMultiplier[MAX_ENEMIES];
    int enemyVoltasConcluidas[MAX_ENEMIES];
    Vector2 enemyLastPixelPos[MAX_ENEMIES];
    Posicao posInimigoInicial[MAX_ENEMIES];
    int numEnemies;

    // DADOS PARA A IA A*
    Posicao enemyPath[MAX_ENEMIES][MAX_PATH_LENGTH];
    int enemyPathSize[MAX_ENEMIES];
    int enemyCurrentPathIndex[MAX_ENEMIES];
    float enemyPathRecalculateTimer[MAX_ENEMIES];

    // NOVO: Armazena o estado atual de cada inimigo
    EnemyAIState enemyAIState[MAX_ENEMIES];

    bool playerMovingForward;
    bool playerMovingBackward;
    bool playerTurningLeft;
    bool playerTurningRight;

    bool playerOnFinishLine;

    int vidaJogador;
    int voltasConcluidas;

    // Dados da Linha de Chegada
    bool finishLineIsVertical;      // A linha de chegada é vertical ou horizontal?
    int finishLineTileCoord;        // A coordenada X (se vertical) ou Y (se horizontal) da linha
    int finishLineStart;            // O início da linha (coordenada Y se vertical, X se horizontal)
    int finishLineEnd;              // O fim da linha (coordenada Y se vertical, X se horizontal)
    bool correctCrossingIsPositive; // A direção correta é no sentido positivo (direita/baixo)?

    // Posição anterior do jogador para detectar o cruzamento
    Vector2 playerLastPixelPos;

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