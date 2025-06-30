#ifndef SAVE_LOAD_H
#define SAVE_LOAD_H

#include "game_data.h"
#include <stdbool.h>

#define NUM_SAVE_SLOTS 3

bool SaveGame(GameData *data, int slotNumber);

bool LoadGame(GameData *data, int slotNumber);

bool SaveSlotExists(int slotNumber);

#endif // SAVE_LOAD_H