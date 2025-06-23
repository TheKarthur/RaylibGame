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

// A função Clamp foi removida daqui para evitar conflito com a de raymath.h

void RefreshEnemies(GameData *data, float frameTime)
{
    float carWidth = data->map.tileSize * 0.8f;
    float carHeight = data->map.tileSize * 0.6f;

    for (int i = 0; i < data->map.numEnemies; i++)
    {
        Position currentTile = {(int)((data->enemies[i].pixelPos[i].x + carWidth / 2) / data->map.tileSize), (int)((data->enemies[i].pixelPos[i].y + carHeight / 2) / data->map.tileSize)};
        Position closestFinishTile = FindClosestFinishLineTile(currentTile, data);

        Position preFinishTile = {-1, -1};
        Position postFinishTile = {-1, -1};

        if (closestFinishTile.x != -1)
        {
            if (data->race.finishLineIsVertical)
            {
                int direction = data->race.correctCrossingIsPositive ? -1 : 1;
                preFinishTile = (Position){closestFinishTile.x + direction * AI_GATE_DISTANCE, closestFinishTile.y};
                while ((preFinishTile.x < 0 || preFinishTile.x >= data->map.mapWidth || data->map.map[preFinishTile.y][preFinishTile.x] == 'p') && (preFinishTile.x != closestFinishTile.x))
                {
                    preFinishTile.x -= direction;
                }
                postFinishTile = (Position){closestFinishTile.x - direction * AI_GATE_DISTANCE, closestFinishTile.y};
                while ((postFinishTile.x < 0 || postFinishTile.x >= data->map.mapWidth || data->map.map[postFinishTile.y][postFinishTile.x] == 'p') && (postFinishTile.x != closestFinishTile.x))
                {
                    postFinishTile.x += direction;
                }
            }
            else // Horizontal
            {
                int direction = data->race.correctCrossingIsPositive ? -1 : 1;
                preFinishTile = (Position){closestFinishTile.x, closestFinishTile.y + direction * AI_GATE_DISTANCE};
                while ((preFinishTile.y < 0 || preFinishTile.y >= data->map.mapHeight || data->map.map[preFinishTile.y][preFinishTile.x] == 'p') && (preFinishTile.y != closestFinishTile.y))
                {
                    preFinishTile.y -= direction;
                }
                postFinishTile = (Position){closestFinishTile.x, closestFinishTile.y - direction * AI_GATE_DISTANCE};
                while ((postFinishTile.y < 0 || postFinishTile.y >= data->map.mapHeight || data->map.map[postFinishTile.y][postFinishTile.x] == 'p') && (postFinishTile.y != closestFinishTile.y))
                {
                    postFinishTile.y += direction;
                }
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
            targetPixelPos.x = (float)nextWaypoint.x * data->map.tileSize + (data->map.tileSize - carWidth) / 2.0f;
            targetPixelPos.y = (float)nextWaypoint.y * data->map.tileSize + (data->map.tileSize - carHeight) / 2.0f;

            float distToWaypoint = Vector2Distance(data->enemies[i].pixelPos[i], targetPixelPos);
            if (distToWaypoint < data->map.tileSize * 0.8f)
            {
                data->enemies[i].currentPathIndex[i]++;
            }
        }

        Vector2 directionToTarget = Vector2Subtract(targetPixelPos, data->enemies[i].pixelPos[i]);
        float distance = Vector2Length(directionToTarget);
        float enemySpeed = Vector2Length(data->enemies[i].velocity[i]);

        if (distance > data->map.tileSize * 0.1f)
        {
            float targetAngle = NormalizeAngle(atan2f(directionToTarget.y, directionToTarget.x) * RAD2DEG);
            float angleDiff = targetAngle - data->enemies[i].rotation[i];
            if (angleDiff > 180.0f)
                angleDiff -= 360.0f;
            if (angleDiff < -180.0f)
                angleDiff += 360.0f;

            if (enemySpeed > MIN_SPEED_TO_TURN)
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

        data->enemies[i].pixelPos[i].x += data->enemies[i].velocity[i].x;
        if (CheckCollisionWithMapWalls((Rectangle){data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carWidth, carHeight}, data))
        {
            data->enemies[i].pixelPos[i].x -= data->enemies[i].velocity[i].x;
            data->enemies[i].velocity[i].x = 0;
        }
        data->enemies[i].pixelPos[i].y += data->enemies[i].velocity[i].y;
        if (CheckCollisionWithMapWalls((Rectangle){data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carWidth, carHeight}, data))
        {
            data->enemies[i].pixelPos[i].y -= data->enemies[i].velocity[i].y;
            data->enemies[i].velocity[i].y = 0;
        }
    }
}

void DrawEnemies(GameData *data, float offsetX, float offsetY)
{
    float carWidth = data->map.tileSize * 0.8f;
    float carHeight = data->map.tileSize * 0.6f;

    for (int i = 0; i < data->map.numEnemies; i++)
    {
        Vector2 enemyOrigin = {carWidth / 2.0f, carHeight / 2.0f};
        Rectangle eDrawRect = {offsetX + data->enemies[i].pixelPos[i].x + enemyOrigin.x, offsetY + data->enemies[i].pixelPos[i].y + enemyOrigin.y, carWidth, carHeight};
        DrawRectanglePro(eDrawRect, enemyOrigin, data->enemies[i].rotation[i], GREEN);

        if (data->settings.debugMode)
        {
            DrawRectangleLines(offsetX + data->enemies[i].pixelPos[i].x, offsetY + data->enemies[i].pixelPos[i].y, carWidth, carHeight, WHITE);
            for (int p = 0; p < data->enemies[i].pathSize[i]; p++)
            {
                DrawRectangle(offsetX + data->enemies[i].path[i][p].x * data->map.tileSize, offsetY + data->enemies[i].path[i][p].y * data->map.tileSize, data->map.tileSize, data->map.tileSize, Fade(GREEN, 0.2f));
            }
        }

        if (data->enemies[i].rank[i] > 0)
        {
            char rankText[8];
            sprintf(rankText, "%d%s", data->enemies[i].rank[i], GetOrdinalSuffix(data->enemies[i].rank[i]));

            int fontSize = 14;
            int textWidth = MeasureText(rankText, fontSize);

            float textX = offsetX + data->enemies[i].pixelPos[i].x + (carWidth / 2) - (textWidth / 2);
            float textY = offsetY + data->enemies[i].pixelPos[i].y - 20;

            DrawText(rankText, textX + 1, textY + 1, fontSize, BLACK);
            DrawText(rankText, textX, textY, fontSize, LIGHTGRAY);
        }
    }
}