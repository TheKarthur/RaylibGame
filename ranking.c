#include "ranking.h"
#include "astar.h"
#include <raymath.h>
#include <stdlib.h>
#include <float.h>
#include <stdio.h>

typedef struct
{
    int id;
    bool isPlayer;
    int lap;
    EnemyAIState virtualState;
    int pathNodesToTarget;
} ParticipantData;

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
    else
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

void RefreshRanking(GameData *data)
{
    // Recalcula o caminho de referência do jogador em um timer
    data->player.pathRecalculateTimerForRanking -= GetFrameTime();
    if (data->player.pathRecalculateTimerForRanking <= 0)
    {
        data->player.pathRecalculateTimerForRanking = 0.5f;

        int participantCount = 1 + data->map.numEnemies;
        ParticipantData participants[participantCount];

        Position playerCurrentTilePos = (Position){(int)(data->player.pixelPos.x / data->map.tileSize), (int)(data->player.pixelPos.y / data->map.tileSize)};

        Position closestFinishTile = FindClosestFinishLineTile(playerCurrentTilePos, data);
        Position preFinishTile = {-1, -1}, postFinishTile = {-1, -1};
        if (closestFinishTile.x != -1)
        {
            if (data->race.finishLineIsVertical)
            {
                int direction = data->race.correctCrossingIsPositive ? -1 : 1;
                preFinishTile = (Position){closestFinishTile.x + direction * AI_GATE_DISTANCE, closestFinishTile.y};
                postFinishTile = (Position){closestFinishTile.x - direction * AI_GATE_DISTANCE, closestFinishTile.y};
            }
            else
            {
                int direction = data->race.correctCrossingIsPositive ? -1 : 1;
                preFinishTile = (Position){closestFinishTile.x, closestFinishTile.y + direction * AI_GATE_DISTANCE};
                postFinishTile = (Position){closestFinishTile.x, closestFinishTile.y - direction * AI_GATE_DISTANCE};
            }
        }

        bool isOnPostFinishSide = false;
        if (preFinishTile.x != -1 && postFinishTile.x != -1)
        {
            Vector2 preFinishPixelPos = {(float)preFinishTile.x * data->map.tileSize, (float)preFinishTile.y * data->map.tileSize};
            Vector2 postFinishPixelPos = {(float)postFinishTile.x * data->map.tileSize, (float)postFinishTile.y * data->map.tileSize};
            float distToPreSq = Vector2DistanceSqr(data->player.pixelPos, preFinishPixelPos);
            float distToPostSq = Vector2DistanceSqr(data->player.pixelPos, postFinishPixelPos);
            float distPostToPreSq = Vector2DistanceSqr(preFinishPixelPos, postFinishPixelPos);
            int totalDistanceAdjustment = (int)(sqrtf(distToPostSq) + sqrtf(distToPreSq) - sqrtf(distPostToPreSq));
            isOnPostFinishSide = sqrtf(distToPostSq) < sqrtf(distToPreSq) && totalDistanceAdjustment == 0;
        }
        data->player.virtualState = isOnPostFinishSide ? AI_STATE_GOING_TO_POST_FINISH : AI_STATE_GOING_TO_PRE_FINISH;

        Position playerTargetGate = (data->player.virtualState == AI_STATE_GOING_TO_PRE_FINISH) ? preFinishTile : postFinishTile;
        if (FindPath(playerCurrentTilePos, playerTargetGate, data, -1, data->player.pathForRanking, &data->player.pathSizeForRanking))
        {
            data->player.currentPathIndexForRanking = 0;
        }

        if (data->player.pathSizeForRanking > 0)
        {
            float minDistance = FLT_MAX;
            int closestNodeIndex = data->player.currentPathIndexForRanking;
            for (int p = data->player.currentPathIndexForRanking; p < data->player.pathSizeForRanking; p++)
            {
                Vector2 nodePixelPos = {(float)data->player.pathForRanking[p].x * data->map.tileSize + (data->map.tileSize / 2.0f), (float)data->player.pathForRanking[p].y * data->map.tileSize + (data->map.tileSize / 2.0f)};
                float distance = Vector2Distance(data->player.pixelPos, nodePixelPos);
                if (distance < minDistance)
                {
                    minDistance = distance;
                    closestNodeIndex = p;
                }
            }
            data->player.currentPathIndexForRanking = closestNodeIndex;
        }

        // Coleta os dados de TODOS os participantes para ordenar
        for (int i = 0; i < participantCount; i++)
        {
            bool isPlayer = (i == 0);
            if (isPlayer)
            {
                participants[i].id = -1;
                participants[i].isPlayer = true;
                participants[i].lap = data->player.lapsCompleted;
                participants[i].virtualState = data->player.virtualState;
                participants[i].pathNodesToTarget = data->player.pathSizeForRanking - data->player.currentPathIndexForRanking;
            }
            else
            {
                int enemyIdx = i - 1;
                participants[i].id = enemyIdx;
                participants[i].isPlayer = false;

                // --- LÓGICA DE ELIMINAÇÃO NO RANKING ---
                if (!data->enemies[enemyIdx].active[enemyIdx])
                {
                    // Se o inimigo está inativo, atribui valores que o jogarão para o final do ranking
                    participants[i].lap = -1; // Menor número de voltas possível
                    participants[i].virtualState = AI_STATE_GOING_TO_PRE_FINISH;
                    participants[i].pathNodesToTarget = 9999; // Distância máxima possível
                }
                else
                {
                    // Se estiver ativo, coleta os dados normalmente
                    participants[i].lap = data->enemies[enemyIdx].enemyVoltasConcluidas[enemyIdx];
                    participants[i].virtualState = data->enemies[enemyIdx].enemyAIState[enemyIdx];
                    participants[i].pathNodesToTarget = data->enemies[enemyIdx].pathSize[enemyIdx] - data->enemies[enemyIdx].currentPathIndex[enemyIdx];
                }
            }
            if (participants[i].pathNodesToTarget < 0)
                participants[i].pathNodesToTarget = 0;
        }

        // Ordena usando Bubble Sort
        for (int i = 0; i < participantCount - 1; i++)
        {
            for (int j = 0; j < participantCount - i - 1; j++)
            {
                ParticipantData *pA = &participants[j];
                ParticipantData *pB = &participants[j + 1];
                bool shouldSwap = false;
                if (pB->lap > pA->lap)
                {
                    shouldSwap = true;
                }
                else if (pB->lap == pA->lap)
                {
                    if (pB->virtualState > pA->virtualState)
                    {
                        shouldSwap = true;
                    }
                    else if (pB->virtualState == pA->virtualState)
                    {
                        if (pB->pathNodesToTarget < pA->pathNodesToTarget)
                        {
                            shouldSwap = true;
                        }
                    }
                }
                if (shouldSwap)
                {
                    ParticipantData temp = participants[j];
                    participants[j] = participants[j + 1];
                    participants[j + 1] = temp;
                }
            }
        }

        // Atualiza o GameData com o resultado do ranking
        for (int i = 0; i < participantCount; i++)
        {
            int currentRank = i + 1;
            data->race.ranking[i].rank = currentRank;
            data->race.ranking[i].id = participants[i].id;
            data->race.ranking[i].isPlayer = participants[i].isPlayer;
            if (participants[i].isPlayer)
            {
                data->player.rank = currentRank;
            }
            else
            {
                // Só atualiza o rank do inimigo se ele não for o jogador
                if (participants[i].id != -1)
                {
                    data->enemies[participants[i].id].rank[participants[i].id] = currentRank;
                }
            }
        }
    }
}