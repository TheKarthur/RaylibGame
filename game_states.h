#ifndef GAME_STATES_H
#define GAME_STATES_H

#include "game_data.h"

// Enum para os diferentes estados/telas do jogo
typedef enum
{
    MENU,
    MAPA,
    JOGO
} TelaJogo;

// --- Protótipos das Funções de Estado ---

// Funções de exibição (Mostrar/Desenhar)
void MostrarMenu(bool jogoIniciado, GameData *data);
void MostrarMapa(GameData *data);
void MostrarJogo(int mapaAtual, GameData *data);

// Funções de atualização (Lógica)
void AtualizarMenu(TelaJogo *telaAtual, bool jogoIniciado, GameData *data);
void AtualizarMapa(TelaJogo *telaAtual, int *mapaAtual, bool *jogoIniciado, GameData *data);
void AtualizarJogo(TelaJogo *telaAtual, GameData *data);

// --- Protótipos das Funções Auxiliares ---

// Reinicia o estado do jogo (posições, vida, etc.) ao carregar um mapa
void ReiniciarJogo(GameData *data);

// Verifica colisão de um retângulo com as paredes do mapa (usado por player.c e enemy.c)
bool CheckCollisionWithMapWalls(Rectangle rect, GameData *data);

#endif // GAME_STATES_H