#include "astar.h"
#include <math.h>
#include <stdlib.h>
#include <float.h>

// Estrutura para cada nó (tile) no nosso mapa de busca
typedef struct AStarNode
{
    Posicao pos;              // Posição (x, y) do nó no grid
    float gCost;              // Custo do caminho desde o início até este nó
    float hCost;              // Custo heurístico (estimado) deste nó até o fim
    float fCost;              // Custo total (gCost + hCost)
    struct AStarNode *parent; // Nó pai, para reconstruir o caminho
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

    // Inicializa todos os nós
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

    // Configura o nó inicial
    AStarNode *startNode = &allNodes[start.y][start.x];
    startNode->gCost = 0;
    startNode->hCost = Heuristic(start, end);
    startNode->fCost = startNode->gCost + startNode->hCost;

    openList[openListCount++] = startNode;

    // 2. Loop Principal
    while (openListCount > 0)
    {
        // Encontra o nó com o menor fCost na openList
        int currentIndex = 0;
        for (int i = 1; i < openListCount; i++)
        {
            if (openList[i]->fCost < openList[currentIndex]->fCost)
            {
                currentIndex = i;
            }
        }
        AStarNode *currentNode = openList[currentIndex];

        // Remove o nó atual da openList e o adiciona na closedList
        openList[currentIndex] = openList[--openListCount];
        closedList[currentNode->pos.y][currentNode->pos.x] = true;

        // 3. Chegou ao Fim?
        if (currentNode->pos.x == end.x && currentNode->pos.y == end.y)
        {
            // Reconstrói o caminho de trás para frente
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
            // Inverte o caminho para ter a ordem correta (start -> end)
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

            // --- LÓGICA DA PAREDE VIRTUAL MODIFICADA ---
            // A parede virtual só é considerada se a flag 'ignoreVirtualWall' for falsa
            // E o índice do inimigo for válido
            if (data->enemyAIState[enemyIndex] == AI_STATE_GOING_TO_PRE_FINISH)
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