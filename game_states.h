// game_states.h
#ifndef GAME_STATES_H
#define GAME_STATES_H

#include <stdbool.h>
#include <raylib.h>
#include "game_data.h" // Para a struct GameData
#include "types.h"     // Para TILE_SIZE e Posicao

// Constantes de tela
extern const int screenWidth;
extern const int screenHeight; // Era 'int screenHeight;', corrigido para 'const int screenHeight;'

typedef enum {
    MENU,
    MAPA,
    JOGO
} TelaJogo;

void MostrarMenu(bool jogoIniciado);
void MostrarMapa(void);
void MostrarJogo(int mapaAtual, GameData *data); // Agora recebe GameData*

void AtualizarMenu(TelaJogo *telaAtual, bool jogoIniciado);
void AtualizarMapa(TelaJogo *telaAtual, int *mapaAtual, bool *jogoIniciado, GameData *data); // Agora recebe GameData*
void AtualizarJogo(TelaJogo *telaAtual, GameData *data); // Agora recebe GameData*
void ReiniciarJogo(GameData *data); // Nova função para reiniciar o estado do jogo (declarada aqui)

#endif // GAME_STATES_H