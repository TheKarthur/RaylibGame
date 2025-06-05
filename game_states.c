// game_states.c
#include "game_states.h"
#include "utils.h"
#include "map_loader.h" // Para a funcao CarregarMapaDoArquivo
#include "game_data.h"  // Para a struct GameData
#include "types.h"      // Para TILE_SIZE, Posicao
#include <stdio.h>      // Para printf

// Definicao das constantes globais (apenas aqui)
const int screenWidth = 800;
const int screenHeight = 600;

// --- Implementacao das funcoes de exibicao ---
void MostrarMenu(bool jogoIniciado) {
    MostrarTextoCentral("== MENU PRINCIPAL ==", 50, 40, YELLOW, screenWidth);
    MostrarTextoCentral("Pressione N para Novo Jogo", 120, 28, RAYWHITE, screenWidth);
    MostrarTextoCentral("Pressione S para Salvar Jogo", 180, 28, RAYWHITE, screenWidth);
    MostrarTextoCentral("Pressione C para Carregar Jogo", 240, 28, RAYWHITE, screenWidth);
    MostrarTextoCentral("Pressione Q para Sair", 300, 28, RAYWHITE, screenWidth);

    if (jogoIniciado)
        MostrarTextoCentral("Pressione ENTER para Continuar Jogo", 360, 28, LIGHTGRAY, screenWidth);
}

void MostrarMapa(void) {
    MostrarTextoCentral("== SELECIONE O MAPA ==", 50, 40, GREEN, screenWidth);
    MostrarTextoCentral("Mapa 1 (tecla 1)", 160, 28, RAYWHITE, screenWidth);
    MostrarTextoCentral("Mapa 2 (tecla 2)", 220, 28, RAYWHITE, screenWidth);
    MostrarTextoCentral("Pressione BACKSPACE para voltar", 300, 24, GRAY, screenWidth);
}

// TODO: Carregar Texturas de tiles (ex: texPista, texParede) aqui ou em uma funcao InitGameAssets()
// Para simplicidade, vou usar DrawRectangle para os tiles. Deverá ser substituido por texturas depois.

void MostrarJogo(int mapaAtual, GameData *data) {
    // 1. Calcular o tamanho total do mapa em pixels
    float mapaTotalLarguraPx = (float)data->mapWidth * TILE_SIZE;  // Usa data->mapWidth
    float mapaTotalAlturaPx = (float)data->mapHeight * TILE_SIZE; // Usa data->mapHeight

    // 2. Calcular os offsets para centralizacao
    float offsetX = (screenWidth - mapaTotalLarguraPx) / 2.0f;
    float offsetY = (screenHeight - mapaTotalAlturaPx) / 2.0f;

    // Desenha o mapa
    for (int y = 0; y < data->mapHeight; y++) {
        for (int x = 0; x < data->mapWidth; x++) {
            Rectangle destRect = { offsetX + (float)x * TILE_SIZE, offsetY + (float)y * TILE_SIZE, TILE_SIZE, TILE_SIZE };
            char tileChar = data->map[y][x];

            Color tileColor = WHITE; // Default
            switch (tileChar) {
                case ' ': // Pista
                    tileColor = LIGHTGRAY;
                    break;
                case 'p': // Parede
                    tileColor = BROWN;
                    break;
                case 'L': // Linha de Chegada
                    tileColor = RAYWHITE;
                    DrawRectangleRec(destRect, tileColor);
                    // Desenha um padrao para a linha de chegada
                    DrawLine((int)destRect.x, (int)destRect.y, (int)destRect.x + TILE_SIZE, (int)destRect.y + TILE_SIZE, BLACK);
                    DrawLine((int)destRect.x, (int)destRect.y + TILE_SIZE, (int)destRect.x + TILE_SIZE, (int)destRect.y, BLACK);
                    break;
                case 'j': // Posição inicial do jogador (desenha a pista por baixo)
                case 'i': // Posição inicial do inimigo (desenha a pista por baixo)
                    tileColor = LIGHTGRAY; // Desenha a pista por baixo
                    break;
            }
            if (tileChar != 'L') {
                DrawRectangleRec(destRect, tileColor);
            }
        }
    }

    // Desenha o jogador e o inimigo em suas posicoes ATUAIS da GameData
    DrawRectangle(offsetX + data->posJogadorAtual.x * TILE_SIZE, offsetY + data->posJogadorAtual.y * TILE_SIZE, TILE_SIZE, TILE_SIZE, RED);
    DrawRectangle(offsetX + data->posInimigoAtual.x * TILE_SIZE, offsetY + data->posInimigoAtual.y * TILE_SIZE, TILE_SIZE, TILE_SIZE, GREEN);

    // Exibe vida e voltas
    char vidaText[30];
    sprintf(vidaText, "Vida: %d", data->vidaJogador);
    DrawText(vidaText, 10, screenHeight - 30, 20, RAYWHITE); // Inferior esquerdo

    char voltasText[30];
    sprintf(voltasText, "Voltas: %d", data->voltasConcluidas);
    DrawText(voltasText, screenWidth - MeasureText(voltasText, 20) - 10, screenHeight - 30, 20, RAYWHITE); // Inferior direito

    // Ajuste tambem a posicao do texto inferior se ele for fixo no final da tela
    MostrarTextoCentral("Pressione BACKSPACE para voltar ao menu", screenHeight - 50, 24, GRAY, screenWidth);
}

