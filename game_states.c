#include "game_states.h"
#include "utils.h"
#include "map_loader.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

// --- INCLUDES DOS MÓDULOS DO JOGO ---
#include "player.h"
#include "enemy.h"
#include "collision.h"
#include "race_logic.h"
#include "ranking.h"

// --- FUNÇÕES DE EXIBIÇÃO (Mostrar/Desenhar) ---

void ShowMenu(bool gameStarded, GameData *data)
{
    ShowCenterText("== MENU PRINCIPAL ==", 50, 40, YELLOW, data->settings.screenWidth);
    ShowCenterText("Pressione N para Novo Jogo", 120, 28, RAYWHITE, data->settings.screenWidth);
    ShowCenterText("Pressione S para Salvar Jogo", 180, 28, RAYWHITE, data->settings.screenWidth);
    ShowCenterText("Pressione C para Carregar Jogo", 240, 28, RAYWHITE, data->settings.screenWidth);
    ShowCenterText("Pressione Q para Sair", 300, 28, RAYWHITE, data->settings.screenWidth);
    if (gameStarded)
        ShowCenterText("Pressione ENTER para Continuar Jogo", 360, 28, LIGHTGRAY, data->settings.screenWidth);
}

void ShowMap(GameData *data)
{
    ShowCenterText("== SELECIONE O MAPA ==", 50, 40, GREEN, data->settings.screenWidth);
    ShowCenterText("Mapa 1 (tecla 1)", 160, 28, RAYWHITE, data->settings.screenWidth);
    ShowCenterText("Mapa 2 (tecla 2)", 220, 28, RAYWHITE, data->settings.screenWidth);
    ShowCenterText("Pressione BACKSPACE para voltar", 300, 24, GRAY, data->settings.screenWidth);
}

void ShowGame(int currentMap, GameData *data)
{
    // Calcula o offset para centralizar o mapa na tela
    float mapTotalWidthPx = (float)data->map.mapWidth * data->map.tileSize;
    float mapTotalHeightPx = (float)data->map.mapHeight * data->map.tileSize;
    float offsetX = (data->settings.screenWidth - mapTotalWidthPx) / 2.0f;
    float offsetY = (data->settings.screenHeight - mapTotalHeightPx) / 2.0f;

    // Desenha o mapa
    for (int y = 0; y < data->map.mapHeight; y++)
    {
        for (int x = 0; x < data->map.mapWidth; x++)
        {
            Rectangle dRect = {offsetX + (float)x * data->map.tileSize, offsetY + (float)y * data->map.tileSize, data->map.tileSize, data->map.tileSize};
            char tileChar = data->map.map[y][x];
            Color tileColor = LIGHTGRAY; // Cor padrão da pista
            switch (tileChar)
            {
            case 'p':
                tileColor = BROWN;
                break;
            case 'L':
                tileColor = RAYWHITE;
                break;
            }
            DrawRectangleRec(dRect, tileColor);
            if (tileChar == 'L')
            { // Desenha 'X' na linha de chegada
                DrawLine((int)dRect.x, (int)dRect.y, (int)dRect.x + data->map.tileSize, (int)dRect.y + data->map.tileSize, BLACK);
                DrawLine((int)dRect.x, (int)dRect.y + data->map.tileSize, (int)dRect.x + data->map.tileSize, (int)dRect.y, BLACK);
            }
        }
    }

    // --- LÓGICA DE DESENHO DELEGADA PARA OS MÓDULOS ---
    DrawPlayer(data, offsetX, offsetY);
    DrawEnemies(data, offsetX, offsetY);

    // Desenha a UI (Vida, Voltas, etc.)
    char healthText[30];
    sprintf(healthText, "Vida: %d", data->player.health);
    DrawText(healthText, 10, data->settings.screenHeight - 30, 20, RAYWHITE);

    char lapsText[30];
    int lapsToDisplay = (data->player.lapsCompleted < 0) ? 0 : data->player.lapsCompleted;
    sprintf(lapsText, "Voltas: %d", lapsToDisplay);
    DrawText(lapsText, data->settings.screenWidth - MeasureText(lapsText, 20) - 10, data->settings.screenHeight - 30, 20, RAYWHITE);

    ShowCenterText("Pressione BACKSPACE para voltar ao menu", data->settings.screenHeight - 50, 24, GRAY, data->settings.screenWidth);

    // --- PAINEL DE RANKING COM LÓGICA DE BUSCA DE DADOS ---
    int participantCount = 1 + data->map.numEnemies;
    float boxWidth = 280;
    float boxPadding = 10.0f;
    float lineSpacing = 22.0f;
    float boxHeight = 25 + (participantCount * lineSpacing);
    float boxX = 10;
    float boxY = 10;

    DrawRectangleRec((Rectangle){boxX, boxY, boxWidth, boxHeight}, Fade(BLACK, 0.6f));
    DrawText("RANKING", boxX + boxPadding, boxY + 5, 20, YELLOW);

    for (int i = 0; i < participantCount; i++)
    {
        char nameText[50];
        char lapText[20];
        char participantName[20];

        Color textColor = RAYWHITE;
        int currentLaps = 0;

        // Define o nome e busca as voltas da fonte correta
        if (data->race.ranking[i].isPlayer) {
            sprintf(participantName, "JOGADOR");
            currentLaps = data->player.lapsCompleted;
            textColor = SKYBLUE; // Destaca o jogador
        } else {
            int enemyId = data->race.ranking[i].id; // O id corresponde ao índice no array de inimigos
            sprintf(participantName, "INIMIGO %d", enemyId + 1);
            currentLaps = data->enemies[enemyId].enemyVoltasConcluidas[enemyId];
        }

        // Formata o texto do nome e rank
        sprintf(nameText, "%d. %s", data->race.ranking[i].rank, participantName);

        // Formata o texto das voltas
        int lapsToShow = (currentLaps < 0) ? 0 : currentLaps;
        sprintf(lapText, "Volta: %d", lapsToShow);
        
        float textY = boxY + 30 + (i * lineSpacing);

        // Desenha o nome alinhado à esquerda
        DrawText(nameText, boxX + boxPadding, textY, 20, textColor);
        
        // Desenha as voltas alinhadas à direita
        int lapTextWidth = MeasureText(lapText, 20);
        DrawText(lapText, boxX + boxWidth - lapTextWidth - boxPadding, textY, 20, textColor);
    }
}

