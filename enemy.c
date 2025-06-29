#include "enemy.h"
#include "game_states.h"
#include "collision.h"
#include "astar.h"
#include "utils.h"
#include <stdio.h>
#include <raymath.h>
#include <math.h>
#include <stdlib.h>
#include <float.h>

static Position FindClosestFinishLineTile(Position startPos, GameData *data)
{
    Position closestTile = {-1, -1};
    float minDistance = FLT_MAX;

    if (data->race.finishLineIsVertical)
    {
        int x = data->race.finishLineTileCoord;
        for (int y = data->race.finishLineStart; y <= data->race.finishLineEnd; y++)
        {
            float distance = Vector2Distance((Vector2){(float)startPos.x, (float)startPos.y}, (Vector2){(float)x, (float)y});
            if (distance < minDistance)
            {
                minDistance = distance;
                closestTile = (Position){x, y};
            }
        }
    }
    else // Horizontal
    {
        int y = data->race.finishLineTileCoord;
        for (int x = data->race.finishLineStart; x <= data->race.finishLineEnd; x++)
        {
            float distance = Vector2Distance((Vector2){(float)startPos.x, (float)startPos.y}, (Vector2){(float)x, (float)y});
            if (distance < minDistance)
            {
                minDistance = distance;
                closestTile = (Position){x, y};
            }
        }
    }
    return closestTile;
}

static float NormalizeAngle(float angle)
{
    angle = fmodf(angle, 360.0f);
    if (angle < 0)
        angle += 360.0f;
    return angle;
}

