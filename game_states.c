// game_states.c
#include "game_states.h" // Inclui o próprio cabeçalho
#include "utils.h"       // Para MostrarTextoCentral
#include "map_loader.h"  // Para CarregarMapaDoArquivo
#include "game_data.h"   // Para a struct GameData
#include "types.h"       // Para TILE_SIZE, Posicao, PLAYER_SPEED, ENEMY_SPEED
#include <stdio.h>       // Para sprintf, printf
#include <string.h>      // Para strcspn, strlen (embora esses sejam mais do map_loader)
#include <math.h>        // Para floorf, fmax, fmin (usados em colisão), cosf, sinf, sqrtf, fabsf, atan2f (movimento)

// As dimensões da tela agora estão na GameData, não há mais definições globais aqui.

// --- Implementação das funções de exibição ---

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

    // Desenha o mapa
    for (int y = 0; y < data->mapHeight; y++)
    {
        for (int x = 0; x < data->mapWidth; x++)
        {
            Rectangle destRect = {offsetX + (float)x * TILE_SIZE, offsetY + (float)y * TILE_SIZE, TILE_SIZE, TILE_SIZE};
            char tileChar = data->map[y][x];

            Color tileColor = WHITE;
            switch (tileChar)
            {
            case ' ':
                tileColor = LIGHTGRAY;
                break;
            case 'p':
                tileColor = BROWN;
                break;
            case 'L':
                tileColor = RAYWHITE;
                DrawRectangleRec(destRect, tileColor);
                DrawLine((int)destRect.x, (int)destRect.y, (int)destRect.x + TILE_SIZE, (int)destRect.y + TILE_SIZE, BLACK);
                DrawLine((int)destRect.x, (int)destRect.y + TILE_SIZE, (int)destRect.x + TILE_SIZE, (int)destRect.y, BLACK);
                break;
            case 'j': // Desenha pista por baixo, jogador/inimigo serão desenhados separadamente
            case 'i':
                tileColor = LIGHTGRAY;
                break;
            }
            if (tileChar != 'L')
            {
                DrawRectangleRec(destRect, tileColor);
            }
        }
    }

    // Define o tamanho dos carros para o desenho e colisão (consistente em todas as funções)
    float carWidth = TILE_SIZE * 0.8f;
    float carHeight = TILE_SIZE * 0.6f;

    // Desenha o jogador (carro vermelho) com rotação
    // playerPixelPos JÁ é o canto superior esquerdo do retângulo de colisão e desenho
    // Para DrawRectanglePro, o ponto X/Y deve ser o CENTRO do retângulo, e 'origin' é o offset desse centro
    Vector2 playerOrigin = {carWidth / 2.0f, carHeight / 2.0f}; // Ponto de origem para a rotação (centro do carro)
    Rectangle playerCenteredRectForDraw = {
        offsetX + data->playerPixelPos.x + playerOrigin.x, // Centro X na tela
        offsetY + data->playerPixelPos.y + playerOrigin.y, // Centro Y na tela
        carWidth,
        carHeight};

    // Efeito de piscar durante a invencibilidade
    Color playerColor = RED;
    if (data->isInvincible)
    {
        // Altera a opacidade rapidamente para simular o piscar
        // Multiplica por 20.0f para uma oscilação mais rápida, 255 para alpha máximo
        int alpha = (int)(fabsf(sinf(data->invincibilityTimer * 20.0f)) * 255);
        playerColor = (Color){RED.r, RED.g, RED.b, (unsigned char)alpha};
    }
    DrawRectanglePro(playerCenteredRectForDraw, playerOrigin, data->playerRotation, playerColor);

    // DEBUG VISUAL: Desenha os retângulos de colisão (AABBs) para o jogador
    if (data->debugMode)
    {
        DrawRectangleLines(offsetX + data->playerPixelPos.x, offsetY + data->playerPixelPos.y, carWidth, carHeight, BLUE);
    }

    // Desenha CADA INIMIGO (carros verdes) com rotação
    for (int i = 0; i < data->numEnemies; i++)
    {
        Vector2 enemyOrigin = {carWidth / 2.0f, carHeight / 2.0f};
        Rectangle enemyCenteredRectForDraw = {
            offsetX + data->enemyPixelPos[i].x + enemyOrigin.x,
            offsetY + data->enemyPixelPos[i].y + enemyOrigin.y,
            carWidth,
            carHeight};
        DrawRectanglePro(enemyCenteredRectForDraw, enemyOrigin, data->enemyRotation[i], GREEN);

        // DEBUG VISUAL: Desenha os retângulos de colisão (AABBs) para o inimigo
        if (data->debugMode)
        {
            DrawRectangleLines(offsetX + data->enemyPixelPos[i].x, offsetY + data->enemyPixelPos[i].y, carWidth, carHeight, WHITE);
        }
    }

    // Exibe informações de HUD
    char vidaText[30];
    sprintf(vidaText, "Vida: %d", data->vidaJogador);
    DrawText(vidaText, 10, data->screenHeight - 30, 20, RAYWHITE);

    char voltasText[30];
    sprintf(voltasText, "Voltas: %d", data->voltasConcluidas);
    DrawText(voltasText, data->screenWidth - MeasureText(voltasText, 20) - 10, data->screenHeight - 30, 20, RAYWHITE);

    MostrarTextoCentral("Pressione BACKSPACE para voltar ao menu", data->screenHeight - 50, 24, GRAY, data->screenWidth);
}

