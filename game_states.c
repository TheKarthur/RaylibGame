#include "game_states.h"
#include "utils.h"
#include "map_loader.h"
#include "player.h"
#include "enemy.h"
#include "collision.h"
#include "race_logic.h"
#include "ranking.h"
#include "items.h"
#include "map_renderer.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <raymath.h>
#include <float.h>
#include <astar.h>
#include <stdlib.h>
#include "save_load.h"

// --- FUNÇÃO AUXILIAR (para uso local em RestartGame) ---
static Position FindClosestFinishLineTileForSetup(Position startPos, GameData *data)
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

// --- FUNÇÕES DE EXIBIÇÃO (RENDERIZAÇÃO) ---

void ShowWinnerScreen(GameData *data)
{
    ShowCenterText("FIM DE JOGO!", 50, 60, GOLD, data->settings.screenWidth);
    ShowCenterText(data->winnerText, 120, 40, GREEN, data->settings.screenWidth);

    // --- PAINEL DE RANKING FINAL ---
    int participantCount = 1 + data->map.numEnemies;
    float boxWidth = 320;
    float boxPadding = 10.0f;
    float lineSpacing = 25.0f;
    int fontSize = 20;
    float boxHeight = 40 + (participantCount * lineSpacing);
    float boxX = (data->settings.screenWidth - boxWidth) / 2.0f;
    float boxY = 200;

    DrawText("CLASSIFICACAO FINAL", boxX + boxPadding, boxY + 10, fontSize, YELLOW);

    for (int i = 0; i < participantCount; i++)
    {
        char nameText[50], statusText[20], participantName[20];
        Color textColor = RAYWHITE;

        if (data->race.ranking[i].isPlayer)
        {
            sprintf(participantName, "JOGADOR");
            textColor = SKYBLUE;
            sprintf(statusText, "%d / %d Voltas", data->player.lapsCompleted, LAPS_TO_WIN);
        }
        else
        {
            int enemyId = data->race.ranking[i].id;
            if (enemyId < 0 || enemyId >= data->map.numEnemies)
                continue;
            sprintf(participantName, "INIMIGO %d", enemyId + 1);
            if (data->enemies[enemyId].active[enemyId])
            {
                sprintf(statusText, "%d / %d Voltas", data->enemies[enemyId].enemyLapsCompleted[enemyId], LAPS_TO_WIN);
            }
            else
            {
                sprintf(statusText, "Eliminado");
                textColor = RED;
            }
        }
        sprintf(nameText, "%d. %s", data->race.ranking[i].rank, participantName);
        float textY = boxY + 45 + (i * lineSpacing);
        DrawText(nameText, boxX + boxPadding, textY, fontSize, textColor);
        int statusTextWidth = MeasureText(statusText, fontSize);
        DrawText(statusText, boxX + boxWidth - statusTextWidth - boxPadding, textY, fontSize, textColor);
    }

    ShowCenterText("Pressione ENTER para voltar ao Menu Principal", boxY + boxHeight + 20, 24, LIGHTGRAY, data->settings.screenWidth);
}

void ShowPlayerEliminatedScreen(GameData *data)
{
    ShowCenterText("VOCE FOI ELIMINADO!", 150, 60, MAROON, data->settings.screenWidth);
    ShowCenterText("Pressione ENTER para voltar ao Menu Principal", 250, 28, RAYWHITE, data->settings.screenWidth);
}

void ShowMenu(bool gameStarded, GameData *data)
{
    ShowCenterText("== MENU PRINCIPAL ==", 50, 40, YELLOW, data->settings.screenWidth);
    ShowCenterText("Pressione N para Novo Jogo", 120, 28, RAYWHITE, data->settings.screenWidth);

    // Deixa a opção de Salvar cinza se não houver jogo em andamento
    Color saveColor = gameStarded ? RAYWHITE : GRAY;
    ShowCenterText("Pressione S para Salvar Jogo", 180, 28, saveColor, data->settings.screenWidth);

    ShowCenterText("Pressione C para Carregar Jogo", 240, 28, RAYWHITE, data->settings.screenWidth);
    ShowCenterText("Pressione Q para Sair", 300, 28, RAYWHITE, data->settings.screenWidth);

    if (gameStarded)
        ShowCenterText("Pressione ENTER para Continuar Jogo", 360, 28, LIME, data->settings.screenWidth);
}

