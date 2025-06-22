#include "enemy.h"
#include "game_states.h"
#include "astar.h"
#include "utils.h"
#include <stdio.h>
#include <raymath.h>
#include <math.h>
#include <stdlib.h>
#include <float.h>

// A função Heuristic foi removida daqui, pois não era utilizada neste arquivo.

static Posicao FindClosestFinishLineTile(Posicao startPos, GameData *data)
{
    Posicao closestTile = {-1, -1};
    float minDistance = FLT_MAX;

    if (data->finishLineIsVertical)
    {
        int x = data->finishLineTileCoord;
        for (int y = data->finishLineStart; y <= data->finishLineEnd; y++)
        {
            float distance = Vector2Distance((Vector2){(float)startPos.x, (float)startPos.y}, (Vector2){(float)x, (float)y});
            if (distance < minDistance)
            {
                minDistance = distance;
                closestTile = (Posicao){x, y};
            }
        }
    }
    else // Horizontal
    {
        int y = data->finishLineTileCoord;
        for (int x = data->finishLineStart; x <= data->finishLineEnd; x++)
        {
            float distance = Vector2Distance((Vector2){(float)startPos.x, (float)startPos.y}, (Vector2){(float)x, (float)y});
            if (distance < minDistance)
            {
                minDistance = distance;
                closestTile = (Posicao){x, y};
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

// A função Clamp foi removida daqui para evitar conflito com a de raymath.h

void AtualizarInimigos(GameData *data, float frameTime)
{
    float carWidth = data->tileSize * 0.8f;
    float carHeight = data->tileSize * 0.6f;

    for (int i = 0; i < data->numEnemies; i++)
    {
        Posicao currentTile = {(int)((data->enemyPixelPos[i].x + carWidth / 2) / data->tileSize), (int)((data->enemyPixelPos[i].y + carHeight / 2) / data->tileSize)};
        Posicao closestFinishTile = FindClosestFinishLineTile(currentTile, data);

        Posicao preFinishTile = {-1, -1};
        Posicao postFinishTile = {-1, -1};

        if (closestFinishTile.x != -1)
        {
            if (data->finishLineIsVertical)
            {
                int direction = data->correctCrossingIsPositive ? -1 : 1;
                preFinishTile = (Posicao){closestFinishTile.x + direction * AI_GATE_DISTANCE, closestFinishTile.y};
                while ((preFinishTile.x < 0 || preFinishTile.x >= data->mapWidth || data->map[preFinishTile.y][preFinishTile.x] == 'p') && (preFinishTile.x != closestFinishTile.x))
                {
                    preFinishTile.x -= direction;
                }
                postFinishTile = (Posicao){closestFinishTile.x - direction * AI_GATE_DISTANCE, closestFinishTile.y};
                while ((postFinishTile.x < 0 || postFinishTile.x >= data->mapWidth || data->map[postFinishTile.y][postFinishTile.x] == 'p') && (postFinishTile.x != closestFinishTile.x))
                {
                    postFinishTile.x += direction;
                }
            }
            else // Horizontal
            {
                int direction = data->correctCrossingIsPositive ? -1 : 1;
                preFinishTile = (Posicao){closestFinishTile.x, closestFinishTile.y + direction * AI_GATE_DISTANCE};
                while ((preFinishTile.y < 0 || preFinishTile.y >= data->mapHeight || data->map[preFinishTile.y][preFinishTile.x] == 'p') && (preFinishTile.y != closestFinishTile.y))
                {
                    preFinishTile.y -= direction;
                }
                postFinishTile = (Posicao){closestFinishTile.x, closestFinishTile.y - direction * AI_GATE_DISTANCE};
                while ((postFinishTile.y < 0 || postFinishTile.y >= data->mapHeight || data->map[postFinishTile.y][postFinishTile.x] == 'p') && (postFinishTile.y != closestFinishTile.y))
                {
                    postFinishTile.y += direction;
                }
            }
        }

        if (data->enemyAIState[i] == AI_STATE_GOING_TO_PRE_FINISH && currentTile.x == preFinishTile.x && currentTile.y == preFinishTile.y)
        {
            data->enemyAIState[i] = AI_STATE_GOING_TO_POST_FINISH;
            data->enemyPathRecalculateTimer[i] = 0;
        }
        else if (data->enemyAIState[i] == AI_STATE_GOING_TO_POST_FINISH)
        {
            bool hasCrossed = false;
            if (data->finishLineIsVertical)
            {
                if ((data->correctCrossingIsPositive && currentTile.x > data->finishLineTileCoord) ||
                    (!data->correctCrossingIsPositive && currentTile.x < data->finishLineTileCoord))
                {
                    hasCrossed = true;
                }
            }
            else
            {
                if ((data->correctCrossingIsPositive && currentTile.y > data->finishLineTileCoord) ||
                    (!data->correctCrossingIsPositive && currentTile.y < data->finishLineTileCoord))
                {
                    hasCrossed = true;
                }
            }
            if (hasCrossed)
            {
                data->enemyAIState[i] = AI_STATE_GOING_TO_PRE_FINISH;
                data->enemyPathRecalculateTimer[i] = 0;
            }
        }

        data->enemyPathRecalculateTimer[i] -= frameTime;
        bool needsNewPath = data->enemyPathRecalculateTimer[i] <= 0 || data->enemyPathSize[i] == 0 || data->enemyCurrentPathIndex[i] >= data->enemyPathSize[i];

        if (needsNewPath)
        {
            data->enemyPathRecalculateTimer[i] = 0.5f;
            Posicao startTile = currentTile;
            Posicao endTile = (data->enemyAIState[i] == AI_STATE_GOING_TO_PRE_FINISH) ? preFinishTile : postFinishTile;

            if (endTile.x != -1 && (startTile.x != endTile.x || startTile.y != endTile.y))
            {
                if (FindPath(startTile, endTile, data, i, data->enemyPath[i], &data->enemyPathSize[i]))
                {
                    data->enemyCurrentPathIndex[i] = 1;
                }
                else
                {
                    data->enemyPathSize[i] = 0;
                }
            }
            else
            {
                data->enemyPathSize[i] = 0;
            }
        }

        Vector2 targetPixelPos = data->enemyPixelPos[i];
        if (data->enemyPathSize[i] > 0 && data->enemyCurrentPathIndex[i] < data->enemyPathSize[i])
        {
            Posicao nextWaypoint = data->enemyPath[i][data->enemyCurrentPathIndex[i]];
            targetPixelPos.x = (float)nextWaypoint.x * data->tileSize + (data->tileSize - carWidth) / 2.0f;
            targetPixelPos.y = (float)nextWaypoint.y * data->tileSize + (data->tileSize - carHeight) / 2.0f;

            float distToWaypoint = Vector2Distance(data->enemyPixelPos[i], targetPixelPos);
            if (distToWaypoint < data->tileSize * 0.8f)
            {
                data->enemyCurrentPathIndex[i]++;
            }
        }

        Vector2 directionToTarget = Vector2Subtract(targetPixelPos, data->enemyPixelPos[i]);
        float distance = Vector2Length(directionToTarget);
        float enemySpeed = Vector2Length(data->enemyVelocity[i]);

        if (distance > data->tileSize * 0.1f)
        {
            float targetAngle = NormalizeAngle(atan2f(directionToTarget.y, directionToTarget.x) * RAD2DEG);
            float angleDiff = targetAngle - data->enemyRotation[i];
            if (angleDiff > 180.0f)
                angleDiff -= 360.0f;
            if (angleDiff < -180.0f)
                angleDiff += 360.0f;

            if (enemySpeed > MIN_SPEED_TO_TURN)
                data->enemyRotation[i] += Clamp(angleDiff, -TURN_SPEED_DEGREES * 2.5f, TURN_SPEED_DEGREES * 2.5f);
            data->enemyRotation[i] = NormalizeAngle(data->enemyRotation[i]);

            float enemyAccel = ACCELERATION_SPEED * data->enemySpeedMultiplier[i];
            data->enemyVelocity[i].x += cosf(data->enemyRotation[i] * DEG2RAD) * enemyAccel;
            data->enemyVelocity[i].y += sinf(data->enemyRotation[i] * DEG2RAD) * enemyAccel;
        }

        data->enemyVelocity[i].x *= (1.0f - DRAG_FORCE);
        data->enemyVelocity[i].y *= (1.0f - DRAG_FORCE);

        enemySpeed = Vector2Length(data->enemyVelocity[i]);
        float maxEnemySpeed = MAX_SPEED * data->enemySpeedMultiplier[i];
        if (enemySpeed > maxEnemySpeed)
        {
            data->enemyVelocity[i] = Vector2Scale(Vector2Normalize(data->enemyVelocity[i]), maxEnemySpeed);
        }

        data->enemyPixelPos[i].x += data->enemyVelocity[i].x;
        if (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight}, data))
        {
            data->enemyPixelPos[i].x -= data->enemyVelocity[i].x;
            data->enemyVelocity[i].x = 0;
        }
        data->enemyPixelPos[i].y += data->enemyVelocity[i].y;
        if (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight}, data))
        {
            data->enemyPixelPos[i].y -= data->enemyVelocity[i].y;
            data->enemyVelocity[i].y = 0;
        }
    }
}

