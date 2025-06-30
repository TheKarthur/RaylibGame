#include "race_logic.h"
#include <stdio.h>
#include <raymath.h> // Adicionado para Vector2Distance
#include <float.h>   // <-- CORREÇÃO: Include adicionado para FLT_MAX

void AnalyzeFinishLine(GameData *data)
{
    Position finishLineTiles[MAX_MAP_WIDTH * MAX_MAP_HEIGHT];
    int finishLineCount = 0;
    for (int y = 0; y < data->map.mapHeight; y++)
    {
        for (int x = 0; x < data->map.mapWidth; x++)
        {
            if (data->map.map[y][x] == 'L')
            {
                if (finishLineCount < MAX_MAP_WIDTH * MAX_MAP_HEIGHT)
                {
                    finishLineTiles[finishLineCount++] = (Position){x, y};
                }
            }
        }
    }

    if (finishLineCount > 0)
    {
        bool isVertical = (finishLineCount > 1 && finishLineTiles[1].x == finishLineTiles[0].x);
        data->race.finishLineIsVertical = isVertical;

        if (isVertical)
        {
            data->race.finishLineTileCoord = finishLineTiles[0].x;
            int minY = finishLineTiles[0].y, maxY = finishLineTiles[0].y;
            for (int i = 1; i < finishLineCount; i++)
            {
                if (finishLineTiles[i].y < minY)
                    minY = finishLineTiles[i].y;
                if (finishLineTiles[i].y > maxY)
                    maxY = finishLineTiles[i].y;
            }
            data->race.finishLineStart = minY;
            data->race.finishLineEnd = maxY;
            // Mantendo a sua lógica original para definir a direção
            data->race.correctCrossingIsPositive = (data->map.startPlayerPosition.x > data->race.finishLineTileCoord);
        }
        else // Horizontal
        {
            data->race.finishLineTileCoord = finishLineTiles[0].y;
            int minX = finishLineTiles[0].x, maxX = finishLineTiles[0].x;
            for (int i = 1; i < finishLineCount; i++)
            {
                if (finishLineTiles[i].x < minX)
                    minX = finishLineTiles[i].x;
                if (finishLineTiles[i].x > maxX)
                    maxX = finishLineTiles[i].x;
            }
            data->race.finishLineStart = minX;
            data->race.finishLineEnd = maxX;
            // Mantendo a sua lógica original para definir a direção
            data->race.correctCrossingIsPositive = (data->map.startPlayerPosition.y > data->race.finishLineTileCoord);
        }
    }
    else
    {
        data->race.finishLineTileCoord = -1;
    }
}