// --- Implementação das funções de atualização ---

// Função para reiniciar o estado do jogo (chamada ao carregar um novo mapa)
void ReiniciarJogo(GameData *data)
{
    // Define o tamanho dos carros (consistente em todas as funções)
    float carWidth = TILE_SIZE * 0.8f;
    float carHeight = TILE_SIZE * 0.6f;

    // Converte posições de tile iniciais para posições de pixel para o jogador
    // playerPixelPos representa o CANTO SUPERIOR ESQUERDO DO CARRO
    data->playerPixelPos.x = (float)data->posJogadorInicial.x * TILE_SIZE + (TILE_SIZE - carWidth) / 2.0f;
    data->playerPixelPos.y = (float)data->posJogadorInicial.y * TILE_SIZE + (TILE_SIZE - carHeight) / 2.0f;
    data->playerRotation = 0.0f;                  // Inicializa rotação do jogador
    data->playerVelocity = (Vector2){0.0f, 0.0f}; // Inicializa velocidade do jogador

    // Inicializa cada inimigo no array
    for (int i = 0; i < data->numEnemies; i++)
    {
        data->enemyPixelPos[i].x = (float)data->posInimigoInicial[i].x * TILE_SIZE + (TILE_SIZE - carWidth) / 2.0f;
        data->enemyPixelPos[i].y = (float)data->posInimigoInicial[i].y * TILE_SIZE + (TILE_SIZE - carHeight) / 2.0f;
        data->enemyRotation[i] = 0.0f;                  // Inicializa rotação do inimigo
        data->enemyVelocity[i] = (Vector2){0.0f, 0.0f}; // Inicializa velocidade do inimigo
    }

    // Reseta flags de movimento do jogador e outras variáveis de jogo
    data->playerMovingForward = false;
    data->playerMovingBackward = false;
    data->playerTurningLeft = false;
    data->playerTurningRight = false;

    data->playerOnFinishLine = false; // Garante que a flag de linha de chegada seja resetada

    data->vidaJogador = 100;    // Vida inicial ao reiniciar
    data->voltasConcluidas = 0; // Voltas iniciais ao reiniciar

    data->invincibilityTimer = 0.0f;    // Inicializa timer de invencibilidade
    data->invincibilityDuration = 1.0f; // 1 segundo de invencibilidade
    data->isInvincible = false;         // Não invencível no início

    data->damageCooldownTimer = 0.0f;    // Inicializa timer de cooldown de dano
    data->damageCooldownDuration = 0.5f; // Causa dano a cada 0.5 segundos de colisão
}

void AtualizarMenu(TelaJogo *telaAtual, bool jogoIniciado, GameData *data)
{
    if (IsKeyPressed(KEY_N))
    {
        *telaAtual = MAPA;
    }
    else if (IsKeyPressed(KEY_S))
    {
        printf("Salvar jogo (ainda não implementado)\n");
    }
    else if (IsKeyPressed(KEY_C))
    {
        printf("Carregar jogo (ainda não implementado)\n");
    }
    else if (IsKeyPressed(KEY_Q))
    {
        CloseWindow();
    }
    else if (jogoIniciado && IsKeyPressed(KEY_ENTER))
    {
        *telaAtual = JOGO;
    }
}

