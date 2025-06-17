#ifndef ASTAR_H
#define ASTAR_H

#include "types.h"
#include "game_data.h" // Necessário para A* acessar os dados do jogo
#include <stdbool.h>

// A função principal que você chamará.
// Encontra um caminho do 'start' ao 'end' e o preenche no array 'path'.
// Retorna 'true' se um caminho for encontrado, 'false' caso contrário.
bool FindPath(Posicao start, Posicao end, GameData *data, int enemyIndex, Posicao path[], int *pathSize);

#endif // ASTAR_H