void ShowMap(GameData *data)
{
    ShowCenterText("== SELECIONE O MAPA ==", 50, 40, GREEN, data->settings.screenWidth);

    if (data->availableMaps == 0)
    {
        ShowCenterText("Nenhum mapa (pistaN.txt) encontrado!", 180, 28, RED, data->settings.screenWidth);
    }
    else
    {
        int initialY = 160;
        int spacingY = 40;
        for (int i = 0; i < data->availableMaps; i++)
        {
            char mapText[16];
            sprintf(mapText, "MAPA %d", i + 1);

            // Destaca o mapa atualmente selecionado
            Color textColor = (i == data->selectedMapIndex) ? YELLOW : RAYWHITE;
            ShowCenterText(mapText, initialY + i * spacingY, 28, textColor, data->settings.screenWidth);
        }
    }

    ShowCenterText("Use as SETAS para navegar e ENTER para confirmar", data->settings.screenHeight - 80, 24, LIGHTGRAY, data->settings.screenWidth);
    ShowCenterText("Pressione BACKSPACE para voltar", data->settings.screenHeight - 50, 24, GRAY, data->settings.screenWidth);
}

void ShowGame(int currentMap, GameData *data)
{
    float mapTotalWidthPx = (float)data->map.mapWidth * data->map.tileSize;
    float mapTotalHeightPx = (float)data->map.mapHeight * data->map.tileSize;
    float offsetX = (data->settings.screenWidth - mapTotalWidthPx) / 2.0f;
    float offsetY = (data->settings.screenHeight - mapTotalHeightPx) / 2.0f;

    DrawMap(data, offsetX, offsetY);
    DrawItems(data, offsetX, offsetY);
    DrawPlayer(data, offsetX, offsetY);
    DrawEnemies(data, offsetX, offsetY);

    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (data->particles[i].active)
        {
            Color c = Fade(data->particles[i].color, data->particles[i].lifetime / 0.5f);
            DrawRectangle(offsetX + data->particles[i].pos.x, offsetY + data->particles[i].pos.y, 2, 2, c);
        }
    }

    // UI (Interface do Usuário)
    char itemText[30] = "Item: Nenhum";
    Color itemColor = GRAY;
    switch (data->player.currentItem)
    {
    case ITEM_GUN:
        sprintf(itemText, "Item: ARMA");
        itemColor = ORANGE;
        break;
    case ITEM_BOMB:
        sprintf(itemText, "Item: BOMBA");
        itemColor = MAROON;
        break;
    default:
        break;
    }
    if (data->player.hasShield)
    {
        DrawText("ESCUDO ATIVO", 10, data->settings.screenHeight - 80, 20, SKYBLUE);
    }
    DrawText(itemText, 10, data->settings.screenHeight - 55, 20, itemColor);
    ShowCenterText("Pressione BACKSPACE para voltar ao menu", data->settings.screenHeight - 50, 24, GRAY, data->settings.screenWidth);

    // --- PAINEL DE RANKING REFINADO ---
    int participantCount = 1 + data->map.numEnemies;
    float boxWidth = 220;
    float boxPadding = 8.0f;
    float lineSpacing = 20.0f;
    int fontSize = 18;
    float boxHeight = 25 + (participantCount * lineSpacing);
    float boxX = 10;
    float boxY = 10;

    DrawRectangleRec((Rectangle){boxX, boxY, boxWidth, boxHeight}, Fade(BLACK, 0.7f));
    DrawText("RANKING", boxX + boxPadding, boxY + 5, fontSize, YELLOW);

    for (int i = 0; i < participantCount; i++)
    {
        char nameText[50];
        char lapText[20];
        char participantName[20];
        Color textColor = RAYWHITE;
        int currentLaps = 0;

        if (data->race.ranking[i].isPlayer)
        {
            sprintf(participantName, "JOGADOR");
            currentLaps = data->player.lapsCompleted;
            textColor = SKYBLUE;
            int lapsToShow = (currentLaps < 0) ? 0 : currentLaps;
            sprintf(lapText, "%d / %d", lapsToShow, LAPS_TO_WIN);
        }
        else
        {
            int enemyId = data->race.ranking[i].id;
            if (enemyId < 0 || enemyId >= data->map.numEnemies)
                continue;

            sprintf(participantName, "INIMIGO %d", enemyId + 1);

            if (data->enemies[enemyId].active[enemyId])
            {
                currentLaps = data->enemies[enemyId].enemyLapsCompleted[enemyId];
                int lapsToShow = (currentLaps < 0) ? 0 : currentLaps;
                sprintf(lapText, "%d / %d", lapsToShow, LAPS_TO_WIN);
            }
            else
            {
                sprintf(lapText, "Eliminado");
                textColor = RED;
            }
        }
        sprintf(nameText, "%d. %s", data->race.ranking[i].rank, participantName);

        float textY = boxY + 30 + (i * lineSpacing);
        DrawText(nameText, boxX + boxPadding, textY, fontSize, textColor);
        int lapTextWidth = MeasureText(lapText, fontSize);
        DrawText(lapText, boxX + boxWidth - lapTextWidth - boxPadding, textY, fontSize, textColor);
    }
}

