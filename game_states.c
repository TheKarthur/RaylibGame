#include "game_states.h"
#include "utils.h"
#include "map_loader.h"
#include "game_data.h"
#include "types.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <float.h> // Para FLT_MAX
#include "astar.h"

// --- FUNÇÕES AUXILIARES PARA A IA ---
static float Heuristic(Posicao a, Posicao b)
{
    return (float)(abs(a.x - b.x) + abs(a.y - b.y));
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
            Posicao finishTile = {x, y};
            float distance = Heuristic(startPos, finishTile);
            if (distance < minDistance)
            {
                minDistance = distance;
                closestTile = finishTile;
            }
        }
    }
    else
    {
        int y = data->finishLineTileCoord;
        for (int x = data->finishLineStart; x <= data->finishLineEnd; x++)
        {
            Posicao finishTile = {x, y};
            float distance = Heuristic(startPos, finishTile);
            if (distance < minDistance)
            {
                minDistance = distance;
                closestTile = finishTile;
            }
        }
    }
    return closestTile;
}

// --- FUNÇÕES DE EXIBIÇÃO (Não alteradas) ---
void MostrarMenu(bool jogoIniciado, GameData *data)
{
    MostrarTextoCentral("== MENU PRINCIPAL ==", 50, 40, YELLOW, data->screenWidth);
    MostrarTextoCentral("Pressione N para Novo Jogo", 120, 28, RAYWHITE, data->screenWidth);
    MostrarTextoCentral("Pressione S para Salvar Jogo", 180, 28, RAYWHITE, data->screenWidth);
    MostrarTextoCentral("Pressione C para Carregar Jogo", 240, 28, RAYWHITE, data->screenWidth);
    MostrarTextoCentral("Pressione Q para Sair", 300, 28, RAYWHITE, data->screenWidth);
    if (jogoIniciado)
        MostrarTextoCentral("Pressione ENTER para Continuar Jogo", 360, 28, LIGHTGRAY, data->screenWidth);
}

void MostrarMapa(GameData *data)
{
    MostrarTextoCentral("== SELECIONE O MAPA ==", 50, 40, GREEN, data->screenWidth);
    MostrarTextoCentral("Mapa 1 (tecla 1)", 160, 28, RAYWHITE, data->screenWidth);
    MostrarTextoCentral("Mapa 2 (tecla 2)", 220, 28, RAYWHITE, data->screenWidth);
    MostrarTextoCentral("Pressione BACKSPACE para voltar", 300, 24, GRAY, data->screenWidth);
}

void MostrarJogo(int mapaAtual, GameData *data)
{
    float mapaTotalLarguraPx = (float)data->mapWidth * TILE_SIZE;
    float mapaTotalAlturaPx = (float)data->mapHeight * TILE_SIZE;
    float offsetX = (data->screenWidth - mapaTotalLarguraPx) / 2.0f;
    float offsetY = (data->screenHeight - mapaTotalAlturaPx) / 2.0f;
    for (int y = 0; y < data->mapHeight; y++)
    {
        for (int x = 0; x < data->mapWidth; x++)
        {
            Rectangle dRect = {offsetX + (float)x * TILE_SIZE, offsetY + (float)y * TILE_SIZE, TILE_SIZE, TILE_SIZE};
            char tileChar = data->map[y][x];
            Color tileColor = LIGHTGRAY;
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
            {
                DrawLine((int)dRect.x, (int)dRect.y, (int)dRect.x + TILE_SIZE, (int)dRect.y + TILE_SIZE, BLACK);
                DrawLine((int)dRect.x, (int)dRect.y + TILE_SIZE, (int)dRect.x + TILE_SIZE, (int)dRect.y, BLACK);
            }
        }
    }
    float carWidth = TILE_SIZE * 0.8f;
    float carHeight = TILE_SIZE * 0.6f;
    Vector2 playerOrigin = {carWidth / 2.0f, carHeight / 2.0f};
    Rectangle pDrawRect = {offsetX + data->playerPixelPos.x + playerOrigin.x, offsetY + data->playerPixelPos.y + playerOrigin.y, carWidth, carHeight};
    Color pColor = RED;
    if (data->isInvincible)
        pColor.a = (unsigned char)(fabsf(sinf(data->invincibilityTimer * 20.0f)) * 255);
    DrawRectanglePro(pDrawRect, playerOrigin, data->playerRotation, pColor);
    for (int i = 0; i < data->numEnemies; i++)
    {
        Vector2 enemyOrigin = {carWidth / 2.0f, carHeight / 2.0f};
        Rectangle eDrawRect = {offsetX + data->enemyPixelPos[i].x + enemyOrigin.x, offsetY + data->enemyPixelPos[i].y + enemyOrigin.y, carWidth, carHeight};
        DrawRectanglePro(eDrawRect, enemyOrigin, data->enemyRotation[i], GREEN);
    }
    if (data->debugMode)
    {
        DrawRectangleLines(offsetX + data->playerPixelPos.x, offsetY + data->playerPixelPos.y, carWidth, carHeight, BLUE);
        for (int i = 0; i < data->numEnemies; i++)
        {
            DrawRectangleLines(offsetX + data->enemyPixelPos[i].x, offsetY + data->enemyPixelPos[i].y, carWidth, carHeight, WHITE);
        }
    }
    char vidaText[30];
    sprintf(vidaText, "Vida: %d", data->vidaJogador);
    DrawText(vidaText, 10, data->screenHeight - 30, 20, RAYWHITE);
    char voltasText[30];
    sprintf(voltasText, "Voltas: %d", data->voltasConcluidas);
    DrawText(voltasText, data->screenWidth - MeasureText(voltasText, 20) - 10, data->screenHeight - 30, 20, RAYWHITE);
    MostrarTextoCentral("Pressione BACKSPACE para voltar ao menu", data->screenHeight - 50, 24, GRAY, data->screenWidth);
}

