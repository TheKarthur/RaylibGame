#include "collision.h"
#include "game_states.h"
#include "items.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <raymath.h>

void CreateSparks(GameData *data, Vector2 position)
{
    int sparksToCreate = 5 + rand() % 5;
    for (int i = 0; i < sparksToCreate; i++)
    {
        for (int p = 0; p < MAX_PARTICLES; p++)
        {
            if (!data->particles[p].active)
            {
                data->particles[p].active = true;
                data->particles[p].pos = position;
                data->particles[p].lifetime = 0.2f + ((float)rand() / (float)RAND_MAX) * 0.3f;
                data->particles[p].color = (rand() % 2 == 0) ? ORANGE : YELLOW;

                float angle = (float)rand() / (float)RAND_MAX * 360.0f;
                float speed = 50.0f + (float)rand() / (float)RAND_MAX * 50.0f;
                data->particles[p].velocity.x = cosf(angle * DEG2RAD) * speed;
                data->particles[p].velocity.y = sinf(angle * DEG2RAD) * speed;
                break;
            }
        }
    }
}

void ApplyDamage(GameData *data, bool targetIsPlayer, int targetId, int damage)
{
    if (targetIsPlayer)
    {
        Player *p = &data->player;
        if (p->hasShield)
        {
            p->hasShield = false;
            return;
        }
        p->health -= damage;
        p->velocity = (Vector2){0, 0};
        if (p->health < 0)
            p->health = 0;
    }
    else // Alvo é um inimigo
    {
        if (targetId >= 0 && targetId < data->map.numEnemies)
        {
            Enemy *e = &data->enemies[targetId];

            // Só processa dano se o inimigo estiver ativo
            if (!e->active[targetId])
                return;

            if (e->hasShield[targetId])
            {
                e->hasShield[targetId] = false;
                return;
            }
            e->health[targetId] -= damage;
            e->velocity[targetId] = (Vector2){0, 0};
            if (e->health[targetId] < 0)
                e->health[targetId] = 0;

            // --- LÓGICA DE ELIMINAÇÃO E EFEITO VISUAL ---
            if (e->health[targetId] <= 0)
            {
                e->active[targetId] = false; // Desativa o inimigo

                // Cria uma explosão de faíscas maior
                for (int k = 0; k < 40; k++)
                {
                    CreateSparks(data, e->pixelPos[targetId]);
                }
            }
        }
    }
}

void CheckCollisionsWithItemBoxes(GameData *data)
{
    float carWidth = data->map.tileSize * 0.8f;
    float carHeight = data->map.tileSize * 0.6f;

    Rectangle playerRect = {data->player.pixelPos.x, data->player.pixelPos.y, carWidth, carHeight};
    for (int i = 0; i < MAX_ITEM_BOXES; i++)
    {
        if (data->itemBoxes[i].active)
        {
            Rectangle boxRec = {data->itemBoxes[i].pos.x, data->itemBoxes[i].pos.y, data->map.tileSize / 2.0f, data->map.tileSize / 2.0f};
            if (CheckCollisionRecs(playerRect, boxRec))
            {
                ItemType receivedItem = (ItemType)(rand() % 3 + 1);
                switch (receivedItem)
                {
                case ITEM_GUN:
                    data->player.currentItem = ITEM_GUN;
                    break;
                case ITEM_SHIELD:
                    data->player.hasShield = true;
                    break;
                case ITEM_BOMB:
                    // Efeito visual para a explosão da bomba na coleta
                    for (int k = 0; k < 20; k++)
                    {
                        CreateSparks(data, data->itemBoxes[i].pos);
                    }
                    ApplyDamage(data, true, -1, 50);
                    break;
                default:
                    break;
                }
                RespawnItemBox(&data->itemBoxes[i], data);
            }
        }
    }

    for (int i = 0; i < data->map.numEnemies; i++)
    {
        Rectangle enemyRect = {data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carWidth, carHeight};
        for (int j = 0; j < MAX_ITEM_BOXES; j++)
        {
            if (data->itemBoxes[j].active)
            {
                Rectangle boxRec = {data->itemBoxes[j].pos.x, data->itemBoxes[j].pos.y, data->map.tileSize / 2.0f, data->map.tileSize / 2.0f};
                if (CheckCollisionRecs(enemyRect, boxRec))
                {
                    ItemType receivedItem = (ItemType)(rand() % 3 + 1);
                    switch (receivedItem)
                    {
                    case ITEM_GUN:
                        data->enemies[i].currentItem[i] = ITEM_GUN;
                        break;
                    case ITEM_SHIELD:
                        data->enemies[i].hasShield[i] = true;
                        break;
                    case ITEM_BOMB:
                        // Efeito visual para a explosão da bomba na coleta do inimigo
                        for (int k = 0; k < 20; k++)
                        {
                            CreateSparks(data, data->itemBoxes[j].pos);
                        }
                        ApplyDamage(data, false, i, 50);
                        break;
                    default:
                        break;
                    }
                    RespawnItemBox(&data->itemBoxes[j], data);
                }
            }
        }
    }
}