void AtualizarMapa(TelaJogo *telaAtual, int *mapaAtual, bool *jogoIniciado, GameData *data)
{
    if (IsKeyPressed(KEY_ONE))
    {
        *mapaAtual = 1;
        if (CarregarMapaDoArquivo("pista1.txt", data))
        {
            *telaAtual = JOGO;
            *jogoIniciado = true;
            ReiniciarJogo(data); // Chama a função para resetar o estado do jogo
        }
    }
    else if (IsKeyPressed(KEY_TWO))
    {
        *mapaAtual = 2;
        if (CarregarMapaDoArquivo("pista2.txt", data))
        {
            *telaAtual = JOGO;
            *jogoIniciado = true;
            ReiniciarJogo(data); // Chama a função para resetar o estado do jogo
        }
    }
    else if (IsKeyPressed(KEY_BACKSPACE))
    {
        *telaAtual = MENU;
    }
}

// Implementação da função auxiliar para verificar colisão de um retângulo com paredes do mapa
bool CheckCollisionWithMapWalls(Rectangle rect, GameData *data)
{
    // Determine os limites dos tiles que o retângulo ocupa ou pode cruzar
    // floorf para o canto superior esquerdo
    // Adicionamos um pequeno epsilon (0.001f) para evitar problemas de ponto flutuante
    // quando o limite do retângulo cai EXATAMENTE na borda de um tile.
    const float EPSILON = 0.001f;

    int startTileX = (int)floorf(rect.x / TILE_SIZE);
    int endTileX = (int)floorf((rect.x + rect.width - EPSILON) / TILE_SIZE);

    int startTileY = (int)floorf(rect.y / TILE_SIZE);
    int endTileY = (int)floorf((rect.y + rect.height - EPSILON) / TILE_SIZE);

    // Garante que os índices estejam dentro dos limites do mapa
    startTileX = (int)fmax(0, startTileX);
    startTileY = (int)fmax(0, startTileY);
    endTileX = (int)fmin(data->mapWidth - 1, endTileX);
    endTileY = (int)fmin(data->mapHeight - 1, endTileY);

    // Pequena verificação de validade para evitar loops infinitos ou acessos inválidos
    if (startTileX > endTileX)
        startTileX = endTileX;
    if (startTileY > endTileY)
        startTileY = endTileY;

    for (int y = startTileY; y <= endTileY; y++)
    {
        for (int x = startTileX; x <= endTileX; x++)
        {
            if (data->map[y][x] == 'p')
            { // Se o tile atual é uma parede
                Rectangle wallRect = {(float)x * TILE_SIZE, (float)y * TILE_SIZE, TILE_SIZE, TILE_SIZE};
                if (CheckCollisionRecs(rect, wallRect))
                {
                    return true; // Colidiu com uma parede
                }
            }
        }
    }
    return false; // Não colidiu com nenhuma parede
}

// Função Auxiliar: Normalizar Ângulo (garante que esteja entre 0 e 360)
float NormalizeAngle(float angle)
{
    angle = fmodf(angle, 360.0f);
    if (angle < 0)
        angle += 360.0f;
    return angle;
}

// Função Auxiliar: Clamp (limitar um valor entre um mínimo e um máximo)
float Clamp(float value, float min, float max)
{
    if (value < min)
        return min;
    if (value > max)
        return max;
    return value;
}