// --- FUNÇÕES DE ATUALIZAÇÃO (Lógica) ---

void RestartGame(GameData *data)
{
    float carWidth = data->map.tileSize * 0.8f;
    float carHeight = data->map.tileSize * 0.6f;

    // Reseta jogador
    data->player.pixelPos.x = (float)data->map.startPlayerPosition .x * data->map.tileSize + (data->map.tileSize - carWidth) / 2.0f;
    data->player.pixelPos.y = (float)data->map.startPlayerPosition .y * data->map.tileSize + (data->map.tileSize - carHeight) / 2.0f;
    data->player.rotation = 0.0f;
    data->player.velocity = (Vector2){0.0f, 0.0f};
    data->player.health = 100;
    data->player.lapsCompleted = 0;
    data->player.lapState = LAP_STATE_AWAY;
    data->player.pixelPos.x = (float)data->map.startPlayerPosition .x * data->map.tileSize + (data->map.tileSize - carWidth) / 2.0f;
    data->player.pixelPos.y = (float)data->map.startPlayerPosition .y * data->map.tileSize + (data->map.tileSize - carHeight) / 2.0f;
    data->player.rank = 0;

    data->race.ranking[0].isPlayer = true;
    data->race.ranking[0].id = -1;
    data->race.ranking[0].rank = 1; 

    // Reseta inimigos
    for (int i = 0; i < data->map.numEnemies; i++)
    {
        data->enemies[i].pixelPos[i].x = (float)data->map.startEnemyPosition[i].x * data->map.tileSize + (data->map.tileSize - carWidth) / 2.0f;
        data->enemies[i].pixelPos[i].y = (float)data->map.startEnemyPosition[i].y * data->map.tileSize + (data->map.tileSize - carHeight) / 2.0f;
        data->enemies[i].rotation[i] = 0.0f;
        data->enemies[i].velocity[i] = (Vector2){0.0f, 0.0f};
        data->enemies[i].speedMultiplier[i] = 0.5f + ((float)rand() / (float)RAND_MAX) * 0.5f;
        data->enemies[i].enemyVoltasConcluidas[i] = 0;
        data->enemies[i].lastPixelPos[i] = data->enemies[i].pixelPos[i];
        data->enemies[i].pathSize[i] = 0;
        data->enemies[i].currentPathIndex[i] = 0;
        data->enemies[i].pathRecalculateTimer[i] = 0.0f;
        data->enemies[i].enemyAIState[i] = AI_STATE_GOING_TO_PRE_FINISH;
        data->enemies[i].lapState[i] = LAP_STATE_AWAY;
        data->enemies[i].rank[i] = 0;
        data->race.ranking[i + 1].isPlayer = false;
        data->race.ranking[i + 1].id = i;
        data->race.ranking[i + 1].rank = i + 2;
    }

    // Reseta estado geral do jogo
    data->timers.isInvincible = false;
    data->timers.invincibilityTimer = 0.0f;
    data->timers.damageCooldownTimer = 0.5f;
    // --- NOVAS INICIALIZAÇÕES PARA O RANKING DO JOGADOR ---
    data->player.pathSizeForRanking = 0;
    data->player.pathRecalculateTimerForRanking = 0.0f; // Força o cálculo no primeiro frame
    data->player.currentPathIndexForRanking = 0;
    data->player.virtualState = AI_STATE_GOING_TO_POST_FINISH;

    AnalyzeFinishLine(data);

    data->player.lastPixelPos = data->player.pixelPos;
}

