#ifndef UTILS_H
#define UTILS_H

#include <raylib.h>
#include "types.h"

// Declarações de funções
void ShowCenterText(const char *text, int yOffset, int fontSize, Color color, int screenWidth);
const char *GetOrdinalSuffix(int n);
void DrawHealthBar(Vector2 position, float width, int health, bool hasShield);

#endif // UTILS_H