// --- Implementacao das funcoes de atualizacao ---

// Nova função para reiniciar o estado do jogo (chamada ao carregar um novo mapa ou reiniciar)
void ReiniciarJogo(GameData *data) {
    // Redefine a posição atual do jogador e inimigo para as posições iniciais do mapa
    data->posJogadorAtual = data->posJogadorInicial;
    data->posInimigoAtual = data->posInimigoInicial;

    // Reseta a vida, voltas e outros estados do jogo
    data->vidaJogador = 100; // Vida inicial
    data->voltasConcluidas = 0; // Voltas inicias
    // Adicione aqui qualquer outra variável que precise ser resetada
}

void AtualizarMenu(TelaJogo *telaAtual, bool jogoIniciado) {
    if (IsKeyPressed(KEY_N)) {
        *telaAtual = MAPA;
    } else if (IsKeyPressed(KEY_S)) {
        printf("Salvar jogo (ainda nao implementado)\n");
    } else if (IsKeyPressed(KEY_C)) {
        printf("Carregar jogo (ainda nao implementado)\n");
    } else if (IsKeyPressed(KEY_Q)) {
        CloseWindow();
    } else if (jogoIniciado && IsKeyPressed(KEY_ENTER)) {
        *telaAtual = JOGO;
    }
}

// Funcao AtualizarMapa AGORA RECEBE GameData*
void AtualizarMapa(TelaJogo *telaAtual, int *mapaAtual, bool *jogoIniciado, GameData *data) {
    if (IsKeyPressed(KEY_ONE)) {
        *mapaAtual = 1;
        if (CarregarMapaDoArquivo("pista1.txt", data)) { // Passa a GameData para o carregador
            *telaAtual = JOGO;
            *jogoIniciado = true;
            ReiniciarJogo(data); // Chama a nova funcao ReiniciarJogo!
        }
    } else if (IsKeyPressed(KEY_TWO)) {
        *mapaAtual = 2;
        if (CarregarMapaDoArquivo("pista2.txt", data)) { // Passa a GameData para o carregador
            *telaAtual = JOGO;
            *jogoIniciado = true;
            ReiniciarJogo(data); // Chama a nova funcao ReiniciarJogo!
        }
    } else if (IsKeyPressed(KEY_BACKSPACE)) {
        *telaAtual = MENU;
    }
}

