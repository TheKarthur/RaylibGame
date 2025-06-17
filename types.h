// types.h
#ifndef TYPES_H
#define TYPES_H

#include <raylib.h> // Para Vector2

// Definição da struct Posicao (para coordenadas de tile, inteiras)
typedef struct
{
    int x;
    int y;
} Posicao;

// Constantes globais que definem características do jogo (tamanho de mapa, velocidade)
#define MAX_MAP_WIDTH 80
#define MAX_MAP_HEIGHT 20
#define TILE_SIZE 20 // Tamanho em pixels de cada tile

#define ENEMY_SPEED_MULTIPLIER 1.0f // Multiplicador para a velocidade do inimigo

// Definições de velocidade de rotação e aceleração
#define TURN_SPEED_DEGREES 3.0f  // Velocidade de rotação em graus por frame
#define ACCELERATION_SPEED 0.05f // Aceleração do carro
#define DRAG_FORCE 0.02f         // Força de arrasto/fricção para desacelerar
#define MAX_SPEED 3.0f           // Velocidade máxima do carro
#define MAX_REVERSE_SPEED 1.5f   // Velocidade máxima de ré

#define MIN_SPEED_TO_TURN 0.2f
#define LATERAL_GRIP_FACTOR 0.1f
#define MAX_PATH_LENGTH 500
#define AI_GATE_DISTANCE 5

#endif // TYPES_H