#include "race_logic.h"
#include <stdio.h>
#include <raymath.h> // Adicionado para Vector2Distance
#include <float.h>   // <-- CORREÇÃO: Include adicionado para FLT_MAX

void AnalisarLinhaChegada(GameData *data)
{
    Posicao finishLineTiles[MAX_MAP_WIDTH * MAX_MAP_HEIGHT];
    int finishLineCount = 0;
    for (int y = 0; y < data->mapHeight; y++)
    {
        for (int x = 0; x < data->mapWidth; x++)
        {
            if (data->map[y][x] == 'L')
            {
                if (finishLineCount < MAX_MAP_WIDTH * MAX_MAP_HEIGHT)
                {
                    finishLineTiles[finishLineCount++] = (Posicao){x, y};
                }
            }
        }
    }

    if (finishLineCount > 0)
    {
        bool isVertical = (finishLineCount > 1 && finishLineTiles[1].x == finishLineTiles[0].x);
        data->finishLineIsVertical = isVertical;

        if (isVertical)
        {
            data->finishLineTileCoord = finishLineTiles[0].x;
            int minY = finishLineTiles[0].y, maxY = finishLineTiles[0].y;
            for (int i = 1; i < finishLineCount; i++)
            {
                if (finishLineTiles[i].y < minY)
                    minY = finishLineTiles[i].y;
                if (finishLineTiles[i].y > maxY)
                    maxY = finishLineTiles[i].y;
            }
            data->finishLineStart = minY;
            data->finishLineEnd = maxY;
            // Mantendo a sua lógica original para definir a direção
            data->correctCrossingIsPositive = (data->posJogadorInicial.x > data->finishLineTileCoord);
        }
        else // Horizontal
        {
            data->finishLineTileCoord = finishLineTiles[0].y;
            int minX = finishLineTiles[0].x, maxX = finishLineTiles[0].x;
            for (int i = 1; i < finishLineCount; i++)
            {
                if (finishLineTiles[i].x < minX)
                    minX = finishLineTiles[i].x;
                if (finishLineTiles[i].x > maxX)
                    maxX = finishLineTiles[i].x;
            }
            data->finishLineStart = minX;
            data->finishLineEnd = maxX;
            // Mantendo a sua lógica original para definir a direção
            data->correctCrossingIsPositive = (data->posJogadorInicial.y > data->finishLineTileCoord);
        }
    }
    else
    {
        data->finishLineTileCoord = -1;
    }
}

void AtualizarLogicaDeVoltas(GameData *data)
{
    if (data->finishLineTileCoord == -1)
        return;
    float carWidth = TILE_SIZE * 0.8f;
    float carHeight = TILE_SIZE * 0.6f;

    // --- Lógica para o Jogador ---
    int prevTileX = (int)((data->playerLastPixelPos.x + carWidth / 2) / TILE_SIZE);
    int prevTileY = (int)((data->playerLastPixelPos.y + carHeight / 2) / TILE_SIZE);
    int currTileX = (int)((data->playerPixelPos.x + carWidth / 2) / TILE_SIZE);
    int currTileY = (int)((data->playerPixelPos.y + carHeight / 2) / TILE_SIZE);
    bool isPositiveCrossing = false;
    bool isNegativeCrossing = false;

    if (data->finishLineIsVertical)
    {
        if (currTileY >= data->finishLineStart && currTileY <= data->finishLineEnd)
        {
            if (prevTileX < data->finishLineTileCoord && currTileX >= data->finishLineTileCoord)
                isPositiveCrossing = true;
            else if (prevTileX > data->finishLineTileCoord && currTileX <= data->finishLineTileCoord)
                isNegativeCrossing = true;
        }
    }
    else
    {
        if (currTileX >= data->finishLineStart && currTileX <= data->finishLineEnd)
        {
            if (prevTileY < data->finishLineTileCoord && currTileY >= data->finishLineTileCoord)
                isPositiveCrossing = true;
            else if (prevTileY > data->finishLineTileCoord && currTileY <= data->finishLineTileCoord)
                isNegativeCrossing = true;
        }
    }

    bool crossedCorrectly = (isPositiveCrossing && data->correctCrossingIsPositive) || (isNegativeCrossing && !data->correctCrossingIsPositive);
    bool crossedIncorrectly = (isPositiveCrossing && !data->correctCrossingIsPositive) || (isNegativeCrossing && data->correctCrossingIsPositive);

    if (crossedCorrectly)
    {
        data->voltasConcluidas++; // Simplesmente incrementa a volta
        data->playerPathRecalculateTimerForRanking = 1.0f;
        printf("JOGADOR completou a volta %d!\n", data->voltasConcluidas);
    }
    else if (crossedIncorrectly)
    {
        // A parede invisível só é ativa se o jogador AINDA não completou nenhuma volta
        if (data->voltasConcluidas == 0)
        {
            printf("JOGADOR: Barreira invisivel ativada!\n");
            data->playerPixelPos = data->playerLastPixelPos;
            data->playerVelocity = (Vector2){0, 0};
        }
        else
        {
            // Se já tiver completado voltas, apenas anula uma
            data->voltasConcluidas--;
            data->playerPathRecalculateTimerForRanking = 1.0f;
            printf("JOGADOR anulou uma volta!\n");
        }
    }

    // --- Lógica para os Inimigos ---
    for (int i = 0; i < data->numEnemies; i++)
    {
        prevTileX = (int)((data->enemyLastPixelPos[i].x + carWidth / 2) / TILE_SIZE);
        prevTileY = (int)((data->enemyLastPixelPos[i].y + carHeight / 2) / TILE_SIZE);
        currTileX = (int)((data->enemyPixelPos[i].x + carWidth / 2) / TILE_SIZE);
        currTileY = (int)((data->enemyPixelPos[i].y + carHeight / 2) / TILE_SIZE);
        isPositiveCrossing = false;
        isNegativeCrossing = false;

        if (data->finishLineIsVertical)
        {
            if (currTileY >= data->finishLineStart && currTileY <= data->finishLineEnd)
            {
                if (prevTileX < data->finishLineTileCoord && currTileX >= data->finishLineTileCoord)
                    isPositiveCrossing = true;
                else if (prevTileX > data->finishLineTileCoord && currTileX <= data->finishLineTileCoord)
                    isNegativeCrossing = true;
            }
        }
        else
        {
            if (currTileX >= data->finishLineStart && currTileX <= data->finishLineEnd)
            {
                if (prevTileY < data->finishLineTileCoord && currTileY >= data->finishLineTileCoord)
                    isPositiveCrossing = true;
                else if (prevTileY > data->finishLineTileCoord && currTileY <= data->finishLineTileCoord)
                    isNegativeCrossing = true;
            }
        }

        crossedCorrectly = (isPositiveCrossing && data->correctCrossingIsPositive) || (isNegativeCrossing && !data->correctCrossingIsPositive);
        crossedIncorrectly = (isPositiveCrossing && !data->correctCrossingIsPositive) || (isNegativeCrossing && data->correctCrossingIsPositive);

        if (crossedCorrectly)
        {
            data->enemyVoltasConcluidas[i]++;
            data->playerPathRecalculateTimerForRanking = 1.0f;
        }
        else if (crossedIncorrectly)
        {
            if (data->enemyVoltasConcluidas[i] == 0)
            {
                data->enemyPixelPos[i] = data->enemyLastPixelPos[i];
                data->enemyVelocity[i] = (Vector2){0, 0};
            }
            else
            {
                data->enemyVoltasConcluidas[i]--;
                data->playerPathRecalculateTimerForRanking = 1.0f;
            }
        }
    }
}