void RefreshMenu(GameScreen  *currentScreen, bool gameStarted, GameData *data)
{
    if (IsKeyPressed(KEY_N))
        *currentScreen = MAPA;
    else if (IsKeyPressed(KEY_S))
        printf("Salvar jogo (não implementado)\n");
    else if (IsKeyPressed(KEY_C))
        printf("Carregar jogo (não implementado)\n");
    else if (IsKeyPressed(KEY_Q))
        CloseWindow();
    else if (gameStarted && IsKeyPressed(KEY_ENTER))
        *currentScreen = JOGO;
}

void RefreshMap(GameScreen *currentScreen, int *currentMap, bool *gameStarted, GameData *data)
{
    int selectedMap = 0;
    if (IsKeyPressed(KEY_ONE))
        selectedMap = 1;
    else if (IsKeyPressed(KEY_TWO))
        selectedMap = 2;
    else if (IsKeyPressed(KEY_BACKSPACE))
    {
        *currentScreen = MENU;
        return;
    }

    if (selectedMap > 0)
    {
        *currentMap = selectedMap;
        char nomeArquivo[20];
        sprintf(nomeArquivo, "pista%d.txt", *currentMap);
        if (CarregarMapaDoArquivo(nomeArquivo, data))
        {
            *currentScreen = JOGO;
            *gameStarted = true;
            RestartGame(data);
        }
    }
}

void RefreshGame(GameScreen *currentScreen, GameData *data)
{
    float frameTime = GetFrameTime();

    // 1. Guarda o estado do frame anterior (essencial para a lógica de voltas)
    data->player.lastPixelPos = data->player.pixelPos;
    for (int i = 0; i < data->map.numEnemies; i++)
    {
        data->enemies[i].lastPixelPos[i] = data->enemies[i].pixelPos[i];
    }

    // --- LÓGICA DE ATUALIZAÇÃO DELEGADA PARA OS MÓDULOS ---
    RefreshPlayer(data);
    RefreshEnemies(data, frameTime);
    CheckAndResolveCarCollisions(data);
    RefreshLapLogic(data);
    RefreshRanking(data);

    // 2. Atualiza timers globais
    if (data->timers.isInvincible)
    {
        if ((data->timers.invincibilityTimer -= frameTime) <= 0.0f)
            data->timers.isInvincible = false;
    }
    if (data->timers.damageCooldownTimer > 0.0f)
        data->timers.damageCooldownTimer -= frameTime;

    // 3. Verifica condições de fim de jogo
    if (data->player.health <= 0)
    {
        *currentScreen = MENU;
        return;
    }

    // 4. Input global do estado de jogo
    if (IsKeyPressed(KEY_BACKSPACE))
    {
        *currentScreen = MENU;
    }
}

// --- FUNÇÕES AUXILIARES ---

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