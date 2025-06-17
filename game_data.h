// game_data.h
#ifndef GAME_DATA_H
#define GAME_DATA_H

#include <stdbool.h>
#include "types.h" // Para Posicao, Vector2, e as defines de tamanho do mapa e velocidade

// Definições de velocidade de rotação
#define TURN_SPEED_DEGREES 3.0f  // Velocidade de rotação em graus por frame
#define ACCELERATION_SPEED 0.05f // Aceleração do carro
#define DRAG_FORCE 0.02f         // Força de arrasto/fricção para desacelerar
#define MAX_SPEED 3.0f           // Velocidade máxima do carro

// Estrutura para manter todos os dados do jogo
typedef struct
{
    char map[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];
    int mapWidth;
    int mapHeight;

    Posicao posJogadorInicial;
    Posicao posInimigoInicial;

    Vector2 playerPixelPos;
    float playerRotation;   // <--- NOVO: Ângulo de rotação do jogador em graus
    Vector2 playerVelocity; // <--- NOVO: Vetor de velocidade (x, y) do jogador

    Vector2 enemyPixelPos;
    float enemyRotation;   // <--- NOVO: Ângulo de rotação do inimigo em graus
    Vector2 enemyVelocity; // <--- NOVO: Vetor de velocidade (x, y) do inimigo

    bool playerMovingForward; // <--- NOVAS FLAGS de controle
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