void ShowSaveLoadScreen(GameData *data, bool isSaving)
{
    if (isSaving)
    {
        ShowCenterText("== SALVAR JOGO ==", 50, 40, SKYBLUE, data->settings.screenWidth);
    }
    else
    {
        ShowCenterText("== CARREGAR JOGO ==", 50, 40, LIME, data->settings.screenWidth);
    }

    int initialY = 160;
    int spacingY = 50;
    for (int i = 1; i <= NUM_SAVE_SLOTS; i++)
    {
        char slotText[32];
        char statusText[16];
        Color textColor = (i - 1 == data->saveLoadSlotIndex) ? YELLOW : RAYWHITE;

        if (SaveSlotExists(i))
        {
            sprintf(statusText, "(Ocupado)");
        }
        else
        {
            sprintf(statusText, "(Vazio)");
            // Não deixa selecionar um slot vazio para carregar
            if (!isSaving)
                textColor = GRAY;
        }

        sprintf(slotText, "SLOT %d %s", i, statusText);
        ShowCenterText(slotText, initialY + (i - 1) * spacingY, 28, textColor, data->settings.screenWidth);
    }

    ShowCenterText("Use as SETAS para navegar e ENTER para confirmar", data->settings.screenHeight - 80, 24, LIGHTGRAY, data->settings.screenWidth);
    ShowCenterText("Pressione BACKSPACE para voltar", data->settings.screenHeight - 50, 24, GRAY, data->settings.screenWidth);
}

void ShowCountdown(int currentMap, GameData *data)
{
    // 1. Desenha o estado normal do jogo (pista, carros parados) como fundo
    ShowGame(currentMap, data);

    // 2. Desenha uma sobreposição escura para focar na contagem
    DrawRectangle(0, 0, data->settings.screenWidth, data->settings.screenHeight, Fade(BLACK, 0.7f));

    // 3. Mostra a mensagem da contagem (3, 2, 1, GO!) no centro
    ShowCenterText(data->countdownMessage, data->settings.screenHeight / 2 - 60, 120, RAYWHITE, data->settings.screenWidth);
}
// --- FUNÇÕES DE LÓGICA (ATUALIZAÇÃO) ---

