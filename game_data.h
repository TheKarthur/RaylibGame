// game_data.h (Atualizado)
#ifndef GAME_DATA_H
#define GAME_DATA_H

#include "types.h" // Inclui o novo arquivo de tipos básicos

// Estrutura para manter todos os dados do jogo
typedef struct {
    char map[MAX_MAP_HEIGHT][MAX_MAP_WIDTH]; // O mapa em si
    int mapWidth;                            // Largura do mapa carregado
    int mapHeight;                           // Altura do mapa carregado

    Posicao posJogadorInicial;               // Posicao inicial do jogador lida do mapa
    Posicao posInimigoInicial;               // Posicao inicial do inimigo lida do mapa

    Posicao posJogadorAtual;                 // Posicao atual do jogador no jogo
    Posicao posInimigoAtual;                 // Posicao atual do inimigo no jogo

    int vidaJogador;
    int voltasConcluidas;

} GameData;

#endif // GAME_DATA_H