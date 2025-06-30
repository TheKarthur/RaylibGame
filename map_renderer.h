#ifndef MAP_RENDERER_H
#define MAP_RENDERER_H

#include "game_data.h"

void DrawMap(GameData *data, float offsetX, float offsetY);

void RenderTileWithTexture(char tileChar, Rectangle destRect, GameData *data);

#endif // MAP_RENDERER_H
