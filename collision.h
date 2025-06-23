#ifndef COLLISION_H
#define COLLISION_H

#include "game_data.h"

// Verifica e resolve colisões entre o jogador e os inimigos, e entre os próprios inimigos.
void CheckAndResolveCarCollisions(GameData *data);

#endif // COLLISION_H