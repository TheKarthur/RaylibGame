#include "map_renderer.h"
#include <stdio.h>
#include <raylib.h>

void RenderTileWithTexture(char tileChar, Rectangle destRect, GameData *data)
{
    Texture2D currentTexture;
    bool textureAvailable = false;
    Color fallbackColor = LIGHTGRAY; 

    if (tileChar == 'p') // parede/grama
    {
        currentTexture = data->wallTexture;
        fallbackColor = BROWN;
        if (currentTexture.id != 0) textureAvailable = true;
    }
    else if (tileChar == 'L') 
    {
        currentTexture = data->finishLineTexture;
        fallbackColor = RAYWHITE;
        if (currentTexture.id != 0) textureAvailable = true;
    }
    else
    {
        currentTexture = data->trackTexture;
        fallbackColor = LIGHTGRAY;
        if (currentTexture.id != 0) textureAvailable = true;
    }
    
    if (textureAvailable)
    {
        Rectangle sourceRect = {0, 0, (float)currentTexture.width, (float)currentTexture.height};
        DrawTexturePro(currentTexture, sourceRect, destRect, (Vector2){0, 0}, 0.0f, WHITE);
    }
    else
    {
  
        DrawRectangleRec(destRect, fallbackColor);
    }
}

void DrawMap(GameData *data, float offsetX, float offsetY)
{
    for (int y = 0; y < data->map.mapHeight; y++)
    {
        for (int x = 0; x < data->map.mapWidth; x++)
        {
            Rectangle destRect = {
                offsetX + (float)x * data->map.tileSize, 
                offsetY + (float)y * data->map.tileSize, 
                data->map.tileSize * 2.0f, 
                data->map.tileSize * 2.0f
            };
            
            char tileChar = data->map.map[y][x];
            RenderTileWithTexture(tileChar, destRect, data);
        }
    }
}


