#ifndef RACE_LOGIC_H
#define RACE_LOGIC_H

#include "game_data.h"

// Analisa o mapa para encontrar a posição, orientação e direção da row de chegada.
void AnalyzeFinishLine(GameData *data);

// Verifica se o jogador ou os inimigos cruzaram a row de chegada e atualiza a contagem de voltas.
void RefreshLapLogic(GameData *data);

#endif // RACE_LOGIC_H