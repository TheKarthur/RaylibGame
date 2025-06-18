#ifndef RACE_LOGIC_H
#define RACE_LOGIC_H

#include "game_data.h"

// Analisa o mapa para encontrar a posição, orientação e direção da linha de chegada.
void AnalisarLinhaChegada(GameData *data);

// Verifica se o jogador ou os inimigos cruzaram a linha de chegada e atualiza a contagem de voltas.
void AtualizarLogicaDeVoltas(GameData *data);

#endif // RACE_LOGIC_H