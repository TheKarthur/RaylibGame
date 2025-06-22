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
    // Calcula o offset para centralizar o mapa na tela
    float mapaTotalLarguraPx = (float)data->mapWidth * data->tileSize;
    float mapaTotalAlturaPx = (float)data->mapHeight * data->tileSize;
    float offsetX = (data->screenWidth - mapaTotalLarguraPx) / 2.0f;
    float offsetY = (data->screenHeight - mapaTotalAlturaPx) / 2.0f;

    // Desenha o mapa
    for (int y = 0; y < data->mapHeight; y++)
    {
        for (int x = 0; x < data->mapWidth; x++)
        {
            Rectangle dRect = {offsetX + (float)x * data->tileSize, offsetY + (float)y * data->tileSize, data->tileSize, data->tileSize};
            char tileChar = data->map[y][x];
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
                DrawLine((int)dRect.x, (int)dRect.y, (int)dRect.x + data->tileSize, (int)dRect.y + data->tileSize, BLACK);
                DrawLine((int)dRect.x, (int)dRect.y + data->tileSize, (int)dRect.x + data->tileSize, (int)dRect.y, BLACK);
            }
        }
    }

    // --- LÓGICA DE DESENHO DELEGADA PARA OS MÓDULOS ---
    DesenharJogador(data, offsetX, offsetY);
    DesenharInimigos(data, offsetX, offsetY);

    // Desenha a UI (Vida, Voltas, etc.)
    char vidaText[30];
    sprintf(vidaText, "Vida: %d", data->vidaJogador);
    DrawText(vidaText, 10, data->screenHeight - 30, 20, RAYWHITE);

    char voltasText[30];
    int voltasParaMostrar = (data->voltasConcluidas < 0) ? 0 : data->voltasConcluidas;
    sprintf(voltasText, "Voltas: %d", voltasParaMostrar);
    DrawText(voltasText, data->screenWidth - MeasureText(voltasText, 20) - 10, data->screenHeight - 30, 20, RAYWHITE);

    MostrarTextoCentral("Pressione BACKSPACE para voltar ao menu", data->screenHeight - 50, 24, GRAY, data->screenWidth);

    // --- PAINEL DE RANKING COM LÓGICA DE BUSCA DE DADOS ---
    int participantCount = 1 + data->numEnemies;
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
        if (data->ranking[i].isPlayer) {
            sprintf(participantName, "JOGADOR");
            currentLaps = data->voltasConcluidas;
            textColor = SKYBLUE; // Destaca o jogador
        } else {
            int enemyId = data->ranking[i].id; // O id corresponde ao índice no array de inimigos
            sprintf(participantName, "INIMIGO %d", enemyId + 1);
            currentLaps = data->enemyVoltasConcluidas[enemyId];
        }

        // Formata o texto do nome e rank
        sprintf(nameText, "%d. %s", data->ranking[i].rank, participantName);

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

