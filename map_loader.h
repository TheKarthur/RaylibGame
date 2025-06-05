#ifndef MAP_LOADER_H
#define MAP_LOADER_H

#include <stdbool.h>
#include "types.h"     // Para MAX_MAP_WIDTH, MAX_MAP_HEIGHT, TILE_SIZE, Posicao
#include "game_data.h" // Para a struct GameData

// A funcao de carregamento agora recebe um ponteiro para GameData
bool CarregarMapaDoArquivo(const char *nomeArquivo, GameData *data);

#endif