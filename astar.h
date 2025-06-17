#ifndef ASTAR_H
#define ASTAR_H

#include "types.h"
#include <stdbool.h>

// A função principal que você chamará.
// Encontra um caminho do 'start' ao 'end' e o preenche no array 'path'.
// Retorna 'true' se um caminho for encontrado, 'false' caso contrário.
bool FindPath(Posicao start, Posicao end,
              const char map[MAX_MAP_HEIGHT][MAX_MAP_WIDTH], int mapWidth, int mapHeight,
              Posicao path[], int *pathSize);

#endif // ASTAR_H