void ReiniciarJogo(GameData *data)
{
    float carWidth = data->tileSize * 0.8f;
    float carHeight = data->tileSize * 0.6f;

    // Reseta jogador
    data->playerPixelPos.x = (float)data->posJogadorInicial.x * data->tileSize + (data->tileSize - carWidth) / 2.0f;
    data->playerPixelPos.y = (float)data->posJogadorInicial.y * data->tileSize + (data->tileSize - carHeight) / 2.0f;
    data->playerRotation = 0.0f;
    data->playerVelocity = (Vector2){0.0f, 0.0f};
    data->vidaJogador = 100;
    data->voltasConcluidas = 0;
    data->playerLapState = LAP_STATE_AWAY;
    data->playerPixelPos.x = (float)data->posJogadorInicial.x * data->tileSize + (data->tileSize - carWidth) / 2.0f;
    data->playerPixelPos.y = (float)data->posJogadorInicial.y * data->tileSize + (data->tileSize - carHeight) / 2.0f;
    data->playerRank = 0;

    data->ranking[0].isPlayer = true;
    data->ranking[0].id = -1;
    data->ranking[0].rank = 1; 

    // Reseta inimigos
    for (int i = 0; i < data->numEnemies; i++)
    {
        data->enemyPixelPos[i].x = (float)data->posInimigoInicial[i].x * data->tileSize + (data->tileSize - carWidth) / 2.0f;
        data->enemyPixelPos[i].y = (float)data->posInimigoInicial[i].y * data->tileSize + (data->tileSize - carHeight) / 2.0f;
        data->enemyRotation[i] = 0.0f;
        data->enemyVelocity[i] = (Vector2){0.0f, 0.0f};
        data->enemySpeedMultiplier[i] = 0.5f + ((float)rand() / (float)RAND_MAX) * 0.5f;
        data->enemyVoltasConcluidas[i] = 0;
        data->enemyLastPixelPos[i] = data->enemyPixelPos[i];
        data->enemyPathSize[i] = 0;
        data->enemyCurrentPathIndex[i] = 0;
        data->enemyPathRecalculateTimer[i] = 0.0f;
        data->enemyAIState[i] = AI_STATE_GOING_TO_PRE_FINISH;
        data->enemyLapState[i] = LAP_STATE_AWAY;
        data->enemyPixelPos[i].x = (float)data->posInimigoInicial[i].x * data->tileSize + (data->tileSize - carWidth) / 2.0f;
        data->enemyPixelPos[i].y = (float)data->posInimigoInicial[i].y * data->tileSize + (data->tileSize - carHeight) / 2.0f;
        data->enemyRank[i] = 0;
        data->ranking[i + 1].isPlayer = false;
        data->ranking[i + 1].id = i;
        data->ranking[i + 1].rank = i + 2;
    }

    // Reseta estado geral do jogo
    data->isInvincible = false;
    data->invincibilityTimer = 0.0f;
    data->damageCooldownTimer = 0.5f;
    // --- NOVAS INICIALIZAÇÕES PARA O RANKING DO JOGADOR ---
    data->playerPathSizeForRanking = 0;
    data->playerPathRecalculateTimerForRanking = 0.0f; // Força o cálculo no primeiro frame
    data->playerCurrentPathIndexForRanking = 0;
    data->playerVirtualState = AI_STATE_GOING_TO_POST_FINISH;

    AnalisarLinhaChegada(data);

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

    if (mapaEscolhido > 0)
    {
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
}

void AtualizarJogo(TelaJogo *telaAtual, GameData *data)
{
    float frameTime = GetFrameTime();

    // 1. Guarda o estado do frame anterior (essencial para a lógica de voltas)
    data->playerLastPixelPos = data->playerPixelPos;
    for (int i = 0; i < data->numEnemies; i++)
    {
        data->enemyLastPixelPos[i] = data->enemyPixelPos[i];
    }

    // --- LÓGICA DE ATUALIZAÇÃO DELEGADA PARA OS MÓDULOS ---
    AtualizarJogador(data);
    AtualizarInimigos(data, frameTime);
    VerificarE_ResolverColisoesEntreCarros(data);
    AtualizarLogicaDeVoltas(data);
    AtualizarRanking(data);

    // 2. Atualiza timers globais
    if (data->isInvincible)
    {
        if ((data->invincibilityTimer -= frameTime) <= 0.0f)
            data->isInvincible = false;
    }
    if (data->damageCooldownTimer > 0.0f)
        data->damageCooldownTimer -= frameTime;

    // 3. Verifica condições de fim de jogo
    if (data->vidaJogador <= 0)
    {
        *telaAtual = MENU;
        return;
    }

    // 4. Input global do estado de jogo
    if (IsKeyPressed(KEY_BACKSPACE))
    {
        *telaAtual = MENU;
    }
}

// --- FUNÇÕES AUXILIARES ---

bool CheckCollisionWithMapWalls(Rectangle rect, GameData *data)
{
    int startX = (int)floorf(rect.x / data->tileSize);
    int endX = (int)floorf((rect.x + rect.width - 0.001f) / data->tileSize);
    int startY = (int)floorf(rect.y / data->tileSize);
    int endY = (int)floorf((rect.y + rect.height - 0.001f) / data->tileSize);

    for (int y = startY; y <= endY; y++)
    {
        for (int x = startX; x <= endX; x++)
        {
            if (x < 0 || x >= data->mapWidth || y < 0 || y >= data->mapHeight)
                continue;

            if (data->map[y][x] == 'p')
            {
                Rectangle wallRect = {(float)x * data->tileSize, (float)y * data->tileSize, data->tileSize, data->tileSize};
                if (CheckCollisionRecs(rect, wallRect))
                    return true;
            }
        }
    }
    return false;
}