// map_loader.h
#ifndef MAP_LOADER_H
#define MAP_LOADER_H

#include <stdbool.h>   // Para o tipo bool
#include "game_data.h" // Para a struct GameData
#include "types.h"     // Para MAX_MAP_WIDTH, MAX_MAP_HEIGHT, Posicao

// Função para carregar um mapa de um arquivo de texto para a GameData
bool LoadMapFromFile(const char *filename, GameData *data);
void DiscoverAvailableMaps(GameData *data);

#endif // MAP_LOADER_H