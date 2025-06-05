// types.h
#ifndef TYPES_H
#define TYPES_H

// Definição da struct Posicao
typedef struct {
    int x;
    int y;
} Posicao;

// Constantes globais (geralmente defines para tamanhos fixos)
#define MAX_MAP_WIDTH 100
#define MAX_MAP_HEIGHT 100
#define TILE_SIZE 32 // Tamanho em pixels de cada tile

#endif // TYPES_H