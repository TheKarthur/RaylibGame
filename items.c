// items.c
#include "items.h"
#include "game_states.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h> // <-- CORREÇÃO: Biblioteca de matemática incluída

#define ITEM_BOX_RESPAWN_TIME 5.0f
#define BOMB_LIFETIME 10.0f
#define PROJECTILE_SPEED 400.0f

// --- FUNÇÕES AUXILIARES ---

static Position FindRandomFreeTile(GameData *data)
{
    Position pos;
    int attempts = 0;
    do
    {
        pos.x = rand() % data->map.mapWidth;
        pos.y = rand() % data->map.mapHeight;
        attempts++;
        if (attempts > data->map.mapWidth * data->map.mapHeight)
        {
            return (Position){-1, -1};
        }
    } while (data->map.map[pos.y][pos.x] == 'p');
    return pos;
}

// CORREÇÃO: Removido o 'static' para que a função seja visível externamente
void RespawnItemBox(ItemBox *box, GameData *data)
{
    box->active = false;
    box->respawnTimer = ITEM_BOX_RESPAWN_TIME;
}

// --- FUNÇÕES PRINCIPAIS DO MÓDULO ---

void InitializeItemBoxes(GameData *data)
{
    printf("Inicializando %d caixas de item.\n", MAX_ITEM_BOXES);
    for (int i = 0; i < MAX_ITEM_BOXES; i++)
    {
        Position tilePos = FindRandomFreeTile(data);
        if (tilePos.x != -1)
        {
            data->itemBoxes[i].pos.x = (float)tilePos.x * data->map.tileSize + (data->map.tileSize / 4.0f);
            data->itemBoxes[i].pos.y = (float)tilePos.y * data->map.tileSize + (data->map.tileSize / 4.0f);
            data->itemBoxes[i].active = true;
            data->itemBoxes[i].respawnTimer = 0.0f;
        }
        else
        {
            data->itemBoxes[i].active = false;
        }
    }
}

void RefreshItems(GameData *data)
{
    float frameTime = GetFrameTime();
    float mapTotalWidthPx = (float)data->map.mapWidth * data->map.tileSize;
    float mapTotalHeightPx = (float)data->map.mapHeight * data->map.tileSize;

    for (int i = 0; i < MAX_ITEM_BOXES; i++)
    {
        if (!data->itemBoxes[i].active)
        {
            data->itemBoxes[i].respawnTimer -= frameTime;
            if (data->itemBoxes[i].respawnTimer <= 0)
            {
                Position tilePos = FindRandomFreeTile(data);
                if (tilePos.x != -1)
                {
                    data->itemBoxes[i].pos.x = (float)tilePos.x * data->map.tileSize + (data->map.tileSize / 4.0f);
                    data->itemBoxes[i].pos.y = (float)tilePos.y * data->map.tileSize + (data->map.tileSize / 4.0f);
                    data->itemBoxes[i].active = true;
                }
            }
        }
    }

    for (int i = 0; i < MAX_PROJECTILES; i++)
    {
        if (data->projectiles[i].active)
        {
            data->projectiles[i].pos.x += data->projectiles[i].velocity.x * frameTime;
            data->projectiles[i].pos.y += data->projectiles[i].velocity.y * frameTime;

            if (data->projectiles[i].pos.x < 0 || data->projectiles[i].pos.x > mapTotalWidthPx ||
                data->projectiles[i].pos.y < 0 || data->projectiles[i].pos.y > mapTotalHeightPx)
            {
                data->projectiles[i].active = false;
            }
        }
    }

    for (int i = 0; i < MAX_BOMBS; i++)
    {
        if (data->bombs[i].active)
        {
            data->bombs[i].lifetime -= frameTime;
            if (data->bombs[i].lifetime <= 0)
            {
                data->bombs[i].active = false;
            }
        }
    }
}

void DrawItems(GameData *data, float offsetX, float offsetY)
{
    for (int i = 0; i < MAX_ITEM_BOXES; i++)
    {
        if (data->itemBoxes[i].active)
        {
            Rectangle boxRec = {
                offsetX + data->itemBoxes[i].pos.x,
                offsetY + data->itemBoxes[i].pos.y,
                data->map.tileSize,
                data->map.tileSize};
            Rectangle sourceRec = {0, 0, (float)data->itemBoxTexture.width, (float)data->itemBoxTexture.height};
            DrawTexturePro(data->itemBoxTexture, sourceRec, boxRec, (Vector2){0, 0}, 0.0f, WHITE);
        }
    }

    for (int i = 0; i < MAX_PROJECTILES; i++)
    {
        if (data->projectiles[i].active)
        {
            DrawCircle(offsetX + data->projectiles[i].pos.x, offsetY + data->projectiles[i].pos.y, 5.0f, YELLOW);
        }
    }

    for (int i = 0; i < MAX_BOMBS; i++)
    {
        if (data->bombs[i].active)
        {
            DrawCircle(offsetX + data->bombs[i].pos.x, offsetY + data->bombs[i].pos.y, 8.0f, DARKGRAY);
            DrawCircle(offsetX + data->bombs[i].pos.x, offsetY + data->bombs[i].pos.y, 3.0f, RED);
        }
    }
}

void FireProjectile(GameData *data, int ownerId)
{
    for (int i = 0; i < MAX_PROJECTILES; i++)
    {
        if (!data->projectiles[i].active)
        {
            Projectile *p = &data->projectiles[i];
            p->active = true;
            p->ownerId = ownerId;

            float rotationRad;
            if (ownerId == -1)
            {
                p->pos = data->player.pixelPos;
                rotationRad = data->player.rotation * DEG2RAD;
            }
            else
            {
                p->pos = data->enemies[ownerId].pixelPos[ownerId];
                rotationRad = data->enemies[ownerId].rotation[ownerId] * DEG2RAD;
            }

            p->velocity.x = cosf(rotationRad) * PROJECTILE_SPEED;
            p->velocity.y = sinf(rotationRad) * PROJECTILE_SPEED;

            break;
        }
    }
}

void DropBomb(GameData *data, int ownerId)
{
    for (int i = 0; i < MAX_BOMBS; i++)
    {
        if (!data->bombs[i].active)
        {
            Bomb *b = &data->bombs[i];
            b->active = true;
            b->ownerId = ownerId;
            b->lifetime = BOMB_LIFETIME;

            if (ownerId == -1)
            {
                b->pos = data->player.pixelPos;
            }
            else
            {
                b->pos = data->enemies[ownerId].pixelPos[ownerId];
            }
            break;
        }
    }
}