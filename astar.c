#include "astar.h"
#include <math.h>
#include <stdlib.h>
#include <float.h>

// Estrutura para cada nó (tile) no nosso mapa de busca
typedef struct AStarNode
{
    Posicao pos;
    float gCost;
    float hCost;
    float fCost;
    struct AStarNode *parent;
} AStarNode;

// Função de heurística: Distância de Manhattan
static float Heuristic(Posicao a, Posicao b)
{
    return (float)(abs(a.x - b.x) + abs(a.y - b.y));
}

// Função principal do A*
bool FindPath(Posicao start, Posicao end, GameData *data, int enemyIndex, Posicao path[], int *pathSize)
{
    // 1. Inicialização
    AStarNode allNodes[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];
    bool closedList[MAX_MAP_HEIGHT][MAX_MAP_WIDTH] = {false};
    AStarNode *openList[MAX_MAP_WIDTH * MAX_MAP_HEIGHT];
    int openListCount = 0;

    int mapWidth = data->mapWidth;
    int mapHeight = data->mapHeight;

    for (int y = 0; y < mapHeight; y++)
    {
        for (int x = 0; x < mapWidth; x++)
        {
            allNodes[y][x].pos = (Posicao){x, y};
            allNodes[y][x].gCost = FLT_MAX;
            allNodes[y][x].hCost = FLT_MAX;
            allNodes[y][x].fCost = FLT_MAX;
            allNodes[y][x].parent = NULL;
        }
    }

    // Validação para evitar crash se o ponto de partida estiver fora do mapa
    if (start.y < 0 || start.y >= mapHeight || start.x < 0 || start.x >= mapWidth)
    {
        *pathSize = 0;
        return false;
    }

    AStarNode *startNode = &allNodes[start.y][start.x];
    startNode->gCost = 0;
    startNode->hCost = Heuristic(start, end);
    startNode->fCost = startNode->gCost + startNode->hCost;
    openList[openListCount++] = startNode;

    // 2. Loop Principal
    while (openListCount > 0)
    {
        int currentIndex = 0;
        for (int i = 1; i < openListCount; i++)
        {
            if (openList[i]->fCost < openList[currentIndex]->fCost)
            {
                currentIndex = i;
            }
        }
        AStarNode *currentNode = openList[currentIndex];

        openList[currentIndex] = openList[--openListCount];
        closedList[currentNode->pos.y][currentNode->pos.x] = true;

        // 3. Chegou ao Fim?
        if (currentNode->pos.x == end.x && currentNode->pos.y == end.y)
        {
            AStarNode *temp = currentNode;
            int count = 0;
            while (temp != NULL)
            {
                if (count < MAX_PATH_LENGTH)
                {
                    path[count++] = temp->pos;
                }
                temp = temp->parent;
            }
            *pathSize = count;
            for (int i = 0; i < count / 2; i++)
            {
                Posicao p = path[i];
                path[i] = path[count - 1 - i];
                path[count - 1 - i] = p;
            }
            return true;
        }

        // 4. Explora os Vizinhos
        Posicao neighbors[] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
        for (int i = 0; i < 4; i++)
        {
            Posicao neighborPos = {currentNode->pos.x + neighbors[i].x, currentNode->pos.y + neighbors[i].y};

            if (neighborPos.x < 0 || neighborPos.x >= mapWidth || neighborPos.y < 0 || neighborPos.y >= mapHeight)
                continue;
            if (data->map[neighborPos.y][neighborPos.x] == 'p' || closedList[neighborPos.y][neighborPos.x])
                continue;

            // --- LÓGICA DA PAREDE VIRTUAL ATUALIZADA ---

            // 1. Determina o estado efetivo do participante (seja inimigo ou jogador)
            EnemyAIState effectiveState;
            if (enemyIndex >= 0)
            {
                effectiveState = data->enemyAIState[enemyIndex];
            }
            else
            { // É o jogador
                effectiveState = data->playerVirtualState;
            }

            // 2. Aplica a parede virtual se o estado for de pré-chegada
            if (effectiveState == AI_STATE_GOING_TO_PRE_FINISH)
            {
                bool isNeighborOnFinishLine = false;
                if (data->finishLineIsVertical)
                {
                    if (neighborPos.x == data->finishLineTileCoord && neighborPos.y >= data->finishLineStart && neighborPos.y <= data->finishLineEnd)
                    {
                        isNeighborOnFinishLine = true;
                    }
                }
                else
                { // Horizontal
                    if (neighborPos.y == data->finishLineTileCoord && neighborPos.x >= data->finishLineStart && neighborPos.x <= data->finishLineEnd)
                    {
                        isNeighborOnFinishLine = true;
                    }
                }

                if (isNeighborOnFinishLine)
                {
                    continue; // Pula este vizinho, tratando-o como uma parede
                }
            }

            AStarNode *neighborNode = &allNodes[neighborPos.y][neighborPos.x];
            float tentativeGCost = currentNode->gCost + 1.0f;

            if (tentativeGCost < neighborNode->gCost)
            {
                neighborNode->parent = currentNode;
                neighborNode->gCost = tentativeGCost;
                neighborNode->hCost = Heuristic(neighborPos, end);
                neighborNode->fCost = neighborNode->gCost + neighborNode->hCost;

                bool inOpenList = false;
                for (int j = 0; j < openListCount; j++)
                {
                    if (openList[j] == neighborNode)
                    {
                        inOpenList = true;
                        break;
                    }
                }
                if (!inOpenList)
                {
                    openList[openListCount++] = neighborNode;
                }
            }
        }
    }

    return false; // Nenhum caminho encontrado
}