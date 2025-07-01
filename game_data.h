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
    Vector2 pos;
    bool active;
    float respawnTimer;
} ItemBox;

typedef struct
{
    Vector2 pos;
    Vector2 velocity;
    bool active;
    int ownerId; // -1 para jogador, >= 0 para inimigo
} Projectile;

typedef struct
{
    Vector2 pos;
    bool active;
    float lifetime; // Quanto tempo a bomba fica na pista
    int ownerId;
} Bomb;

typedef struct
{
    int id;
    bool isPlayer;
    int rank;
} RankResult;

typedef enum
{
    LAP_STATE_AWAY,
    LAP_STATE_ENTERED_CORRECTLY,
    LAP_STATE_EXITED_CORRECTLY,
    LAP_STATE_ENTERED_INCORRECTLY,
    LAP_STATE_EXITED_INCORRECTLY
} LapState;

typedef enum
{
    ITEM_NONE,
    ITEM_GUN,
    ITEM_SHIELD,
    ITEM_BOMB
} ItemType;

typedef struct
{
    char map[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];
    int mapWidth;
    int mapHeight;
    Position startPlayerPosition;
    Position startEnemyPosition[MAX_ENEMIES];
    int numEnemies;
    float tileSize;
} MapData;

typedef struct
{
    Vector2 pixelPos;
    float rotation;
    Vector2 velocity;
    bool movingForward;
    bool movingBackward;
    bool turningLeft;
    bool turningRight;
    bool onFinishLine;
    Vector2 lastPixelPos;
    LapState lapState;
    int rank;
    Position pathForRanking[MAX_PATH_LENGTH];
    int pathSizeForRanking;
    int currentPathIndexForRanking;
    float pathRecalculateTimerForRanking;
    EnemyAIState virtualState;

    int health;
    int lapsCompleted;
    ItemType currentItem;
    bool hasShield;
} Player;

typedef struct
{
    Vector2 pixelPos[MAX_ENEMIES];
    float rotation[MAX_ENEMIES];
    Vector2 velocity[MAX_ENEMIES];
    float speedMultiplier[MAX_ENEMIES];
    int enemyLapsCompleted[MAX_ENEMIES];
    Vector2 lastPixelPos[MAX_ENEMIES];
    int rank[MAX_ENEMIES];
    LapState lapState[MAX_ENEMIES];
    Position path[MAX_ENEMIES][MAX_PATH_LENGTH];
    int pathSize[MAX_ENEMIES];
    int currentPathIndex[MAX_ENEMIES];
    float pathRecalculateTimer[MAX_ENEMIES];
    EnemyAIState enemyAIState[MAX_ENEMIES];

    int health[MAX_ENEMIES];
    ItemType currentItem[MAX_ENEMIES];
    bool hasShield[MAX_ENEMIES];

    bool active[MAX_ENEMIES];
    Rectangle carSprite[MAX_ENEMIES];
} Enemy;

typedef struct
{
    Vector2 pos;
    Vector2 velocity;
    float lifetime;
    bool active;
    Color color;
} Particle;

typedef struct
{
    // Lógica da Corrida
    bool finishLineIsVertical;
    int finishLineTileCoord;
    int finishLineStart;
    int finishLineEnd;
    bool correctCrossingIsPositive;
    RankResult ranking[MAX_PARTICIPANTS];
} RaceData;

typedef struct
{
    // Timers e Estado
    float invincibilityTimer;
    float invincibilityDuration;
    bool isInvincible;
    float damageCooldownTimer;
    float damageCooldownDuration;
} GameTimers;

typedef struct
{
    // Janela e Debug
    int screenWidth;
    int screenHeight;
    bool debugMode;
} GameSettings;

typedef struct
{
    MapData map;
    Player player;
    Enemy enemies[MAX_ENEMIES];
    RaceData race;
    GameTimers timers;
    GameSettings settings;
    ItemBox itemBoxes[MAX_ITEM_BOXES];
    Projectile projectiles[MAX_PROJECTILES];
    Bomb bombs[MAX_BOMBS];
    Particle particles[MAX_PARTICLES];
    Texture2D playerCarTexture;
    Texture2D enemyCarTexture;
    Texture2D trackTexture;
    Texture2D wallTexture;
    Texture2D finishLineTexture;
    Texture2D itemBoxTexture;
    char winnerText[50];
    int availableMaps;
    int selectedMapIndex;
    int saveLoadSlotIndex;
    float countdownTimer;  
    bool isCountingDown;  
    char countdownMessage[20];
} GameData;

#endif // GAME_DATA_H