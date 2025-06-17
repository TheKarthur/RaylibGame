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

#define PLAYER_SPEED 2.0f // Velocidade do jogador em pixels por frame
#define ENEMY_SPEED 1.0f  // Velocidade do inimigo em pixels por frame (pode ser ajustado)

// Definições de velocidade de rotação e aceleração
#define TURN_SPEED_DEGREES 3.0f  // Velocidade de rotação em graus por frame
#define ACCELERATION_SPEED 0.05f // Aceleração do carro
#define DRAG_FORCE 0.02f         // Força de arrasto/fricção para desacelerar
#define MAX_SPEED 3.0f           // Velocidade máxima do carro

#endif // TYPES_H