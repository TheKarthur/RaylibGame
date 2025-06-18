#ifndef ASTAR_H
#define ASTAR_H

#include "types.h"
#include "game_data.h"
#include <stdbool.h>

bool FindPath(Posicao start, Posicao end, GameData *data, int enemyIndex, Posicao path[], int *pathSize);

#endif // ASTAR_H