void RestartGame(GameData *data)
{
    float carWidth = data->map.tileSize * 0.8f;
    float carHeight = data->map.tileSize * 0.6f;

    // Analisa a row de chegada primeiro, pois é necessário para o cálculo do caminho
    AnalyzeFinishLine(data);

    // --- Reset e Orientação do Jogador ---
    data->player.pixelPos.x = (float)data->map.startPlayerPosition.x * data->map.tileSize + (data->map.tileSize - carWidth) / 2.0f;
    data->player.pixelPos.y = (float)data->map.startPlayerPosition.y * data->map.tileSize + (data->map.tileSize - carHeight) / 2.0f;
    data->player.velocity = (Vector2){0.0f, 0.0f};
    data->player.lapsCompleted = 0;
    data->player.lapState = LAP_STATE_AWAY;
    data->player.rank = 0;
    data->player.health = 100;
    data->player.currentItem = ITEM_NONE;
    data->player.hasShield = false;
    data->player.lastPixelPos = data->player.pixelPos;
    data->player.rotation = 0.0f; // Rotação padrão inicial

    // <-- INÍCIO DA LÓGICA DE ORIENTAÇÃO PARA O JOGADOR -->
    Position playerStartTile = data->map.startPlayerPosition;
    Position closestFinishTile = FindClosestFinishLineTileForSetup(playerStartTile, data);
    if (closestFinishTile.x != -1)
    {
        int direction = data->race.correctCrossingIsPositive ? -1 : 1;
        Position preFinishGate = data->race.finishLineIsVertical ? (Position){closestFinishTile.x + direction * AI_GATE_DISTANCE, closestFinishTile.y} : (Position){closestFinishTile.x, closestFinishTile.y + direction * AI_GATE_DISTANCE};

        Position path[MAX_PATH_LENGTH];
        int pathSize = 0;
        if (FindPath(playerStartTile, preFinishGate, data, -1, path, &pathSize) && pathSize > 1)
        {
            Position nextTile = path[1];
            float angleRad = atan2f((float)nextTile.y - playerStartTile.y, (float)nextTile.x - playerStartTile.x);
            data->player.rotation = angleRad * RAD2DEG;
        }
    }
    // <-- FIM DA LÓGICA DE ORIENTAÇÃO -->

    // --- Reset e Orientação dos Inimigos ---
    for (int i = 0; i < data->map.numEnemies; i++)
    {
        data->enemies[i].pixelPos[i].x = (float)data->map.startEnemyPosition[i].x * data->map.tileSize + (data->map.tileSize - carWidth) / 2.0f;
        data->enemies[i].pixelPos[i].y = (float)data->map.startEnemyPosition[i].y * data->map.tileSize + (data->map.tileSize - carHeight) / 2.0f;
        data->enemies[i].velocity[i] = (Vector2){0.0f, 0.0f};
        data->enemies[i].speedMultiplier[i] = 0.5f + ((float)rand() / (float)RAND_MAX) * 0.5f;
        data->enemies[i].enemyLapsCompleted[i] = 0;
        data->enemies[i].lapState[i] = LAP_STATE_AWAY;
        data->enemies[i].rank[i] = 0;
        data->enemies[i].health[i] = 100;
        data->enemies[i].currentItem[i] = ITEM_NONE;
        data->enemies[i].hasShield[i] = false;
        data->enemies[i].active[i] = true;
        data->enemies[i].lastPixelPos[i] = data->enemies[i].pixelPos[i];
        data->enemies[i].pathSize[i] = 0;
        data->enemies[i].currentPathIndex[i] = 0;
        data->enemies[i].pathRecalculateTimer[i] = 0.0f;
        data->enemies[i].enemyAIState[i] = AI_STATE_GOING_TO_PRE_FINISH;
        data->enemies[i].rotation[i] = 0.0f; // Rotação padrão inicial

        // <-- INÍCIO DA LÓGICA DE ORIENTAÇÃO PARA OS INIMIGOS -->
        Position enemyStartTile = data->map.startEnemyPosition[i];
        closestFinishTile = FindClosestFinishLineTileForSetup(enemyStartTile, data);
        if (closestFinishTile.x != -1)
        {
            int direction = data->race.correctCrossingIsPositive ? -1 : 1;
            Position preFinishGate = data->race.finishLineIsVertical ? (Position){closestFinishTile.x + direction * AI_GATE_DISTANCE, closestFinishTile.y} : (Position){closestFinishTile.x, closestFinishTile.y + direction * AI_GATE_DISTANCE};

            Position path[MAX_PATH_LENGTH];
            int pathSize = 0;
            if (FindPath(enemyStartTile, preFinishGate, data, i, path, &pathSize) && pathSize > 1)
            {
                Position nextTile = path[1];
                float angleRad = atan2f((float)nextTile.y - enemyStartTile.y, (float)nextTile.x - enemyStartTile.x);
                data->enemies[i].rotation[i] = angleRad * RAD2DEG;
            }
        }
        // <-- FIM DA LÓGICA DE ORIENTAÇÃO -->
    }

    // Limpa os arrays de objetos dinâmicos
    for (int i = 0; i < MAX_PROJECTILES; i++)
    {
        data->projectiles[i].active = false;
    }
    for (int i = 0; i < MAX_BOMBS; i++)
    {
        data->bombs[i].active = false;
    }
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        data->particles[i].active = false;
    }

    data->timers.damageCooldownTimer = 0.5f;
    InitializeItemBoxes(data);
    data->countdownTimer = 3.99f;
    data->isCountingDown = true;
    strcpy(data->countdownMessage, "3");
}

