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

int CompareParticipants(const void *a, const void *b)
{
    ParticipantData *pA = (ParticipantData *)a;
    ParticipantData *pB = (ParticipantData *)b;
    if (pA->lap != pB->lap)
        return pB->lap - pA->lap;
    if (pA->virtualState != pB->virtualState)
        return pB->virtualState - pA->virtualState;
    if (pA->pathNodesToTarget < pB->pathNodesToTarget)
        return -1;
    if (pA->pathNodesToTarget > pB->pathNodesToTarget)
        return 1;
    return 0;
}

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
    else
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

void AtualizarRanking(GameData *data)
{
    // Recalcula o caminho de referência do jogador em um timer
    data->playerPathRecalculateTimerForRanking -= GetFrameTime();
    if (data->playerPathRecalculateTimerForRanking <= 0)
    {
        data->playerPathRecalculateTimerForRanking = 0.5f;

        int participantCount = 1 + data->numEnemies;
        ParticipantData participants[participantCount];

        Posicao playerCurrentTilePos = (Posicao){(int)(data->playerPixelPos.x / data->tileSize), (int)(data->playerPixelPos.y / data->tileSize)};

        Posicao closestFinishTile = FindClosestFinishLineTile(playerCurrentTilePos, data);
        Posicao preFinishTile = {-1, -1}, postFinishTile = {-1, -1};
        if (closestFinishTile.x != -1)
        {
            if (data->finishLineIsVertical)
            {
                int direction = data->correctCrossingIsPositive ? -1 : 1;
                preFinishTile = (Posicao){closestFinishTile.x + direction * AI_GATE_DISTANCE, closestFinishTile.y};
                postFinishTile = (Posicao){closestFinishTile.x - direction * AI_GATE_DISTANCE, closestFinishTile.y};
            }
            else
            {
                int direction = data->correctCrossingIsPositive ? -1 : 1;
                preFinishTile = (Posicao){closestFinishTile.x, closestFinishTile.y + direction * AI_GATE_DISTANCE};
                postFinishTile = (Posicao){closestFinishTile.x, closestFinishTile.y - direction * AI_GATE_DISTANCE};
            }
        }

        // --- LÓGICA CORRIGIDA E EFICIENTE PARA DETERMINAR O ESTADO VIRTUAL DO JOGADOR ---
        bool isOnPostFinishSide = false;
        if (preFinishTile.x != -1 && postFinishTile.x != -1)
        {
            // Usa o quadrado da distância (mais rápido que a raiz quadrada) para comparar
            Vector2 preFinishPixelPos = {(float)preFinishTile.x * data->tileSize, (float)preFinishTile.y * data->tileSize};
            Vector2 postFinishPixelPos = {(float)postFinishTile.x * data->tileSize, (float)postFinishTile.y * data->tileSize};

            float distToPreSq = Vector2DistanceSqr(data->playerPixelPos, preFinishPixelPos);
            float distToPostSq = Vector2DistanceSqr(data->playerPixelPos, postFinishPixelPos);
            float distPostToPreSq = Vector2DistanceSqr(preFinishPixelPos, postFinishPixelPos);

            // Se está mais perto do portão "pós-chegada", ele está no lado pós-chegada da pista.
            int aux = (int)(sqrtf(distToPostSq) + sqrtf(distToPreSq) - sqrtf(distPostToPreSq));

            isOnPostFinishSide = sqrtf(distToPostSq) < sqrtf(distToPreSq) && aux == 0;
        }
        data->playerVirtualState = isOnPostFinishSide ? AI_STATE_GOING_TO_POST_FINISH : AI_STATE_GOING_TO_PRE_FINISH;

        Posicao playerTargetGate = (data->playerVirtualState == AI_STATE_GOING_TO_PRE_FINISH) ? preFinishTile : postFinishTile;
        if (FindPath(playerCurrentTilePos, playerTargetGate, data, -1, data->playerPathForRanking, &data->playerPathSizeForRanking))
        {
            data->playerCurrentPathIndexForRanking = 0;
        }

        // A cada frame, encontra o progresso do jogador em seu caminho de referência
        if (data->playerPathSizeForRanking > 0)
        {
            float minDistance = FLT_MAX;
            int closestNodeIndex = data->playerCurrentPathIndexForRanking;
            for (int p = data->playerCurrentPathIndexForRanking; p < data->playerPathSizeForRanking; p++)
            {
                Vector2 nodePixelPos = {(float)data->playerPathForRanking[p].x * data->tileSize + (data->tileSize / 2.0f), (float)data->playerPathForRanking[p].y * data->tileSize + (data->tileSize / 2.0f)};
                float distance = Vector2Distance(data->playerPixelPos, nodePixelPos);
                if (distance < minDistance)
                {
                    minDistance = distance;
                    closestNodeIndex = p;
                }
            }
            data->playerCurrentPathIndexForRanking = closestNodeIndex;
        }

        // Coleta os dados de TODOS os participantes para ordenar
        for (int i = 0; i < participantCount; i++)
        {
            bool isPlayer = (i == 0);
            if (isPlayer)
            {
                participants[i].id = -1;
                participants[i].isPlayer = true;
                participants[i].lap = data->voltasConcluidas;
                participants[i].virtualState = data->playerVirtualState;
                participants[i].pathNodesToTarget = data->playerPathSizeForRanking - data->playerCurrentPathIndexForRanking;
            }
            else
            {
                int enemyIdx = i - 1;
                participants[i].id = enemyIdx;
                participants[i].isPlayer = false;
                participants[i].lap = data->enemyVoltasConcluidas[enemyIdx];
                participants[i].virtualState = data->enemyAIState[enemyIdx];
                participants[i].pathNodesToTarget = data->enemyPathSize[enemyIdx] - data->enemyCurrentPathIndex[enemyIdx];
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
            data->ranking[i].rank = currentRank;
            data->ranking[i].id = participants[i].id;
            data->ranking[i].isPlayer = participants[i].isPlayer;
            if (participants[i].isPlayer)
            {
                data->playerRank = currentRank;
            }
            else
            {
                data->enemyRank[participants[i].id] = currentRank;
            }
        }
    }
}