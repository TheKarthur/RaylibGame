#ifndef PLAYER_H
#define PLAYER_H

#include "game_data.h"

// Processa o input e atualiza a física e posição do jogador
void AtualizarJogador(GameData *data); // <--- CORREÇÃO AQUI

// Desenha o carro do jogador na tela
void DesenharJogador(GameData *data, float offsetX, float offsetY);

#endif // PLAYER_H