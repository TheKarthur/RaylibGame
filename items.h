// items.h
#ifndef ITEMS_H
#define ITEMS_H

#include "game_data.h"

void InitializeItemBoxes(GameData *data);
void RefreshItems(GameData *data);
void DrawItems(GameData *data, float offsetX, float offsetY);
void FireProjectile(GameData *data, int ownerId);
void DropBomb(GameData *data, int ownerId);
void RespawnItemBox(ItemBox *box, GameData *data); // <-- LINHA ADICIONADA

#endif