void RefreshEnemies(GameData *data, float frameTime)
{
    // Dimensões da caixa de colisão física (não rotacionada, como no original)
    float carCollisionWidth = data->map.tileSize * 0.8f;
    float carCollisionHeight = data->map.tileSize * 0.6f;

    for (int i = 0; i < data->map.numEnemies; i++)
    {
        // A lógica de IA para seguir o caminho (pathfinding) não muda.
        // O carro tenta seguir os pontos gerados pelo A*.
        Position currentTile = {(int)((data->enemies[i].pixelPos[i].x + carCollisionWidth / 2) / data->map.tileSize), (int)((data->enemies[i].pixelPos[i].y + carCollisionHeight / 2) / data->map.tileSize)};
        Position closestFinishTile = FindClosestFinishLineTile(currentTile, data);

        Position preFinishTile = {-1, -1};
        Position postFinishTile = {-1, -1};

        if (closestFinishTile.x != -1)
        {
            if (data->race.finishLineIsVertical)
            {
                int direction = data->race.correctCrossingIsPositive ? -1 : 1;
                preFinishTile = (Position){closestFinishTile.x + direction * AI_GATE_DISTANCE, closestFinishTile.y};
                postFinishTile = (Position){closestFinishTile.x - direction * AI_GATE_DISTANCE, closestFinishTile.y};
            }
            else // Horizontal
            {
                int direction = data->race.correctCrossingIsPositive ? -1 : 1;
                preFinishTile = (Position){closestFinishTile.x, closestFinishTile.y + direction * AI_GATE_DISTANCE};
                postFinishTile = (Position){closestFinishTile.x, closestFinishTile.y - direction * AI_GATE_DISTANCE};
            }
        }

        if (data->enemies[i].enemyAIState[i] == AI_STATE_GOING_TO_PRE_FINISH && currentTile.x == preFinishTile.x && currentTile.y == preFinishTile.y)
        {
            data->enemies[i].enemyAIState[i] = AI_STATE_GOING_TO_POST_FINISH;
            data->enemies[i].pathRecalculateTimer[i] = 0;
        }
        else if (data->enemies[i].enemyAIState[i] == AI_STATE_GOING_TO_POST_FINISH)
        {
            bool hasCrossed = false;
            if (data->race.finishLineIsVertical)
            {
                if ((data->race.correctCrossingIsPositive && currentTile.x > data->race.finishLineTileCoord) ||
                    (!data->race.correctCrossingIsPositive && currentTile.x < data->race.finishLineTileCoord))
                {
                    hasCrossed = true;
                }
            }
            else
            {
                if ((data->race.correctCrossingIsPositive && currentTile.y > data->race.finishLineTileCoord) ||
                    (!data->race.correctCrossingIsPositive && currentTile.y < data->race.finishLineTileCoord))
                {
                    hasCrossed = true;
                }
            }
            if (hasCrossed)
            {
                data->enemies[i].enemyAIState[i] = AI_STATE_GOING_TO_PRE_FINISH;
                data->enemies[i].pathRecalculateTimer[i] = 0;
            }
        }

        data->enemies[i].pathRecalculateTimer[i] -= frameTime;
        bool needsNewPath = data->enemies[i].pathRecalculateTimer[i] <= 0 || data->enemies[i].pathSize[i] == 0 || data->enemies[i].currentPathIndex[i] >= data->enemies[i].pathSize[i];

        if (needsNewPath)
        {
            data->enemies[i].pathRecalculateTimer[i] = 0.5f;
            Position startTile = currentTile;
            Position endTile = (data->enemies[i].enemyAIState[i] == AI_STATE_GOING_TO_PRE_FINISH) ? preFinishTile : postFinishTile;

            if (endTile.x != -1 && (startTile.x != endTile.x || startTile.y != endTile.y))
            {
                if (FindPath(startTile, endTile, data, i, data->enemies[i].path[i], &data->enemies[i].pathSize[i]))
                {
                    data->enemies[i].currentPathIndex[i] = 1;
                }
                else
                {
                    data->enemies[i].pathSize[i] = 0;
                }
            }
            else
            {
                data->enemies[i].pathSize[i] = 0;
            }
        }

        Vector2 targetPixelPos = data->enemies[i].pixelPos[i];
        if (data->enemies[i].pathSize[i] > 0 && data->enemies[i].currentPathIndex[i] < data->enemies[i].pathSize[i])
        {
            Position nextWaypoint = data->enemies[i].path[i][data->enemies[i].currentPathIndex[i]];
            targetPixelPos.x = (float)nextWaypoint.x * data->map.tileSize + (data->map.tileSize - carCollisionWidth) / 2.0f;
            targetPixelPos.y = (float)nextWaypoint.y * data->map.tileSize + (data->map.tileSize - carCollisionHeight) / 2.0f;

            if (Vector2Distance(data->enemies[i].pixelPos[i], targetPixelPos) < data->map.tileSize * 0.8f)
            {
                data->enemies[i].currentPathIndex[i]++;
            }
        }

        Vector2 directionToTarget = Vector2Subtract(targetPixelPos, data->enemies[i].pixelPos[i]);
        float enemySpeed = Vector2Length(data->enemies[i].velocity[i]);

        if (Vector2Length(directionToTarget) > data->map.tileSize * 0.1f)
        {
            float targetAngle = NormalizeAngle(atan2f(directionToTarget.y, directionToTarget.x) * RAD2DEG);
            float angleDiff = targetAngle - data->enemies[i].rotation[i];
            if (angleDiff > 180.0f)
                angleDiff -= 360.0f;
            if (angleDiff < -180.0f)
                angleDiff += 360.0f;

            if (enemySpeed) // > MIN_SPEED_TO_TURN) sem regras de velocidade minima oara virada de inimigos
                data->enemies[i].rotation[i] += Clamp(angleDiff, -TURN_SPEED_DEGREES * 2.5f, TURN_SPEED_DEGREES * 2.5f);
            data->enemies[i].rotation[i] = NormalizeAngle(data->enemies[i].rotation[i]);

            float enemyAccel = ACCELERATION_SPEED * data->enemies[i].speedMultiplier[i];
            data->enemies[i].velocity[i].x += cosf(data->enemies[i].rotation[i] * DEG2RAD) * enemyAccel;
            data->enemies[i].velocity[i].y += sinf(data->enemies[i].rotation[i] * DEG2RAD) * enemyAccel;
        }

        data->enemies[i].velocity[i].x *= (1.0f - DRAG_FORCE);
        data->enemies[i].velocity[i].y *= (1.0f - DRAG_FORCE);

        enemySpeed = Vector2Length(data->enemies[i].velocity[i]);
        float maxEnemySpeed = MAX_SPEED * data->enemies[i].speedMultiplier[i];
        if (enemySpeed > maxEnemySpeed)
        {
            data->enemies[i].velocity[i] = Vector2Scale(Vector2Normalize(data->enemies[i].velocity[i]), maxEnemySpeed);
        }

        // --- COLISÃO COM PAREDES RESTAURADA PARA O MÉTODO ORIGINAL (AABB) ---
        data->enemies[i].pixelPos[i].x += data->enemies[i].velocity[i].x;
        if (CheckCollisionWithMapWalls((Rectangle){data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carCollisionWidth, carCollisionHeight}, data))
        {
            data->enemies[i].pixelPos[i].x -= data->enemies[i].velocity[i].x;
            data->enemies[i].velocity[i].x = 0; // Zera a velocidade para "parar" na parede
        }

        data->enemies[i].pixelPos[i].y += data->enemies[i].velocity[i].y;
        if (CheckCollisionWithMapWalls((Rectangle){data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carCollisionWidth, carCollisionHeight}, data))
        {
            data->enemies[i].pixelPos[i].y -= data->enemies[i].velocity[i].y;
            data->enemies[i].velocity[i].y = 0; // Zera a velocidade para "parar" na parede
        }
    }
}