// --- FUNÇÕES DE ATUALIZAÇÃO ---

void ReiniciarJogo(GameData *data)
{
    float carWidth = TILE_SIZE * 0.8f;
    float carHeight = TILE_SIZE * 0.6f;
    data->playerPixelPos.x = (float)data->posJogadorInicial.x * TILE_SIZE + (TILE_SIZE - carWidth) / 2.0f;
    data->playerPixelPos.y = (float)data->posJogadorInicial.y * TILE_SIZE + (TILE_SIZE - carHeight) / 2.0f;
    data->playerRotation = 0.0f;
    data->playerVelocity = (Vector2){0.0f, 0.0f};

    for (int i = 0; i < data->numEnemies; i++)
    {
        data->enemyPixelPos[i].x = (float)data->posInimigoInicial[i].x * TILE_SIZE + (TILE_SIZE - carWidth) / 2.0f;
        data->enemyPixelPos[i].y = (float)data->posInimigoInicial[i].y * TILE_SIZE + (TILE_SIZE - carHeight) / 2.0f;
        data->enemyRotation[i] = 0.0f;
        data->enemyVelocity[i] = (Vector2){0.0f, 0.0f};
        data->enemySpeedMultiplier[i] = 0.5f + ((float)rand() / (float)RAND_MAX) * 0.5f;

        data->enemyVoltasConcluidas[i] = 0;
        data->enemyLastPixelPos[i] = data->enemyPixelPos[i];

        // Inicializa os dados da IA A*
        data->enemyPathSize[i] = 0;
        data->enemyCurrentPathIndex[i] = 0;
        data->enemyPathRecalculateTimer[i] = 0.0f;

        // Define o estado inicial da IA para a Fase 1
        data->enemyAIState[i] = AI_STATE_GOING_TO_PRE_FINISH;
    }
    data->playerMovingForward = false;
    data->playerMovingBackward = false;
    data->playerTurningLeft = false;
    data->playerTurningRight = false;
    data->vidaJogador = 100;
    data->voltasConcluidas = 0;
    data->isInvincible = false;
    data->invincibilityTimer = 0.0f;
    data->damageCooldownTimer = 0.5f;

    // Lógica para encontrar a linha de chegada (não alterada)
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
            int minY = finishLineTiles[0].y;
            int maxY = finishLineTiles[0].y;
            for (int i = 1; i < finishLineCount; i++)
            {
                if (finishLineTiles[i].y < minY)
                    minY = finishLineTiles[i].y;
                if (finishLineTiles[i].y > maxY)
                    maxY = finishLineTiles[i].y;
            }
            data->finishLineStart = minY;
            data->finishLineEnd = maxY;
            data->correctCrossingIsPositive = (data->posJogadorInicial.x > data->finishLineTileCoord);
        }
        else
        {
            data->finishLineTileCoord = finishLineTiles[0].y;
            int minX = finishLineTiles[0].x;
            int maxX = finishLineTiles[0].x;
            for (int i = 1; i < finishLineCount; i++)
            {
                if (finishLineTiles[i].x < minX)
                    minX = finishLineTiles[i].x;
                if (finishLineTiles[i].x > maxX)
                    maxX = finishLineTiles[i].x;
            }
            data->finishLineStart = minX;
            data->finishLineEnd = maxX;
            data->correctCrossingIsPositive = (data->posJogadorInicial.y > data->finishLineTileCoord);
        }
    }
    else
    {
        data->finishLineTileCoord = -1;
    }
    data->playerLastPixelPos = data->playerPixelPos;
}

