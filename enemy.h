#ifndef ENEMY_H
#define ENEMY_H

#include "game_data.h"

// Atualiza a IA, física e posição de todos os inimigos
void AtualizarInimigos(GameData *data, float frameTime);

// Desenha todos os carros inimigos na tela
void DesenharInimigos(GameData *data, float offsetX, float offsetY);

#endif // ENEMY_H