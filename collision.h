#ifndef COLLISION_H
#define COLLISION_H

#include "game_data.h"
#include <stdbool.h>

void ApplyDamage(GameData *data, bool targetIsPlayer, int targetId, int damage);

void CheckCollisionsWithItemBoxes(GameData *data);

void CheckCollisionsWithProjectiles(GameData *data);

void CheckCollisionsWithBombs(GameData *data);

void CheckAndResolveCarCollisions(GameData *data);

// A função CreateSparks é mantida para o efeito visual de colisão
void CreateSparks(GameData *data, Vector2 position);

#endif // COLLISION_H