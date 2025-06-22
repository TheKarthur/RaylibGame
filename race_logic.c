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
    if (data->finishLineTileCoord == -1) return;
    float carWidth = data->tileSize * 0.8f;
    float carHeight = data->tileSize * 0.6f;

    // Define as "linhas de gatilho" de entrada e saída
    int entryLineCoord = data->finishLineIsVertical ? data->finishLineTileCoord - 1 : data->finishLineTileCoord - 1;
    int exitLineCoord = data->finishLineIsVertical ? data->finishLineTileCoord + 1 : data->finishLineTileCoord + 1;
    if (!data->correctCrossingIsPositive) {
        int temp = entryLineCoord; entryLineCoord = exitLineCoord; exitLineCoord = temp;
    }
    int incorrectEntryLine = exitLineCoord;
    int incorrectExitLine = entryLineCoord;

    // --- MÁQUINA DE ESTADOS PARA O JOGADOR ---
    int prevTileX = (int)((data->playerLastPixelPos.x + carWidth / 2) / data->tileSize);
    int prevTileY = (int)((data->playerLastPixelPos.y + carHeight / 2) / data->tileSize);
    int currTileX = (int)((data->playerPixelPos.x + carWidth / 2) / data->tileSize);
    int currTileY = (int)((data->playerPixelPos.y + carHeight / 2) / data->tileSize);

    // Detecta os quatro eventos de travessia possíveis
    bool crossedEntryCorrectly = false, crossedExitCorrectly = false;
    bool crossedEntryIncorrectly = false, crossedExitIncorrectly = false;

    if (data->finishLineIsVertical) {
        if (currTileY >= data->finishLineStart && currTileY <= data->finishLineEnd) {
            if (prevTileX == entryLineCoord && currTileX == data->finishLineTileCoord) crossedEntryCorrectly = true;
            if (prevTileX == data->finishLineTileCoord && currTileX == exitLineCoord) crossedExitCorrectly = true;
            if (prevTileX == incorrectEntryLine && currTileX == data->finishLineTileCoord) crossedEntryIncorrectly = true;
            if (prevTileX == data->finishLineTileCoord && currTileX == incorrectExitLine) crossedExitIncorrectly = true;
        }
    } else { // Horizontal
        if (currTileX >= data->finishLineStart && currTileX <= data->finishLineEnd) {
            if (prevTileY == entryLineCoord && currTileY == data->finishLineTileCoord) crossedEntryCorrectly = true;
            if (prevTileY == data->finishLineTileCoord && currTileY == exitLineCoord) crossedExitCorrectly = true;
            if (prevTileY == incorrectEntryLine && currTileY == data->finishLineTileCoord) crossedEntryIncorrectly = true;
            if (prevTileY == data->finishLineTileCoord && currTileY == incorrectExitLine) crossedExitIncorrectly = true;
        }
    }

    // Processa as transições de estado
    switch (data->playerLapState)
    {
        case LAP_STATE_AWAY:
            if (crossedEntryCorrectly) data->playerLapState = LAP_STATE_ENTERED_CORRECTLY;
            else if (crossedEntryIncorrectly) {
                if (data->voltasConcluidas == 0) { // Parede invisível
                    data->playerPixelPos = data->playerLastPixelPos;
                    data->playerVelocity = (Vector2){0, 0};
                } else {
                    data->playerLapState = LAP_STATE_ENTERED_INCORRECTLY;
                }
            }
            break;
        case LAP_STATE_ENTERED_CORRECTLY:
            if (crossedExitCorrectly) data->playerLapState = LAP_STATE_EXITED_CORRECTLY;
            else if (crossedExitIncorrectly) data->playerLapState = LAP_STATE_AWAY; // Abortou, voltou
            break;
        case LAP_STATE_ENTERED_INCORRECTLY:
            if (crossedExitIncorrectly) data->playerLapState = LAP_STATE_EXITED_INCORRECTLY;
            else if (crossedEntryCorrectly) data->playerLapState = LAP_STATE_AWAY; // Abortou, voltou
            break;
        case LAP_STATE_EXITED_CORRECTLY:
            data->voltasConcluidas++;
            data->playerPathRecalculateTimerForRanking = 0.5f;
            printf("JOGADOR completou a volta %d!\n", data->voltasConcluidas);
            data->playerLapState = LAP_STATE_AWAY; // Reseta o estado
            break;
        case LAP_STATE_EXITED_INCORRECTLY:
            if (data->voltasConcluidas > 0) data->voltasConcluidas--;
            data->playerPathRecalculateTimerForRanking = 0.5f;
            printf("JOGADOR anulou uma volta! Agora tem %d\n", data->voltasConcluidas);
            data->playerLapState = LAP_STATE_AWAY; // Reseta o estado
            break;
    }

    // --- MÁQUINA DE ESTADOS PARA OS INIMIGOS ---
    for (int i = 0; i < data->numEnemies; i++)
    {
        prevTileX = (int)((data->enemyLastPixelPos[i].x + carWidth / 2) / data->tileSize);
        prevTileY = (int)((data->enemyLastPixelPos[i].y + carHeight / 2) / data->tileSize);
        currTileX = (int)((data->enemyPixelPos[i].x + carWidth / 2) / data->tileSize);
        currTileY = (int)((data->enemyPixelPos[i].y + carHeight / 2) / data->tileSize);

        crossedEntryCorrectly = false; crossedExitCorrectly = false;
        crossedEntryIncorrectly = false; crossedExitIncorrectly = false;

        if (data->finishLineIsVertical) {
            if (currTileY >= data->finishLineStart && currTileY <= data->finishLineEnd) {
                if (prevTileX == entryLineCoord && currTileX == data->finishLineTileCoord) crossedEntryCorrectly = true;
                if (prevTileX == data->finishLineTileCoord && currTileX == exitLineCoord) crossedExitCorrectly = true;
                if (prevTileX == incorrectEntryLine && currTileX == data->finishLineTileCoord) crossedEntryIncorrectly = true;
                if (prevTileX == data->finishLineTileCoord && currTileX == incorrectExitLine) crossedExitIncorrectly = true;
            }
        } else {
            if (currTileX >= data->finishLineStart && currTileX <= data->finishLineEnd) {
                if (prevTileY == entryLineCoord && currTileY == data->finishLineTileCoord) crossedEntryCorrectly = true;
                if (prevTileY == data->finishLineTileCoord && currTileY == exitLineCoord) crossedExitCorrectly = true;
                if (prevTileY == incorrectEntryLine && currTileY == data->finishLineTileCoord) crossedEntryIncorrectly = true;
                if (prevTileY == data->finishLineTileCoord && currTileY == incorrectExitLine) crossedExitIncorrectly = true;
            }
        }
        
        switch (data->enemyLapState[i])
        {
             case LAP_STATE_AWAY:
                if (crossedEntryCorrectly) data->enemyLapState[i] = LAP_STATE_ENTERED_CORRECTLY;
                else if (crossedEntryIncorrectly) {
                    if (data->enemyVoltasConcluidas[i] == 0) {
                        data->enemyPixelPos[i] = data->enemyLastPixelPos[i];
                        data->enemyVelocity[i] = (Vector2){0, 0};
                    } else {
                        data->enemyLapState[i] = LAP_STATE_ENTERED_INCORRECTLY;
                    }
                }
                break;
            case LAP_STATE_ENTERED_CORRECTLY:
                if (crossedExitCorrectly) data->enemyLapState[i] = LAP_STATE_EXITED_CORRECTLY;
                else if (crossedExitIncorrectly) data->enemyLapState[i] = LAP_STATE_AWAY;
                break;
            case LAP_STATE_ENTERED_INCORRECTLY:
                if (crossedExitIncorrectly) data->enemyLapState[i] = LAP_STATE_EXITED_INCORRECTLY;
                else if (crossedEntryCorrectly) data->enemyLapState[i] = LAP_STATE_AWAY;
                break;
            case LAP_STATE_EXITED_CORRECTLY:
                data->enemyVoltasConcluidas[i]++;
                data->enemyPathRecalculateTimer[i] = 0.5f;
                data->enemyLapState[i] = LAP_STATE_AWAY;
                break;
            case LAP_STATE_EXITED_INCORRECTLY:
                if (data->enemyVoltasConcluidas[i] > 0) data->enemyVoltasConcluidas[i]--;
                data->enemyPathRecalculateTimer[i] = 0.5f;
                data->enemyLapState[i] = LAP_STATE_AWAY;
                break;
        }
    }
}