// Funcao AtualizarJogo AGORA RECEBE GameData*
void AtualizarJogo(TelaJogo *telaAtual, GameData *data) {
    // === 1. Lógica de Movimento do Jogador ===
    int nextX = data->posJogadorAtual.x;
    int nextY = data->posJogadorAtual.y;
    bool moved = false; // Flag para saber se o jogador tentou se mover

    if (IsKeyPressed(KEY_UP)) {
        nextY--;
        moved = true;
    } else if (IsKeyPressed(KEY_DOWN)) {
        nextY++;
        moved = true;
    } else if (IsKeyPressed(KEY_LEFT)) {
        nextX--;
        moved = true;
    } else if (IsKeyPressed(KEY_RIGHT)) {
        nextX++;
        moved = true;
    }

    if (moved) {
        // Verifica se a proxima posição está dentro dos limites do mapa
        if (nextX >= 0 && nextX < data->mapWidth && nextY >= 0 && nextY < data->mapHeight) {
            char targetTile = data->map[nextY][nextX]; // Acessa o mapa da GameData

            // Verifica colisão com paredes ('p')
            if (targetTile == 'p') {
                // printf("Colisao com parede! Nao pode mover.\n"); // Opcional: imprimir colisao
                // Jogador nao se move
            } else {
                // Move o jogador
                data->posJogadorAtual.x = nextX;
                data->posJogadorAtual.y = nextY;

                // === 2. Lógica da Linha de Chegada ('L') ===
                if (targetTile == 'L') {
                    data->voltasConcluidas++;
                    printf("Volta %d completada!\n", data->voltasConcluidas);
                }
                // Adicione lógica para coletar itens, interagir com inimigos, etc.
            }
        } else {
            // printf("Tentou mover para fora do mapa!\n"); // Opcional: imprimir tentativa fora do mapa
        }
    }

    // === 3. Lógica do Inimigo (Exemplo: Inimigo simples que se move aleatoriamente) ===
    if (GetRandomValue(0, 60) == 0) { // Tenta mover a cada 60 frames (aprox 1 vez por segundo)
        int inimigoNextX = data->posInimigoAtual.x;
        int inimigoNextY = data->posInimigoAtual.y;

        int direction = GetRandomValue(0, 3); // 0: cima, 1: baixo, 2: esq, 3: dir
        if (direction == 0) inimigoNextY--;
        else if (direction == 1) inimigoNextY++;
        else if (direction == 2) inimigoNextX--;
        else if (direction == 3) inimigoNextX++;

        if (inimigoNextX >= 0 && inimigoNextX < data->mapWidth && inimigoNextY >= 0 && inimigoNextY < data->mapHeight) {
            char targetTile = data->map[inimigoNextY][inimigoNextX]; // Acessa o mapa da GameData
            if (targetTile != 'p' && targetTile != 'L') { // Inimigo nao entra em parede nem linha de chegada
                data->posInimigoAtual.x = inimigoNextX;
                data->posInimigoAtual.y = inimigoNextY;
            }
        }
    }

    // === 4. Lógica de Dano/Vida (Exemplo: Dano ao colidir com inimigo) ===
    // Verificacao de colisao entre jogador e inimigo
    if (data->posJogadorAtual.x == data->posInimigoAtual.x && data->posJogadorAtual.y == data->posInimigoAtual.y) {
        data->vidaJogador -= 1; // Pequeno dano
        // printf("Jogador colidiu com inimigo! Vida: %d\n", data->vidaJogador); // Opcional: imprimir colisao
        if (data->vidaJogador <= 0) {
            printf("Game Over! Vida zerada.\n");
            *telaAtual = MENU; // Volta para o menu
            // Nao chamamos ReiniciarJogo aqui, pois ele será chamado quando um novo mapa for selecionado
            // (se o jogador decidir jogar novamente).
        }
    }

    // === 5. Retorno ao Menu ===
    if (IsKeyPressed(KEY_BACKSPACE)) {
        *telaAtual = MENU;
    }
}