void RefreshMenu(GameScreen *currentScreen, bool gameStarted, GameData *data)
{
    if (IsKeyPressed(KEY_N))
        *currentScreen = MAPA;
    else if (IsKeyPressed(KEY_Q))
        CloseWindow();
    else if (gameStarted && IsKeyPressed(KEY_ENTER))
    {
        *currentScreen = COUNTDOWN;
        data->countdownTimer = 3.99f; // Inicia o contador
        data->isCountingDown = true;
    }
    else if (gameStarted && IsKeyPressed(KEY_S))
    {
        data->saveLoadSlotIndex = 0; // Reseta o índice do menu
        *currentScreen = SAVE_GAME;
    }
    else if (IsKeyPressed(KEY_C))
    {
        data->saveLoadSlotIndex = 0; // Reseta o índice do menu
        *currentScreen = LOAD_GAME;
    }
}

void RefreshMap(GameScreen *currentScreen, int *currentMap, bool *gameStarted, GameData *data)
{
    // Navegação no menu de mapas
    if (IsKeyPressed(KEY_DOWN))
    {
        data->selectedMapIndex++;
        if (data->selectedMapIndex >= data->availableMaps)
        {
            data->selectedMapIndex = 0; // Volta para o início
        }
    }
    else if (IsKeyPressed(KEY_UP))
    {
        data->selectedMapIndex--;
        if (data->selectedMapIndex < 0)
        {
            data->selectedMapIndex = data->availableMaps - 1; // Vai para o final
        }
    }

    // Voltar para o menu principal
    if (IsKeyPressed(KEY_BACKSPACE))
    {
        *currentScreen = MENU;
        return;
    }

    // Selecionar o mapa
    if (IsKeyPressed(KEY_ENTER) && data->availableMaps > 0)
    {
        *currentMap = data->selectedMapIndex + 1; // O índice é 0-based, os arquivos são 1-based
        char filename[50];
        sprintf(filename, "assets/maps/pista%d.txt", *currentMap);

        if (LoadMapFromFile(filename, data))
        {
            *currentScreen = COUNTDOWN;
            *gameStarted = true;
            RestartGame(data);
        }
    }
}

void RefreshCountdown(GameScreen *currentScreen, GameData *data)
{
    float frameTime = GetFrameTime();
    data->countdownTimer -= frameTime;

    if (data->countdownTimer > 3.0f)
        strcpy(data->countdownMessage, "3");
    else if (data->countdownTimer > 2.0f)
        strcpy(data->countdownMessage, "2");
    else if (data->countdownTimer > 1.0f)
        strcpy(data->countdownMessage, "1");
    else if (data->countdownTimer > 0.0f)
        strcpy(data->countdownMessage, "GO!!!");
    else
    {
        // Ao final da contagem, realmente começa o jogo
        data->isCountingDown = false;
        *currentScreen = JOGO;
    }
}

