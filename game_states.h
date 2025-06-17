// game_states.h
#ifndef GAME_STATES_H
#define GAME_STATES_H

#include <stdbool.h>   // Para o tipo bool
#include <raylib.h>    // Para Color, Rectangle (mas raylib.h já é incluído via types.h para Vector2)
#include "game_data.h" // Para a struct GameData
#include "types.h"     // Para TILE_SIZE, Posicao (já incluído via game_data.h, mas por clareza)

// As dimensões da tela agora estão na GameData, não há mais globais externas aqui.

typedef enum
{
    MENU,
    MAPA,
    JOGO
} TelaJogo;

// Protótipos das funções de exibição (Mostrar)
void MostrarMenu(bool jogoIniciado, GameData *data);
void MostrarMapa(GameData *data);
void MostrarJogo(int mapaAtual, GameData *data);

// Protótipos das funções de atualização (Atualizar)
void AtualizarMenu(TelaJogo *telaAtual, bool jogoIniciado, GameData *data);
void AtualizarMapa(TelaJogo *telaAtual, int *mapaAtual, bool *jogoIniciado, GameData *data);
void AtualizarJogo(TelaJogo *telaAtual, GameData *data);

// Função para reiniciar o estado do jogo (posições, vida, etc.)
void ReiniciarJogo(GameData *data);

// Função auxiliar para verificar colisão de um retângulo com paredes do mapa
bool CheckCollisionWithMapWalls(Rectangle rect, GameData *data);

#endif // GAME_STATES_H