void AtualizarMenu(TelaJogo *telaAtual, bool jogoIniciado, GameData *data)
{
    if (IsKeyPressed(KEY_N))
        *telaAtual = MAPA;
    else if (IsKeyPressed(KEY_S))
        printf("Salvar jogo (não implementado)\n");
    else if (IsKeyPressed(KEY_C))
        printf("Carregar jogo (não implementado)\n");
    else if (IsKeyPressed(KEY_Q))
        CloseWindow();
    else if (jogoIniciado && IsKeyPressed(KEY_ENTER))
        *telaAtual = JOGO;
}

void AtualizarMapa(TelaJogo *telaAtual, int *mapaAtual, bool *jogoIniciado, GameData *data)
{
    int mapaEscolhido = 0;
    if (IsKeyPressed(KEY_ONE))
        mapaEscolhido = 1;
    else if (IsKeyPressed(KEY_TWO))
        mapaEscolhido = 2;
    else if (IsKeyPressed(KEY_BACKSPACE))
    {
        *telaAtual = MENU;
        return;
    }
    else
        return;

    *mapaAtual = mapaEscolhido;
    char nomeArquivo[20];
    sprintf(nomeArquivo, "pista%d.txt", *mapaAtual);
    if (CarregarMapaDoArquivo(nomeArquivo, data))
    {
        *telaAtual = JOGO;
        *jogoIniciado = true;
        ReiniciarJogo(data);
    }
}

bool CheckCollisionWithMapWalls(Rectangle rect, GameData *data)
{
    int startX = (int)floorf(rect.x / TILE_SIZE);
    int endX = (int)floorf((rect.x + rect.width - 0.001f) / TILE_SIZE);
    int startY = (int)floorf(rect.y / TILE_SIZE);
    int endY = (int)floorf((rect.y + rect.height - 0.001f) / TILE_SIZE);
    for (int y = startY; y <= endY; y++)
    {
        for (int x = startX; x <= endX; x++)
        {
            if (x < 0 || x >= data->mapWidth || y < 0 || y >= data->mapHeight)
                continue;
            if (data->map[y][x] == 'p')
            {
                Rectangle wallRect = {(float)x * TILE_SIZE, (float)y * TILE_SIZE, TILE_SIZE, TILE_SIZE};
                if (CheckCollisionRecs(rect, wallRect))
                    return true;
            }
        }
    }
    return false;
}

float NormalizeAngle(float angle)
{
    angle = fmodf(angle, 360.0f);
    if (angle < 0)
        angle += 360.0f;
    return angle;
}