void DesenharInimigos(GameData *data, float offsetX, float offsetY)
{
    float carWidth = data->tileSize * 0.8f;
    float carHeight = data->tileSize * 0.6f;

    for (int i = 0; i < data->numEnemies; i++)
    {
        Vector2 enemyOrigin = {carWidth / 2.0f, carHeight / 2.0f};
        Rectangle eDrawRect = {offsetX + data->enemyPixelPos[i].x + enemyOrigin.x, offsetY + data->enemyPixelPos[i].y + enemyOrigin.y, carWidth, carHeight};
        DrawRectanglePro(eDrawRect, enemyOrigin, data->enemyRotation[i], GREEN);

        if (data->debugMode)
        {
            DrawRectangleLines(offsetX + data->enemyPixelPos[i].x, offsetY + data->enemyPixelPos[i].y, carWidth, carHeight, WHITE);
            for (int p = 0; p < data->enemyPathSize[i]; p++)
            {
                DrawRectangle(offsetX + data->enemyPath[i][p].x * data->tileSize, offsetY + data->enemyPath[i][p].y * data->tileSize, data->tileSize, data->tileSize, Fade(GREEN, 0.2f));
            }
        }

        if (data->enemyRank[i] > 0)
        {
            char rankText[8];
            sprintf(rankText, "%d%s", data->enemyRank[i], GetOrdinalSuffix(data->enemyRank[i]));

            int fontSize = 14;
            int textWidth = MeasureText(rankText, fontSize);

            float textX = offsetX + data->enemyPixelPos[i].x + (carWidth / 2) - (textWidth / 2);
            float textY = offsetY + data->enemyPixelPos[i].y - 20;

            DrawText(rankText, textX + 1, textY + 1, fontSize, BLACK);
            DrawText(rankText, textX, textY, fontSize, LIGHTGRAY);
        }
    }
}