void RefreshGame(GameScreen *currentScreen, GameData *data)
{
    // Se estiver em contagem regressiva, não atualiza a lógica do jogo
    if (data->isCountingDown)
        return;

    float frameTime = GetFrameTime();

    data->player.lastPixelPos = data->player.pixelPos;
    for (int i = 0; i < data->map.numEnemies; i++)
    {
        if (data->enemies[i].active[i])
            data->enemies[i].lastPixelPos[i] = data->enemies[i].pixelPos[i];
    }

    RefreshPlayer(data);
    RefreshEnemies(data, frameTime);
    RefreshLapLogic(data);
    RefreshRanking(data);
    RefreshItems(data);

    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (data->particles[i].active)
        {
            data->particles[i].pos = Vector2Add(data->particles[i].pos, Vector2Scale(data->particles[i].velocity, frameTime));
            data->particles[i].lifetime -= frameTime;
            if (data->particles[i].lifetime <= 0)
                data->particles[i].active = false;
        }
    }

    CheckAndResolveCarCollisions(data);
    CheckCollisionsWithItemBoxes(data);
    CheckCollisionsWithProjectiles(data);
    CheckCollisionsWithBombs(data);

    if (data->timers.damageCooldownTimer > 0.0f)
        data->timers.damageCooldownTimer -= frameTime;

    if (data->player.lapsCompleted >= LAPS_TO_WIN)
    {
        sprintf(data->winnerText, "O JOGADOR VENCEU!");
        *currentScreen = WINNER;
        return;
    }
    for (int i = 0; i < data->map.numEnemies; i++)
    {
        if (data->enemies[i].active[i] && data->enemies[i].enemyLapsCompleted[i] >= LAPS_TO_WIN)
        {
            sprintf(data->winnerText, "O INIMIGO %d VENCEU!", i + 1);
            *currentScreen = WINNER;
            return;
        }
    }

    if (data->player.health <= 0)
    {
        *currentScreen = PLAYER_ELIMINATED;
        return;
    }
    if (IsKeyPressed(KEY_BACKSPACE))
    {
        *currentScreen = MENU;
    }
}

void RefreshSaveLoadScreen(GameScreen *currentScreen, bool *gameStarted, GameData *data, bool isSaving)
{
    if (IsKeyPressed(KEY_DOWN))
        data->saveLoadSlotIndex = (data->saveLoadSlotIndex + 1) % NUM_SAVE_SLOTS;
    else if (IsKeyPressed(KEY_UP))
        data->saveLoadSlotIndex = (data->saveLoadSlotIndex - 1 + NUM_SAVE_SLOTS) % NUM_SAVE_SLOTS;

    if (IsKeyPressed(KEY_BACKSPACE))
        *currentScreen = MENU;

    if (IsKeyPressed(KEY_ENTER))
    {
        int selectedSlot = data->saveLoadSlotIndex + 1;
        if (isSaving)
        {
            SaveGame(data, selectedSlot);
            *currentScreen = MENU;
        }
        else
        {
            if (SaveSlotExists(selectedSlot))
            {
                if (LoadGame(data, selectedSlot))
                {
                    *currentScreen = COUNTDOWN; // Inicia a contagem ao carregar
                    *gameStarted = true;
                    data->countdownTimer = 3.99f;
                    data->isCountingDown = true;
                }
            }
        }
    }
}

bool CheckCollisionWithMapWalls(Rectangle rect, GameData *data)
{
    int startX = (int)floorf(rect.x / data->map.tileSize);
    int endX = (int)floorf((rect.x + rect.width - 0.001f) / data->map.tileSize);
    int startY = (int)floorf(rect.y / data->map.tileSize);
    int endY = (int)floorf((rect.y + rect.height - 0.001f) / data->map.tileSize);

    for (int y = startY; y <= endY; y++)
    {
        for (int x = startX; x <= endX; x++)
        {
            if (x < 0 || x >= data->map.mapWidth || y < 0 || y >= data->map.mapHeight)
                continue;

            if (data->map.map[y][x] == 'p')
            {
                Rectangle wallRect = {(float)x * data->map.tileSize, (float)y * data->map.tileSize, data->map.tileSize, data->map.tileSize};
                if (CheckCollisionRecs(rect, wallRect))
                    return true;
            }
        }
    }
    return false;
}