float Clamp(float value, float min, float max)
{
    return fmaxf(min, fminf(value, max));
}
// --- LÓGICA PRINCIPAL DO JOGO ---
void AtualizarJogo(TelaJogo *telaAtual, GameData *data)
{
    float carWidth = TILE_SIZE * 0.8f;
    float carHeight = TILE_SIZE * 0.6f;
    float frameTime = GetFrameTime();

    // --- 1. ATUALIZAR ESTADO INICIAL DO FRAME ---
    data->playerLastPixelPos = data->playerPixelPos;
    for (int i = 0; i < data->numEnemies; i++)
    {
        data->enemyLastPixelPos[i] = data->enemyPixelPos[i];
    }

    // --- 2. PROCESSAR INPUTS E ESTADO DO JOGADOR ---
    data->playerTurningLeft = IsKeyDown(KEY_LEFT);
    data->playerTurningRight = IsKeyDown(KEY_RIGHT);
    data->playerMovingForward = IsKeyDown(KEY_UP);
    data->playerMovingBackward = IsKeyDown(KEY_DOWN);

    if (data->isInvincible)
    {
        if ((data->invincibilityTimer -= frameTime) <= 0.0f)
            data->isInvincible = false;
    }
    if (data->damageCooldownTimer > 0.0f)
        data->damageCooldownTimer -= frameTime;

    // --- 3. CALCULAR MOVIMENTO E COLISÃO (JOGADOR) ---
    float playerSpeed = sqrtf(data->playerVelocity.x * data->playerVelocity.x + data->playerVelocity.y * data->playerVelocity.y);

    if (playerSpeed > MIN_SPEED_TO_TURN)
    {
        if (data->playerTurningLeft)
            data->playerRotation -= TURN_SPEED_DEGREES;
        if (data->playerTurningRight)
            data->playerRotation += TURN_SPEED_DEGREES;
    }
    data->playerRotation = NormalizeAngle(data->playerRotation);

    float acceleration = (data->playerMovingForward ? ACCELERATION_SPEED : 0) - (data->playerMovingBackward ? ACCELERATION_SPEED * 0.8f : 0);

    data->playerVelocity.x += cosf(data->playerRotation * DEG2RAD) * acceleration;
    data->playerVelocity.y += sinf(data->playerRotation * DEG2RAD) * acceleration;
    data->playerVelocity.x *= (1.0f - DRAG_FORCE);
    data->playerVelocity.y *= (1.0f - DRAG_FORCE);

    playerSpeed = sqrtf(data->playerVelocity.x * data->playerVelocity.x + data->playerVelocity.y * data->playerVelocity.y);
    if (playerSpeed > 0.01f)
    {
        Vector2 forwardVec = {cosf(data->playerRotation * DEG2RAD), sinf(data->playerRotation * DEG2RAD)};
        float forwardSpeed = data->playerVelocity.x * forwardVec.x + data->playerVelocity.y * forwardVec.y;
        Vector2 targetVelocity = {forwardVec.x * forwardSpeed, forwardVec.y * forwardSpeed};
        data->playerVelocity.x += (targetVelocity.x - data->playerVelocity.x) * LATERAL_GRIP_FACTOR;
        data->playerVelocity.y += (targetVelocity.y - data->playerVelocity.y) * LATERAL_GRIP_FACTOR;
    }

    playerSpeed = sqrtf(data->playerVelocity.x * data->playerVelocity.x + data->playerVelocity.y * data->playerVelocity.y);
    float currentMaxSpeed = (acceleration < 0) ? MAX_REVERSE_SPEED : MAX_SPEED;
    if (playerSpeed > currentMaxSpeed)
    {
        data->playerVelocity.x = (data->playerVelocity.x / playerSpeed) * currentMaxSpeed;
        data->playerVelocity.y = (data->playerVelocity.y / playerSpeed) * currentMaxSpeed;
    }

    data->playerPixelPos.x += data->playerVelocity.x;
    if (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x, data->playerPixelPos.y, carWidth, carHeight}, data))
    {
        data->playerPixelPos.x -= data->playerVelocity.x;
        data->playerVelocity.x = 0;
    }
    data->playerPixelPos.y += data->playerVelocity.y;
    if (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x, data->playerPixelPos.y, carWidth, carHeight}, data))
    {
        data->playerPixelPos.y -= data->playerVelocity.y;
        data->playerVelocity.y = 0;
    }

    // --- 4. CALCULAR MOVIMENTO E COLISÃO (INIMIGOS COM IA A*) ---
    for (int i = 0; i < data->numEnemies; i++)
    {
        Posicao currentTile = {(int)((data->enemyPixelPos[i].x + carWidth / 2) / TILE_SIZE), (int)((data->enemyPixelPos[i].y + carHeight / 2) / TILE_SIZE)};
        Posicao closestFinishTile = FindClosestFinishLineTile(currentTile, data);

        Posicao preFinishTile = {-1, -1};
        Posicao postFinishTile = {-1, -1};

        // Calcula as posições dos portões de entrada e saída, com validação
        if (closestFinishTile.x != -1)
        {
            if (data->finishLineIsVertical)
            {
                int direction = data->correctCrossingIsPositive ? -1 : 1;

                // --- Calcula o PONTO ANTES da chegada ---
                preFinishTile = (Posicao){closestFinishTile.x + direction * AI_GATE_DISTANCE, closestFinishTile.y};
                // Validação: Se o ponto caiu numa parede ou fora do mapa, recue em direção à linha de chegada até achar um ponto válido
                while ((preFinishTile.x < 0 || preFinishTile.x >= data->mapWidth || data->map[preFinishTile.y][preFinishTile.x] == 'p') && (preFinishTile.x != closestFinishTile.x))
                {
                    preFinishTile.x -= direction;
                }

                // --- Calcula o PONTO DEPOIS da chegada ---
                postFinishTile = (Posicao){closestFinishTile.x - direction * AI_GATE_DISTANCE, closestFinishTile.y};
                // Validação: Mesma lógica de recuo para o ponto posterior
                while ((postFinishTile.x < 0 || postFinishTile.x >= data->mapWidth || data->map[postFinishTile.y][postFinishTile.x] == 'p') && (postFinishTile.x != closestFinishTile.x))
                {
                    postFinishTile.x += direction;
                }
            }
            else // Se a linha for Horizontal
            {
                int direction = data->correctCrossingIsPositive ? -1 : 1;

                // --- Calcula o PONTO ANTES da chegada ---
                preFinishTile = (Posicao){closestFinishTile.x, closestFinishTile.y + direction * AI_GATE_DISTANCE};
                // Validação
                while ((preFinishTile.y < 0 || preFinishTile.y >= data->mapHeight || data->map[preFinishTile.y][preFinishTile.x] == 'p') && (preFinishTile.y != closestFinishTile.y))
                {
                    preFinishTile.y -= direction;
                }

                // --- Calcula o PONTO DEPOIS da chegada ---
                postFinishTile = (Posicao){closestFinishTile.x, closestFinishTile.y - direction * AI_GATE_DISTANCE};
                // Validação
                while ((postFinishTile.y < 0 || postFinishTile.y >= data->mapHeight || data->map[postFinishTile.y][postFinishTile.x] == 'p') && (postFinishTile.y != closestFinishTile.y))
                {
                    postFinishTile.y += direction;
                }
            }
        }

        // --- LÓGICA DE TRANSIÇÃO DE ESTADO DA IA ---
        // Se está na Fase 1 e alcançou o portão de entrada...
        if (data->enemyAIState[i] == AI_STATE_GOING_TO_PRE_FINISH && currentTile.x == preFinishTile.x && currentTile.y == preFinishTile.y)
        {
            data->enemyAIState[i] = AI_STATE_GOING_TO_POST_FINISH;
            data->enemyPathRecalculateTimer[i] = 0; // Força recálculo imediato do caminho
        }
        // Se está na Fase 2, verifica se já cruzou a linha para reiniciar o ciclo
        else if (data->enemyAIState[i] == AI_STATE_GOING_TO_POST_FINISH)
        {
            bool hasCrossed = false;
            if (data->finishLineIsVertical)
            {
                if (data->correctCrossingIsPositive && currentTile.x > data->finishLineTileCoord)
                    hasCrossed = true;
                if (!data->correctCrossingIsPositive && currentTile.x < data->finishLineTileCoord)
                    hasCrossed = true;
            }
            else
            { // Horizontal
                if (data->correctCrossingIsPositive && currentTile.y > data->finishLineTileCoord)
                    hasCrossed = true;
                if (!data->correctCrossingIsPositive && currentTile.y < data->finishLineTileCoord)
                    hasCrossed = true;
            }

            if (hasCrossed)
            {
                // Volta para a Fase 1 para a próxima volta
                data->enemyAIState[i] = AI_STATE_GOING_TO_PRE_FINISH;
                data->enemyPathRecalculateTimer[i] = 0; // Força recálculo
            }
        }

        // --- LÓGICA DE RECALCULAR O CAMINHO (PATHFINDING) ---
        data->enemyPathRecalculateTimer[i] -= frameTime;
        bool needsNewPath = data->enemyPathRecalculateTimer[i] <= 0 || data->enemyPathSize[i] == 0 || data->enemyCurrentPathIndex[i] >= data->enemyPathSize[i];

        if (needsNewPath)
        {
            data->enemyPathRecalculateTimer[i] = 2.0f;
            Posicao startTile = currentTile;
            Posicao endTile = {-1, -1};

            // SELEÇÃO DE ALVO BASEADO NO ESTADO ATUAL
            if (data->enemyAIState[i] == AI_STATE_GOING_TO_PRE_FINISH)
            {
                endTile = preFinishTile;
            }
            else
            { // AI_STATE_GOING_TO_POST_FINISH
                endTile = postFinishTile;
            }

            if (endTile.x != -1 && (startTile.x != endTile.x || startTile.y != endTile.y))
            {
                // Chama o A* modificado, passando o índice do inimigo para a regra da "parede virtual"
                if (FindPath(startTile, endTile, data, i, data->enemyPath[i], &data->enemyPathSize[i]))
                {
                    data->enemyCurrentPathIndex[i] = 1;
                }
                else
                {
                    data->enemyPathSize[i] = 0;
                }
            }
            else
            {
                data->enemyPathSize[i] = 0;
            }
        }

        // --- LÓGICA DE MOVIMENTO FÍSICO (SEGUE O CAMINHO CALCULADO) ---
        Vector2 targetPixelPos = data->enemyPixelPos[i];
        if (data->enemyPathSize[i] > 0 && data->enemyCurrentPathIndex[i] < data->enemyPathSize[i])
        {
            Posicao nextWaypoint = data->enemyPath[i][data->enemyCurrentPathIndex[i]];
            targetPixelPos.x = (float)nextWaypoint.x * TILE_SIZE + TILE_SIZE / 2.0f;
            targetPixelPos.y = (float)nextWaypoint.y * TILE_SIZE + TILE_SIZE / 2.0f;
            float distToWaypoint = sqrtf(pow(targetPixelPos.x - (data->enemyPixelPos[i].x + carWidth / 2), 2) + pow(targetPixelPos.y - (data->enemyPixelPos[i].y + carHeight / 2), 2));
            if (distToWaypoint < TILE_SIZE * 0.8f)
            {
                data->enemyCurrentPathIndex[i]++;
            }
        }

        Vector2 directionToTarget = {targetPixelPos.x - (data->enemyPixelPos[i].x + carWidth / 2), targetPixelPos.y - (data->enemyPixelPos[i].y + carHeight / 2)};
        float distance = sqrtf(directionToTarget.x * directionToTarget.x + directionToTarget.y * directionToTarget.y);
        float enemySpeed = sqrtf(data->enemyVelocity[i].x * data->enemyVelocity[i].x + data->enemyVelocity[i].y * data->enemyVelocity[i].y);

        if (distance > TILE_SIZE * 0.2f)
        {
            float targetAngle = NormalizeAngle(atan2f(directionToTarget.y, directionToTarget.x) * RAD2DEG);
            float angleDiff = targetAngle - data->enemyRotation[i];
            if (angleDiff > 180.0f)
                angleDiff -= 360.0f;
            if (angleDiff < -180.0f)
                angleDiff += 360.0f;
            if (enemySpeed > MIN_SPEED_TO_TURN)
                data->enemyRotation[i] += Clamp(angleDiff, -TURN_SPEED_DEGREES * 2.5f, TURN_SPEED_DEGREES * 2.5f);
            data->enemyRotation[i] = NormalizeAngle(data->enemyRotation[i]);

            float enemyAccel = ACCELERATION_SPEED * data->enemySpeedMultiplier[i];
            data->enemyVelocity[i].x += cosf(data->enemyRotation[i] * DEG2RAD) * enemyAccel;
            data->enemyVelocity[i].y += sinf(data->enemyRotation[i] * DEG2RAD) * enemyAccel;
        }

        data->enemyVelocity[i].x *= (1.0f - DRAG_FORCE);
        data->enemyVelocity[i].y *= (1.0f - DRAG_FORCE);

        enemySpeed = sqrtf(data->enemyVelocity[i].x * data->enemyVelocity[i].x + data->enemyVelocity[i].y * data->enemyVelocity[i].y);
        if (enemySpeed > 0.01f)
        {
            Vector2 forwardVec = {cosf(data->enemyRotation[i] * DEG2RAD), sinf(data->enemyRotation[i] * DEG2RAD)};
            float forwardSpeed = data->enemyVelocity[i].x * forwardVec.x + data->enemyVelocity[i].y * forwardVec.y;
            Vector2 targetVelocity = {forwardVec.x * forwardSpeed, forwardVec.y * forwardSpeed};
            data->enemyVelocity[i].x += (targetVelocity.x - data->enemyVelocity[i].x) * LATERAL_GRIP_FACTOR;
            data->enemyVelocity[i].y += (targetVelocity.y - data->enemyVelocity[i].y) * LATERAL_GRIP_FACTOR;
        }

        enemySpeed = sqrtf(data->enemyVelocity[i].x * data->enemyVelocity[i].x + data->enemyVelocity[i].y * data->enemyVelocity[i].y);
        float maxEnemySpeed = MAX_SPEED * data->enemySpeedMultiplier[i];
        if (enemySpeed > maxEnemySpeed)
        {
            data->enemyVelocity[i].x = (data->enemyVelocity[i].x / enemySpeed) * maxEnemySpeed;
            data->enemyVelocity[i].y = (data->enemyVelocity[i].y / enemySpeed) * maxEnemySpeed;
        }

        data->enemyPixelPos[i].x += data->enemyVelocity[i].x;
        if (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight}, data))
        {
            data->enemyPixelPos[i].x -= data->enemyVelocity[i].x;
            data->enemyVelocity[i].x = 0;
        }
        data->enemyPixelPos[i].y += data->enemyVelocity[i].y;
        if (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight}, data))
        {
            data->enemyPixelPos[i].y -= data->enemyVelocity[i].y;
            data->enemyVelocity[i].y = 0;
        }
    }

    // --- 5. COLISÕES ENTRE CARROS ---
    for (int i = 0; i < data->numEnemies; i++)
    {
        Rectangle playerRect = {data->playerPixelPos.x, data->playerPixelPos.y, carWidth, carHeight};
        Rectangle enemyRect = {data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight};
        if (CheckCollisionRecs(playerRect, enemyRect))
        {
            if (!data->isInvincible && data->damageCooldownTimer <= 0.0f)
            {
                data->vidaJogador -= 10;
                data->isInvincible = true;
                data->invincibilityTimer = data->invincibilityDuration;
                data->damageCooldownTimer = data->damageCooldownDuration;
                if (data->vidaJogador <= 0)
                {
                    *telaAtual = MENU;
                    return;
                }
            }
            Vector2 originalPlayerPos = data->playerPixelPos;
            Vector2 originalEnemyPos = data->enemyPixelPos[i];
            Rectangle overlap = GetCollisionRec(playerRect, enemyRect);
            float pushX = (overlap.width < overlap.height) ? (playerRect.x < enemyRect.x ? -overlap.width : overlap.width) : 0;
            float pushY = (overlap.height <= overlap.width) ? (playerRect.y < enemyRect.y ? -overlap.height : overlap.height) : 0;
            data->playerPixelPos.x += pushX / 2.0f;
            data->playerPixelPos.y += pushY / 2.0f;
            data->enemyPixelPos[i].x -= pushX / 2.0f;
            data->enemyPixelPos[i].y -= pushY / 2.0f;
            if (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x, data->playerPixelPos.y, carWidth, carHeight}, data))
                data->playerPixelPos = originalPlayerPos;
            if (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight}, data))
                data->enemyPixelPos[i] = originalEnemyPos;
        }
    }

    for (int i = 0; i < data->numEnemies - 1; i++)
    {
        for (int j = i + 1; j < data->numEnemies; j++)
        {
            Rectangle r1 = {data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight};
            Rectangle r2 = {data->enemyPixelPos[j].x, data->enemyPixelPos[j].y, carWidth, carHeight};
            if (CheckCollisionRecs(r1, r2))
            {
                Vector2 originalPosI = data->enemyPixelPos[i];
                Vector2 originalPosJ = data->enemyPixelPos[j];
                Rectangle overlap = GetCollisionRec(r1, r2);
                float pushX = (overlap.width < overlap.height) ? (r1.x < r2.x ? -overlap.width : overlap.width) : 0;
                float pushY = (overlap.height <= overlap.width) ? (r1.y < r2.y ? -overlap.height : overlap.height) : 0;
                data->enemyPixelPos[i].x += pushX / 2.0f;
                data->enemyPixelPos[i].y += pushY / 2.0f;
                data->enemyPixelPos[j].x -= pushX / 2.0f;
                data->enemyPixelPos[j].y -= pushY / 2.0f;
                if (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight}, data))
                    data->enemyPixelPos[i] = originalPosI;
                if (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[j].x, data->enemyPixelPos[j].y, carWidth, carHeight}, data))
                    data->enemyPixelPos[j] = originalPosJ;
            }
        }
    }

    // --- 6. LÓGICA DE JOGO FINAL (VOLTAS E BARREIRAS) ---
    if (data->finishLineTileCoord != -1)
    {
        // Jogador
        int prevTileX = (int)((data->playerLastPixelPos.x + carWidth / 2) / TILE_SIZE);
        int prevTileY = (int)((data->playerLastPixelPos.y + carHeight / 2) / TILE_SIZE);
        int currTileX = (int)((data->playerPixelPos.x + carWidth / 2) / TILE_SIZE);
        int currTileY = (int)((data->playerPixelPos.y + carHeight / 2) / TILE_SIZE);
        if (data->finishLineIsVertical)
        {
            if (currTileY >= data->finishLineStart && currTileY <= data->finishLineEnd)
            {
                if (prevTileX < data->finishLineTileCoord && currTileX >= data->finishLineTileCoord)
                {
                    if (data->correctCrossingIsPositive)
                    {
                        data->voltasConcluidas++;
                        printf("Volta %d!\n", data->voltasConcluidas);
                    }
                    else if (data->voltasConcluidas > 0)
                    {
                        data->voltasConcluidas--;
                        printf("Volta anulada!\n");
                    }
                    else
                    {
                        data->playerPixelPos = data->playerLastPixelPos;
                        data->playerVelocity = (Vector2){0, 0};
                    }
                }
                else if (prevTileX > data->finishLineTileCoord && currTileX <= data->finishLineTileCoord)
                {
                    if (!data->correctCrossingIsPositive)
                    {
                        data->voltasConcluidas++;
                        printf("Volta %d!\n", data->voltasConcluidas);
                    }
                    else if (data->voltasConcluidas > 0)
                    {
                        data->voltasConcluidas--;
                        printf("Volta anulada!\n");
                    }
                    else
                    {
                        data->playerPixelPos = data->playerLastPixelPos;
                        data->playerVelocity = (Vector2){0, 0};
                    }
                }
            }
        }
        else // Horizontal
        {
            if (currTileX >= data->finishLineStart && currTileX <= data->finishLineEnd)
            {
                if (prevTileY < data->finishLineTileCoord && currTileY >= data->finishLineTileCoord)
                {
                    if (data->correctCrossingIsPositive)
                    {
                        data->voltasConcluidas++;
                        printf("Volta %d!\n", data->voltasConcluidas);
                    }
                    else if (data->voltasConcluidas > 0)
                    {
                        data->voltasConcluidas--;
                        printf("Volta anulada!\n");
                    }
                    else
                    {
                        data->playerPixelPos = data->playerLastPixelPos;
                        data->playerVelocity = (Vector2){0, 0};
                    }
                }
                else if (prevTileY > data->finishLineTileCoord && currTileY <= data->finishLineTileCoord)
                {
                    if (!data->correctCrossingIsPositive)
                    {
                        data->voltasConcluidas++;
                        printf("Volta %d!\n", data->voltasConcluidas);
                    }
                    else if (data->voltasConcluidas > 0)
                    {
                        data->voltasConcluidas--;
                        printf("Volta anulada!\n");
                    }
                    else
                    {
                        data->playerPixelPos = data->playerLastPixelPos;
                        data->playerVelocity = (Vector2){0, 0};
                    }
                }
            }
        }

        // Inimigos
        for (int i = 0; i < data->numEnemies; i++)
        {
            prevTileX = (int)((data->enemyLastPixelPos[i].x + carWidth / 2) / TILE_SIZE);
            prevTileY = (int)((data->enemyLastPixelPos[i].y + carHeight / 2) / TILE_SIZE);
            currTileX = (int)((data->enemyPixelPos[i].x + carWidth / 2) / TILE_SIZE);
            currTileY = (int)((data->enemyPixelPos[i].y + carHeight / 2) / TILE_SIZE);
            if (data->finishLineIsVertical)
            {
                if (currTileY >= data->finishLineStart && currTileY <= data->finishLineEnd)
                {
                    if (prevTileX < data->finishLineTileCoord && currTileX >= data->finishLineTileCoord)
                    {
                        if (data->correctCrossingIsPositive)
                        {
                            data->enemyVoltasConcluidas[i]++;
                        }
                        else if (data->enemyVoltasConcluidas[i] > 0)
                        {
                            data->enemyVoltasConcluidas[i]--;
                        }
                        else
                        {
                            data->enemyPixelPos[i] = data->enemyLastPixelPos[i];
                            data->enemyVelocity[i] = (Vector2){0, 0};
                        }
                    }
                    else if (prevTileX > data->finishLineTileCoord && currTileX <= data->finishLineTileCoord)
                    {
                        if (!data->correctCrossingIsPositive)
                        {
                            data->enemyVoltasConcluidas[i]++;
                        }
                        else if (data->enemyVoltasConcluidas[i] > 0)
                        {
                            data->enemyVoltasConcluidas[i]--;
                        }
                        else
                        {
                            data->enemyPixelPos[i] = data->enemyLastPixelPos[i];
                            data->enemyVelocity[i] = (Vector2){0, 0};
                        }
                    }
                }
            }
            else // Horizontal
            {
                if (currTileX >= data->finishLineStart && currTileX <= data->finishLineEnd)
                {
                    if (prevTileY < data->finishLineTileCoord && currTileY >= data->finishLineTileCoord)
                    {
                        if (data->correctCrossingIsPositive)
                        {
                            data->enemyVoltasConcluidas[i]++;
                        }
                        else if (data->enemyVoltasConcluidas[i] > 0)
                        {
                            data->enemyVoltasConcluidas[i]--;
                        }
                        else
                        {
                            data->enemyPixelPos[i] = data->enemyLastPixelPos[i];
                            data->enemyVelocity[i] = (Vector2){0, 0};
                        }
                    }
                    else if (prevTileY > data->finishLineTileCoord && currTileY <= data->finishLineTileCoord)
                    {
                        if (!data->correctCrossingIsPositive)
                        {
                            data->enemyVoltasConcluidas[i]++;
                        }
                        else if (data->enemyVoltasConcluidas[i] > 0)
                        {
                            data->enemyVoltasConcluidas[i]--;
                        }
                        else
                        {
                            data->enemyPixelPos[i] = data->enemyLastPixelPos[i];
                            data->enemyVelocity[i] = (Vector2){0, 0};
                        }
                    }
                }
            }
        }
    }

    if (IsKeyPressed(KEY_BACKSPACE))
    {
        *telaAtual = MENU;
    }
}