// AtualizarJogo: Lógica principal do jogo
void AtualizarJogo(TelaJogo *telaAtual, GameData *data)
{
    // Define o tamanho dos carros para a colisão (consistente com ReiniciarJogo e MostrarJogo)
    float carWidth = TILE_SIZE * 0.8f;
    float carHeight = TILE_SIZE * 0.6f;

    // === 1. Detecção de Tecla Pressionada (IsKeyDown) para controle do Jogador ===
    data->playerTurningLeft = IsKeyDown(KEY_LEFT);
    data->playerTurningRight = IsKeyDown(KEY_RIGHT);
    data->playerMovingForward = IsKeyDown(KEY_UP);
    data->playerMovingBackward = IsKeyDown(KEY_DOWN);

    // === Invencibilidade Temporária do Jogador ===
    float frameTime = GetFrameTime(); // Obtém o tempo que o frame levou para ser processado

    if (data->isInvincible)
    {
        data->invincibilityTimer -= frameTime; // Decrementa o timer com o tempo de frame
        if (data->invincibilityTimer <= 0.0f)
        {
            data->isInvincible = false; // Invencibilidade acabou
            data->invincibilityTimer = 0.0f;
        }
    }

    // Cooldown para aplicar dano periódico enquanto em colisão
    if (data->damageCooldownTimer > 0.0f)
    {
        data->damageCooldownTimer -= frameTime;
    }

    // === 2. Lógica de Movimento e Rotação do Jogador ===

    // Rotação do jogador
    if (data->playerTurningLeft)
    {
        data->playerRotation -= TURN_SPEED_DEGREES;
    }
    if (data->playerTurningRight)
    {
        data->playerRotation += TURN_SPEED_DEGREES;
    }
    data->playerRotation = NormalizeAngle(data->playerRotation); // Mantém o ângulo entre 0 e 360

    // Aceleração/Desaceleração do jogador
    if (data->playerMovingForward)
    {
        data->playerVelocity.x += cosf(data->playerRotation * DEG2RAD) * ACCELERATION_SPEED;
        data->playerVelocity.y += sinf(data->playerRotation * DEG2RAD) * ACCELERATION_SPEED;
    }
    else if (data->playerMovingBackward)
    {
        data->playerVelocity.x -= cosf(data->playerRotation * DEG2RAD) * ACCELERATION_SPEED * 0.5f; // Meia aceleração para trás
        data->playerVelocity.y -= sinf(data->playerRotation * DEG2RAD) * ACCELERATION_SPEED * 0.5f;
    }

    // Arrasto/Fricção (sempre aplicada para desacelerar o carro)
    if (data->playerVelocity.x != 0 || data->playerVelocity.y != 0)
    {
        float speedMagnitude = sqrtf(data->playerVelocity.x * data->playerVelocity.x + data->playerVelocity.y * data->playerVelocity.y);
        if (speedMagnitude > DRAG_FORCE)
        { // Se a velocidade é maior que a força de arrasto
            data->playerVelocity.x -= (data->playerVelocity.x / speedMagnitude) * DRAG_FORCE;
            data->playerVelocity.y -= (data->playerVelocity.y / speedMagnitude) * DRAG_FORCE;
        }
        else
        {
            data->playerVelocity = (Vector2){0.0f, 0.0f}; // Zera a velocidade se for muito baixa
        }
    }

    // Limita a velocidade máxima do jogador
    float currentSpeedMagnitude = sqrtf(data->playerVelocity.x * data->playerVelocity.x + data->playerVelocity.y * data->playerVelocity.y);
    if (currentSpeedMagnitude > MAX_SPEED)
    {
        data->playerVelocity.x = (data->playerVelocity.x / currentSpeedMagnitude) * MAX_SPEED;
        data->playerVelocity.y = (data->playerVelocity.y / currentSpeedMagnitude) * MAX_SPEED;
    }

    Vector2 currentPos = data->playerPixelPos; // Posição do jogador no início do frame (Canto Superior Esquerdo)
    Vector2 desiredPos = {currentPos.x + data->playerVelocity.x,
                          currentPos.y + data->playerVelocity.y}; // Posição que o jogador DESEJA ir neste frame

    // --- Colisão com Bordas do Mapa ---
    // Limita o movimento para que o carro não saia da área do mapa em pixels
    desiredPos.x = Clamp(desiredPos.x, 0.0f, (float)data->mapWidth * TILE_SIZE - carWidth);
    desiredPos.y = Clamp(desiredPos.y, 0.0f, (float)data->mapHeight * TILE_SIZE - carHeight);

    // --- Resolução de Colisão com Paredes do Mapa (Reversão Incremental) ---
    // Testar movimento em X
    Rectangle testRectX = {desiredPos.x, data->playerPixelPos.y, carWidth, carHeight}; // Teste com Y atual
    if (!CheckCollisionWithMapWalls(testRectX, data))
    {
        data->playerPixelPos.x = desiredPos.x; // Aceita o movimento em X
    }
    else
    {
        // Se colidiu em X, reverte o movimento em X até não colidir mais
        data->playerVelocity.x = 0; // Zera a velocidade X
        // Move o jogador de volta, pixel por pixel, até que não haja mais colisão em X
        if (desiredPos.x > data->playerPixelPos.x)
        { // Se estava indo para a direita
            while (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x + 1, data->playerPixelPos.y, carWidth, carHeight}, data))
            {
                data->playerPixelPos.x -= 1.0f; // Recua 1 pixel
            }
        }
        else if (desiredPos.x < data->playerPixelPos.x)
        { // Se estava indo para a esquerda
            while (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x - 1, data->playerPixelPos.y, carWidth, carHeight}, data))
            {
                data->playerPixelPos.x += 1.0f; // Avança 1 pixel
            }
        }
    }

    // Testar movimento em Y (usando o 'playerPixelPos.x' já ajustado)
    Rectangle testRectY = {data->playerPixelPos.x, desiredPos.y, carWidth, carHeight};
    if (!CheckCollisionWithMapWalls(testRectY, data))
    {
        data->playerPixelPos.y = desiredPos.y; // Aceita o movimento em Y
    }
    else
    {
        // Se colidiu em Y, reverte o movimento em Y até não colidir mais
        data->playerVelocity.y = 0; // Zera a velocidade Y
        if (desiredPos.y > data->playerPixelPos.y)
        { // Se estava indo para baixo
            while (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x, data->playerPixelPos.y + 1, carWidth, carHeight}, data))
            {
                data->playerPixelPos.y -= 1.0f;
            }
        }
        else if (desiredPos.y < data->playerPixelPos.y)
        { // Se estava indo para cima
            while (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x, data->playerPixelPos.y - 1, carWidth, carHeight}, data))
            {
                data->playerPixelPos.y += 1.0f;
            }
        }
    }

    // === 3. Lógica da Linha de Chegada ('L') ===
    // Obter o tile central atual do jogador (após a colisão e o movimento)
    int currentPlayerTileX = (int)((data->playerPixelPos.x + carWidth / 2.0f) / TILE_SIZE);
    int currentPlayerTileY = (int)((data->playerPixelPos.y + carHeight / 2.0f) / TILE_SIZE);

    if (currentPlayerTileX >= 0 && currentPlayerTileX < data->mapWidth &&
        currentPlayerTileY >= 0 && currentPlayerTileY < data->mapHeight)
    {
        if (data->map[currentPlayerTileY][currentPlayerTileX] == 'L')
        {
            if (!data->playerOnFinishLine)
            {
                data->voltasConcluidas++;
                printf("Volta %d completada!\n", data->voltasConcluidas);
                data->playerOnFinishLine = true;
            }
        }
        else
        {
            data->playerOnFinishLine = false;
        }
    }

    // === 4. Lógica de Atualização para CADA Inimigo ===
    for (int i = 0; i < data->numEnemies; i++)
    { // <--- LOOP PRINCIPAL DOS INIMIGOS
        Vector2 currentEnemyPos = data->enemyPixelPos[i];

        // Perseguição: Calcula o vetor de direção do inimigo atual para o jogador
        Vector2 directionToPlayer = {
            data->playerPixelPos.x - data->enemyPixelPos[i].x,
            data->playerPixelPos.y - data->enemyPixelPos[i].y};

        float distance = sqrtf(directionToPlayer.x * directionToPlayer.x + directionToPlayer.y * directionToPlayer.y);

        if (distance > TILE_SIZE * 0.5f)
        { // Se o inimigo não está muito perto do jogador (evita tremelique quando muito próximo)
            // Normaliza o vetor de direção
            directionToPlayer.x /= distance;
            directionToPlayer.y /= distance;

            // Calcula o ângulo para onde o inimigo deve girar (para apontar para o jogador)
            float targetAngle = atan2f(directionToPlayer.y, directionToPlayer.x) * RAD2DEG;
            targetAngle = NormalizeAngle(targetAngle);

            // Ajusta a rotação do inimigo suavemente
            float angleDiff = targetAngle - data->enemyRotation[i];
            if (angleDiff > 180.0f)
                angleDiff -= 360.0f;
            if (angleDiff < -180.0f)
                angleDiff += 360.0f;

            // Limita a velocidade de rotação do inimigo
            if (fabsf(angleDiff) > TURN_SPEED_DEGREES)
            {
                if (angleDiff > 0)
                    data->enemyRotation[i] += TURN_SPEED_DEGREES;
                else
                    data->enemyRotation[i] -= TURN_SPEED_DEGREES;
            }
            else
            { // Se a diferença é pequena, apenas ajusta para o ângulo alvo
                data->enemyRotation[i] = targetAngle;
            }
            data->enemyRotation[i] = NormalizeAngle(data->enemyRotation[i]);

            // Acelera o inimigo na sua direção atual (para perseguição)
            data->enemyVelocity[i].x += cosf(data->enemyRotation[i] * DEG2RAD) * ACCELERATION_SPEED * ENEMY_SPEED_MULTIPLIER;
            data->enemyVelocity[i].y += sinf(data->enemyRotation[i] * DEG2RAD) * ACCELERATION_SPEED * ENEMY_SPEED_MULTIPLIER;
        }
        else
        { // Se o inimigo está muito perto, ele desacelera ou para
            data->enemyVelocity[i] = (Vector2){0.0f, 0.0f};
        }

        // Arrasto/Fricção para o inimigo
        if (data->enemyVelocity[i].x != 0 || data->enemyVelocity[i].y != 0)
        {
            float enemySpeedMagnitude = sqrtf(data->enemyVelocity[i].x * data->enemyVelocity[i].x + data->enemyVelocity[i].y * data->enemyVelocity[i].y);
            if (enemySpeedMagnitude > DRAG_FORCE)
            {
                data->enemyVelocity[i].x -= (data->enemyVelocity[i].x / enemySpeedMagnitude) * DRAG_FORCE;
                data->enemyVelocity[i].y -= (data->enemyVelocity[i].y / enemySpeedMagnitude) * DRAG_FORCE;
            }
            else
            {
                data->enemyVelocity[i] = (Vector2){0.0f, 0.0f};
            }
        }
        // Limita velocidade máxima do inimigo
        float currentEnemySpeedMagnitude = sqrtf(data->enemyVelocity[i].x * data->enemyVelocity[i].x + data->enemyVelocity[i].y * data->enemyVelocity[i].y);
        if (currentEnemySpeedMagnitude > MAX_SPEED * ENEMY_SPEED_MULTIPLIER)
        {
            data->enemyVelocity[i].x = (data->enemyVelocity[i].x / currentEnemySpeedMagnitude) * (MAX_SPEED * ENEMY_SPEED_MULTIPLIER);
            data->enemyVelocity[i].y = (data->enemyVelocity[i].y / currentEnemySpeedMagnitude) * (MAX_SPEED * ENEMY_SPEED_MULTIPLIER);
        }

        Vector2 desiredEnemyPos = {currentEnemyPos.x + data->enemyVelocity[i].x,
                                   currentEnemyPos.y + data->enemyVelocity[i].y};

        // Colisão do inimigo com bordas do mapa (igual ao jogador)
        desiredEnemyPos.x = Clamp(desiredEnemyPos.x, 0.0f, (float)data->mapWidth * TILE_SIZE - carWidth);
        desiredEnemyPos.y = Clamp(desiredEnemyPos.y, 0.0f, (float)data->mapHeight * TILE_SIZE - carHeight);

        // --- Colisão do Inimigo com Paredes (Reversão Incremental) ---
        // Testar movimento em X para o inimigo
        Rectangle testEnemyRectX = {desiredEnemyPos.x, data->enemyPixelPos[i].y, carWidth, carHeight}; // currentEnemyPos.y para testar apenas o movimento X
        if (!CheckCollisionWithMapWalls(testEnemyRectX, data))
        {
            data->enemyPixelPos[i].x = desiredEnemyPos.x;
        }
        else
        {
            data->enemyVelocity[i].x = 0; // Zera velocidade X
            if (desiredEnemyPos.x > data->enemyPixelPos[i].x)
            { // Se estava indo para a direita
                while (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x + 1, data->enemyPixelPos[i].y, carWidth, carHeight}, data))
                {
                    data->enemyPixelPos[i].x -= 1.0f; // Recua 1 pixel
                }
            }
            else if (desiredEnemyPos.x < data->enemyPixelPos[i].x)
            { // Se estava indo para a esquerda
                while (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x - 1, data->enemyPixelPos[i].y, carWidth, carHeight}, data))
                {
                    data->enemyPixelPos[i].x += 1.0f; // Avança 1 pixel
                }
            }
        }

        // Testar movimento em Y para o inimigo
        Rectangle testEnemyRectY = {data->enemyPixelPos[i].x, desiredEnemyPos.y, carWidth, carHeight}; // data->enemyPixelPos[i].x já ajustado
        if (!CheckCollisionWithMapWalls(testEnemyRectY, data))
        {
            data->enemyPixelPos[i].y = desiredEnemyPos.y;
        }
        else
        {
            data->enemyVelocity[i].y = 0; // Zera velocidade Y
            if (desiredEnemyPos.y > data->enemyPixelPos[i].y)
            { // Se estava indo para baixo
                while (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x, data->enemyPixelPos[i].y + 1, carWidth, carHeight}, data))
                {
                    data->enemyPixelPos[i].y -= 1.0f;
                }
            }
            else if (desiredEnemyPos.y < data->enemyPixelPos[i].y)
            { // Se estava indo para cima
                while (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x, data->enemyPixelPos[i].y - 1, carWidth, carHeight}, data))
                {
                    data->enemyPixelPos[i].y += 1.0f;
                }
            }
        }
    } // Fim do loop for (int i = 0; i < data->numEnemies; i++)

    // === 5. Colisão entre Jogador e CADA Inimigo (com resolução de empurrão + correção de parede) ===
    Rectangle playerRect = {data->playerPixelPos.x, data->playerPixelPos.y, carWidth, carHeight};

    for (int i = 0; i < data->numEnemies; i++)
    { // <--- NOVO LOOP AQUI para colisão jogador vs. inimigo [i]
        Rectangle enemyRect = {data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight};

        if (CheckCollisionRecs(playerRect, enemyRect))
        {
            // Verifica se o jogador pode levar dano (não invencível e cooldown de dano pronto)
            if (!data->isInvincible && data->damageCooldownTimer <= 0.0f)
            {
                data->vidaJogador -= 1; // Causa dano
                printf("Jogador colidiu com inimigo %d! Vida: %d\n", i, data->vidaJogador);

                // Ativa invencibilidade e reseta cooldown de dano
                data->isInvincible = true;
                data->invincibilityTimer = data->invincibilityDuration;
                data->damageCooldownTimer = data->damageCooldownDuration;
            }

            if (data->vidaJogador <= 0)
            {
                printf("Game Over! Vida zerada.\n");
                *telaAtual = MENU;
                // Opcional: ReiniciarJogo(data);
            }

            // Resolução de colisão com empurrão
            Rectangle overlap = GetCollisionRec(playerRect, enemyRect);

            float pushX = 0;
            float pushY = 0;

            // Guarda as posições antes do empurrão para usar na re-verificação de parede
            Vector2 originalPlayerPos = data->playerPixelPos;
            Vector2 originalEnemyPos_i = data->enemyPixelPos[i]; // Guarda a pos original do inimigo atual

            // Empurra os carros para fora um do outro (divide o overlap)
            if (overlap.width < overlap.height)
            { // Colisão mais na horizontal
                pushX = overlap.width / 2.0f;
                if (playerRect.x < enemyRect.x)
                { // Jogador está à esquerda do inimigo
                    pushX = -pushX;
                }
                data->playerPixelPos.x += pushX;
                data->enemyPixelPos[i].x -= pushX;
            }
            else
            { // Senão, empurrar verticalmente
                pushY = overlap.height / 2.0f;
                if (playerRect.y < enemyRect.y)
                { // Jogador está acima do inimigo
                    pushY = -pushY;
                }
                data->playerPixelPos.y += pushY;
                data->enemyPixelPos[i].y -= pushY;
            }

            // === CORREÇÃO CRUCIAL: Re-verificar e resolver colisão com PAREDES após o empurrão ===
            // Isso impede que um carro seja empurrado para dentro de uma parede pelo outro.

            // Re-verificar e resolver colisão do JOGADOR com paredes (após o empurrão do inimigo)
            // 1. Clamp para limites do mapa (para a posição APÓS o empurrão entre carros)
            data->playerPixelPos.x = Clamp(data->playerPixelPos.x, 0.0f, (float)data->mapWidth * TILE_SIZE - carWidth);
            data->playerPixelPos.y = Clamp(data->playerPixelPos.y, 0.0f, (float)data->mapHeight * TILE_SIZE - carHeight);

            // 2. Testar novamente colisão com paredes para o jogador (usando a nova posição)
            // Testar X
            Rectangle playerFinalTestRectX = {data->playerPixelPos.x, originalPlayerPos.y, carWidth, carHeight}; // originalPlayerPos.y para o teste X
            if (CheckCollisionWithMapWalls(playerFinalTestRectX, data))
            {
                data->playerVelocity.x = 0; // Zera velocidade X
                if (playerFinalTestRectX.x < originalPlayerPos.x)
                { // Se o empurrão o moveu para a esquerda (originalmente)
                    while (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x - 1, data->playerPixelPos.y, carWidth, carHeight}, data))
                    {
                        data->playerPixelPos.x += 1.0f;
                    }
                }
                else
                { // Se o empurrão o moveu para a direita (originalmente)
                    while (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x + 1, data->playerPixelPos.y, carWidth, carHeight}, data))
                    {
                        data->playerPixelPos.x -= 1.0f;
                    }
                }
            }
            // Testar Y
            Rectangle playerFinalTestRectY = {data->playerPixelPos.x, data->playerPixelPos.y, carWidth, carHeight}; // Usa o X já ajustado
            if (CheckCollisionWithMapWalls(playerFinalTestRectY, data))
            {
                data->playerVelocity.y = 0; // Zera velocidade Y
                if (playerFinalTestRectY.y < originalPlayerPos.y)
                { // Se o empurrão o moveu para cima
                    while (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x, data->playerPixelPos.y - 1, carWidth, carHeight}, data))
                    {
                        data->playerPixelPos.y += 1.0f;
                    }
                }
                else
                { // Se o empurrão o moveu para baixo
                    while (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x, data->playerPixelPos.y + 1, carWidth, carHeight}, data))
                    {
                        data->playerPixelPos.y -= 1.0f;
                    }
                }
            }

            // Repetir a verificação e resolução para o INIMIGO ATUAL (i) com paredes
            Rectangle enemyRectAfterPush = {data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight};

            enemyRectAfterPush.x = Clamp(enemyRectAfterPush.x, 0.0f, (float)data->mapWidth * TILE_SIZE - carWidth);
            enemyRectAfterPush.y = Clamp(enemyRectAfterPush.y, 0.0f, (float)data->mapHeight * TILE_SIZE - carHeight);
            data->enemyPixelPos[i] = (Vector2){enemyRectAfterPush.x, enemyRectAfterPush.y};

            // Testar X para o inimigo
            Rectangle enemyFinalTestRectX = {data->enemyPixelPos[i].x, originalEnemyPos_i.y, carWidth, carHeight};
            if (CheckCollisionWithMapWalls(enemyFinalTestRectX, data))
            {
                data->enemyVelocity[i].x = 0;
                if (enemyFinalTestRectX.x < originalEnemyPos_i.x)
                { // Empurrado para a esquerda
                    while (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x - 1, data->enemyPixelPos[i].y, carWidth, carHeight}, data))
                    {
                        data->enemyPixelPos[i].x += 1.0f;
                    }
                }
                else
                { // Empurrado para a direita
                    while (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x + 1, data->enemyPixelPos[i].y, carWidth, carHeight}, data))
                    {
                        data->enemyPixelPos[i].x -= 1.0f;
                    }
                }
            }

            // Testar Y para o inimigo
            Rectangle enemyFinalTestRectY = {data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight};
            if (CheckCollisionWithMapWalls(enemyFinalTestRectY, data))
            {
                data->enemyVelocity[i].y = 0;
                if (enemyFinalTestRectY.y < originalEnemyPos_i.y)
                { // Empurrado para cima
                    while (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x, data->enemyPixelPos[i].y - 1, carWidth, carHeight}, data))
                    {
                        data->enemyPixelPos[i].y += 1.0f;
                    }
                }
                else
                { // Empurrado para baixo
                    while (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x, data->enemyPixelPos[i].y + 1, carWidth, carHeight}, data))
                    {
                        data->enemyPixelPos[i].y -= 1.0f;
                    }
                }
            }
        } // Fim do if (CheckCollisionRecs(playerRect, enemyRect))
    } // Fim do loop for (int i = 0; i < data->numEnemies; i++)

    // === 6. Retorno ao Menu ===
    if (IsKeyPressed(KEY_BACKSPACE))
    {
        *telaAtual = MENU;
    }
}