void RefreshLapLogic(GameData *data)
{
    if (data->race.finishLineTileCoord == -1)
        return;
    float carWidth = data->map.tileSize * 0.8f;
    float carHeight = data->map.tileSize * 0.6f;

    // Define as "rows de gatilho" de entrada e saída
    int entryLineCoord = data->race.finishLineIsVertical ? data->race.finishLineTileCoord - 1 : data->race.finishLineTileCoord - 1;
    int exitLineCoord = data->race.finishLineIsVertical ? data->race.finishLineTileCoord + 1 : data->race.finishLineTileCoord + 1;
    if (!data->race.correctCrossingIsPositive)
    {
        int temp = entryLineCoord;
        entryLineCoord = exitLineCoord;
        exitLineCoord = temp;
    }
    int incorrectEntryLine = exitLineCoord;
    int incorrectExitLine = entryLineCoord;

    // --- MÁQUINA DE ESTADOS PARA O JOGADOR ---
    int prevTileX = (int)((data->player.lastPixelPos.x + carWidth / 2) / data->map.tileSize);
    int prevTileY = (int)((data->player.lastPixelPos.y + carHeight / 2) / data->map.tileSize);
    int currTileX = (int)((data->player.pixelPos.x + carWidth / 2) / data->map.tileSize);
    int currTileY = (int)((data->player.pixelPos.y + carHeight / 2) / data->map.tileSize);

    // Detecta os quatro eventos de travessia possíveis
    bool crossedEntryCorrectly = false, crossedExitCorrectly = false;
    bool crossedEntryIncorrectly = false, crossedExitIncorrectly = false;

    if (data->race.finishLineIsVertical)
    {
        if (currTileY >= data->race.finishLineStart && currTileY <= data->race.finishLineEnd)
        {
            if (prevTileX == entryLineCoord && currTileX == data->race.finishLineTileCoord)
                crossedEntryCorrectly = true;
            if (prevTileX == data->race.finishLineTileCoord && currTileX == exitLineCoord)
                crossedExitCorrectly = true;
            if (prevTileX == incorrectEntryLine && currTileX == data->race.finishLineTileCoord)
                crossedEntryIncorrectly = true;
            if (prevTileX == data->race.finishLineTileCoord && currTileX == incorrectExitLine)
                crossedExitIncorrectly = true;
        }
    }
    else
    { // Horizontal
        if (currTileX >= data->race.finishLineStart && currTileX <= data->race.finishLineEnd)
        {
            if (prevTileY == entryLineCoord && currTileY == data->race.finishLineTileCoord)
                crossedEntryCorrectly = true;
            if (prevTileY == data->race.finishLineTileCoord && currTileY == exitLineCoord)
                crossedExitCorrectly = true;
            if (prevTileY == incorrectEntryLine && currTileY == data->race.finishLineTileCoord)
                crossedEntryIncorrectly = true;
            if (prevTileY == data->race.finishLineTileCoord && currTileY == incorrectExitLine)
                crossedExitIncorrectly = true;
        }
    }

    // Processa as transições de estado
    switch (data->player.lapState)
    {
    case LAP_STATE_AWAY:
        if (crossedEntryCorrectly)
            data->player.lapState = LAP_STATE_ENTERED_CORRECTLY;
        else if (crossedEntryIncorrectly)
        {
            if (data->player.lapsCompleted == 0)
            { // Parede invisível
                data->player.pixelPos = data->player.lastPixelPos;
                data->player.velocity = (Vector2){0, 0};
            }
            else
            {
                data->player.lapState = LAP_STATE_ENTERED_INCORRECTLY;
            }
        }
        break;
    case LAP_STATE_ENTERED_CORRECTLY:
        if (crossedExitCorrectly)
            data->player.lapState = LAP_STATE_EXITED_CORRECTLY;
        else if (crossedExitIncorrectly)
            data->player.lapState = LAP_STATE_AWAY; // Abortou, voltou
        break;
    case LAP_STATE_ENTERED_INCORRECTLY:
        if (crossedExitIncorrectly)
            data->player.lapState = LAP_STATE_EXITED_INCORRECTLY;
        else if (crossedEntryCorrectly)
            data->player.lapState = LAP_STATE_AWAY; // Abortou, voltou
        break;
    case LAP_STATE_EXITED_CORRECTLY:
        data->player.lapsCompleted++;
        data->player.pathRecalculateTimerForRanking = 0.5f;
        printf("JOGADOR completou a volta %d!\n", data->player.lapsCompleted);
        data->player.lapState = LAP_STATE_AWAY; // Reseta o estado
        break;
    case LAP_STATE_EXITED_INCORRECTLY:
        if (data->player.lapsCompleted > 0)
            data->player.lapsCompleted--;
        data->player.pathRecalculateTimerForRanking = 0.5f;
        printf("JOGADOR anulou uma volta! Agora tem %d\n", data->player.lapsCompleted);
        data->player.lapState = LAP_STATE_AWAY; // Reseta o estado
        break;
    }

    // --- MÁQUINA DE ESTADOS PARA OS INIMIGOS ---
    for (int i = 0; i < data->map.numEnemies; i++)
    {
        prevTileX = (int)((data->enemies[i].lastPixelPos[i].x + carWidth / 2) / data->map.tileSize);
        prevTileY = (int)((data->enemies[i].lastPixelPos[i].y + carHeight / 2) / data->map.tileSize);
        currTileX = (int)((data->enemies[i].pixelPos[i].x + carWidth / 2) / data->map.tileSize);
        currTileY = (int)((data->enemies[i].pixelPos[i].y + carHeight / 2) / data->map.tileSize);

        crossedEntryCorrectly = false;
        crossedExitCorrectly = false;
        crossedEntryIncorrectly = false;
        crossedExitIncorrectly = false;

        if (data->race.finishLineIsVertical)
        {
            if (currTileY >= data->race.finishLineStart && currTileY <= data->race.finishLineEnd)
            {
                if (prevTileX == entryLineCoord && currTileX == data->race.finishLineTileCoord)
                    crossedEntryCorrectly = true;
                if (prevTileX == data->race.finishLineTileCoord && currTileX == exitLineCoord)
                    crossedExitCorrectly = true;
                if (prevTileX == incorrectEntryLine && currTileX == data->race.finishLineTileCoord)
                    crossedEntryIncorrectly = true;
                if (prevTileX == data->race.finishLineTileCoord && currTileX == incorrectExitLine)
                    crossedExitIncorrectly = true;
            }
        }
        else
        {
            if (currTileX >= data->race.finishLineStart && currTileX <= data->race.finishLineEnd)
            {
                if (prevTileY == entryLineCoord && currTileY == data->race.finishLineTileCoord)
                    crossedEntryCorrectly = true;
                if (prevTileY == data->race.finishLineTileCoord && currTileY == exitLineCoord)
                    crossedExitCorrectly = true;
                if (prevTileY == incorrectEntryLine && currTileY == data->race.finishLineTileCoord)
                    crossedEntryIncorrectly = true;
                if (prevTileY == data->race.finishLineTileCoord && currTileY == incorrectExitLine)
                    crossedExitIncorrectly = true;
            }
        }

        switch (data->enemies[i].lapState[i])
        {
        case LAP_STATE_AWAY:
            if (crossedEntryCorrectly)
                data->enemies[i].lapState[i] = LAP_STATE_ENTERED_CORRECTLY;
            else if (crossedEntryIncorrectly)
            {
                if (data->enemies[i].enemyLapsCompleted[i] == 0)
                {
                    data->enemies[i].pixelPos[i] = data->enemies[i].lastPixelPos[i];
                    data->enemies[i].velocity[i] = (Vector2){0, 0};
                }
                else
                {
                    data->enemies[i].lapState[i] = LAP_STATE_ENTERED_INCORRECTLY;
                }
            }
            break;
        case LAP_STATE_ENTERED_CORRECTLY:
            if (crossedExitCorrectly)
                data->enemies[i].lapState[i] = LAP_STATE_EXITED_CORRECTLY;
            else if (crossedExitIncorrectly)
                data->enemies[i].lapState[i] = LAP_STATE_AWAY;
            break;
        case LAP_STATE_ENTERED_INCORRECTLY:
            if (crossedExitIncorrectly)
                data->enemies[i].lapState[i] = LAP_STATE_EXITED_INCORRECTLY;
            else if (crossedEntryCorrectly)
                data->enemies[i].lapState[i] = LAP_STATE_AWAY;
            break;
        case LAP_STATE_EXITED_CORRECTLY:
            data->enemies[i].enemyLapsCompleted[i]++;
            data->enemies[i].pathRecalculateTimer[i] = 0.5f;
            data->enemies[i].lapState[i] = LAP_STATE_AWAY;
            break;
        case LAP_STATE_EXITED_INCORRECTLY:
            if (data->enemies[i].enemyLapsCompleted[i] > 0)
                data->enemies[i].enemyLapsCompleted[i]--;
            data->enemies[i].pathRecalculateTimer[i] = 0.5f;
            data->enemies[i].lapState[i] = LAP_STATE_AWAY;
            break;
        }
    }
}
