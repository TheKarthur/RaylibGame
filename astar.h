#ifndef ASTAR_H
#define ASTAR_H

#include "types.h"
#include "game_data.h"
#include <stdbool.h>

bool FindPath(Position start, Position end, GameData *data, int enemyIndex, Position path[], int *pathSize);

#endif // ASTAR_H