void DrawEnemies(GameData *data, float offsetX, float offsetY)
{
    // Dimensões da bounding box (colisão)
    float carCollisionWidth = data->map.tileSize * 0.8f;
    float carCollisionHeight = data->map.tileSize * 0.6f;

    // Dimensões da textura do carro (para desenho)
    float carDrawWidth = data->map.tileSize * 0.8f;
    float carDrawHeight = carDrawWidth * 1.8f;

    Vector2 enemyOrigin = {carDrawWidth / 2.0f, carDrawHeight / 2.0f};
    Rectangle enemySourceRec = {0, 0, (float)data->enemyCarTexture.width, (float)data->enemyCarTexture.height};

    for (int i = 0; i < data->map.numEnemies; i++)
    {
        // O centro da bounding box do inimigo
        float collisionCenterX = data->enemies[i].pixelPos[i].x + carCollisionWidth / 2.0f;
        float collisionCenterY = data->enemies[i].pixelPos[i].y + carCollisionHeight / 2.0f;

        // O retângulo de destino
        Rectangle destRec = {
            offsetX + collisionCenterX,
            offsetY + collisionCenterY,
            carDrawWidth,
            carDrawHeight};

        // A Raylib posicionará o centro da textura (enemyOrigin) no centro da bounding box (destRec.x, destRec.y)
        DrawTexturePro(data->enemyCarTexture, enemySourceRec, destRec, enemyOrigin, data->enemies[i].rotation[i] + 90.0f, WHITE);

        if (data->enemies[i].hasShield[i])
        {
            DrawCircleLines(
                offsetX + collisionCenterX,
                offsetY + collisionCenterY,
                carDrawWidth * 0.7f,
                Fade(SKYBLUE, 0.7f));
        }

        if (data->settings.debugMode)
        {
            // Desenha a bounding box para debug
            DrawRectangleLines(offsetX + data->enemies[i].pixelPos[i].x, offsetY + data->enemies[i].pixelPos[i].y, carCollisionWidth, carCollisionHeight, Fade(GREEN, 0.7f));
        }

        if (data->enemies[i].rank[i] > 0)
        {
            char rankText[8];
            sprintf(rankText, "%d%s", data->enemies[i].rank[i], GetOrdinalSuffix(data->enemies[i].rank[i]));
            int fontSize = 14;
            int textWidth = MeasureText(rankText, fontSize);
            float textX = offsetX + data->enemies[i].pixelPos[i].x + (carCollisionWidth / 2) - (textWidth / 2);
            float textY = offsetY + data->enemies[i].pixelPos[i].y - 20;
            DrawText(rankText, textX + 1, textY + 1, fontSize, BLACK);
            DrawText(rankText, textX, textY, fontSize, LIGHTGRAY);
        }
    }
}