void CheckCollisionsWithProjectiles(GameData *data)
{
    float carWidth = data->map.tileSize * 0.8f;
    float carHeight = data->map.tileSize * 0.6f;

    for (int i = 0; i < MAX_PROJECTILES; i++)
    {
        if (data->projectiles[i].active)
        {
            Projectile *p = &data->projectiles[i];

            if (p->ownerId != -1)
            {
                Rectangle playerRect = {data->player.pixelPos.x, data->player.pixelPos.y, carWidth, carHeight};
                if (CheckCollisionPointRec(p->pos, playerRect))
                {
                    ApplyDamage(data, true, -1, 50);
                    p->active = false;
                    continue;
                }
            }

            for (int j = 0; j < data->map.numEnemies; j++)
            {
                if (p->ownerId != j)
                {
                    Rectangle enemyRect = {data->enemies[j].pixelPos[j].x, data->enemies[j].pixelPos[j].y, carWidth, carHeight};
                    if (CheckCollisionPointRec(p->pos, enemyRect))
                    {
                        ApplyDamage(data, false, j, 50);
                        p->active = false;
                        break;
                    }
                }
            }
        }
    }
}

void CheckCollisionsWithBombs(GameData *data)
{
    float carWidth = data->map.tileSize * 0.8f;
    float carHeight = data->map.tileSize * 0.6f;

    for (int i = 0; i < MAX_BOMBS; i++)
    {
        if (data->bombs[i].active)
        {
            Bomb *b = &data->bombs[i];

            Rectangle playerRect = {data->player.pixelPos.x, data->player.pixelPos.y, carWidth, carHeight};
            if (CheckCollisionPointRec(b->pos, playerRect))
            {
                ApplyDamage(data, true, -1, 50);
                b->active = false;
                continue;
            }

            for (int j = 0; j < data->map.numEnemies; j++)
            {
                Rectangle enemyRect = {data->enemies[j].pixelPos[j].x, data->enemies[j].pixelPos[j].y, carWidth, carHeight};
                if (CheckCollisionPointRec(b->pos, enemyRect))
                {
                    ApplyDamage(data, false, j, 50);
                    b->active = false;
                    break;
                }
            }
        }
    }
}

void CheckAndResolveCarCollisions(GameData *data)
{
    float carCollisionWidth = data->map.tileSize * 0.8f;
    float carCollisionHeight = data->map.tileSize * 0.6f;

    // --- Colisão Jogador vs Inimigos ---
    for (int i = 0; i < data->map.numEnemies; i++)
    {
        Rectangle playerRect = {data->player.pixelPos.x, data->player.pixelPos.y, carCollisionWidth, carCollisionHeight};
        Rectangle enemyRect = {data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carCollisionWidth, carCollisionHeight};

        if (CheckCollisionRecs(playerRect, enemyRect))
        {
            Vector2 originalPlayerPos = data->player.pixelPos;
            Vector2 originalEnemyPos = data->enemies[i].pixelPos[i];
            Rectangle overlap = GetCollisionRec(playerRect, enemyRect);
            Vector2 collisionPoint = {overlap.x + overlap.width / 2, overlap.y + overlap.height / 2};
            CreateSparks(data, collisionPoint);

            float pushX = (overlap.width < overlap.height) ? (playerRect.x < enemyRect.x ? -overlap.width : overlap.width) : 0;
            float pushY = (overlap.height <= overlap.width) ? (playerRect.y < enemyRect.y ? -overlap.height : overlap.height) : 0;

            data->player.pixelPos.x += pushX / 2.0f;
            data->player.pixelPos.y += pushY / 2.0f;
            data->enemies[i].pixelPos[i].x -= pushX / 2.0f;
            data->enemies[i].pixelPos[i].y -= pushY / 2.0f;

            if (CheckCollisionWithMapWalls((Rectangle){data->player.pixelPos.x, data->player.pixelPos.y, carCollisionWidth, carCollisionHeight}, data))
                data->player.pixelPos = originalPlayerPos;
            if (CheckCollisionWithMapWalls((Rectangle){data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carCollisionWidth, carCollisionHeight}, data))
                data->enemies[i].pixelPos[i] = originalEnemyPos;
        }
    }

    // --- Colisão Inimigo vs Inimigo ---
    for (int i = 0; i < data->map.numEnemies - 1; i++)
    {
        for (int j = i + 1; j < data->map.numEnemies; j++)
        {
            Rectangle r1 = {data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carCollisionWidth, carCollisionHeight};
            Rectangle r2 = {data->enemies[j].pixelPos[j].x, data->enemies[j].pixelPos[j].y, carCollisionWidth, carCollisionHeight};

            if (CheckCollisionRecs(r1, r2))
            {
                Vector2 originalPosI = data->enemies[i].pixelPos[i];
                Vector2 originalPosJ = data->enemies[j].pixelPos[j];
                Rectangle overlap = GetCollisionRec(r1, r2);
                Vector2 collisionPoint = {overlap.x + overlap.width / 2, overlap.y + overlap.height / 2};
                CreateSparks(data, collisionPoint);

                float pushX = (overlap.width < overlap.height) ? (r1.x < r2.x ? -overlap.width : overlap.width) : 0;
                float pushY = (overlap.height <= overlap.width) ? (r1.y < r2.y ? -overlap.height : overlap.height) : 0;

                data->enemies[i].pixelPos[i].x += pushX / 2.0f;
                data->enemies[i].pixelPos[i].y += pushY / 2.0f;
                data->enemies[j].pixelPos[j].x -= pushX / 2.0f;
                data->enemies[j].pixelPos[j].y -= pushY / 2.0f;

                if (CheckCollisionWithMapWalls((Rectangle){data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carCollisionWidth, carCollisionHeight}, data))
                    data->enemies[i].pixelPos[i] = originalPosI;
                if (CheckCollisionWithMapWalls((Rectangle){data->enemies[j].pixelPos[j].x, data->enemies[j].pixelPos[j].y, carCollisionWidth, carCollisionHeight}, data))
                    data->enemies[j].pixelPos[j] = originalPosJ;
            }
        }
    }
}