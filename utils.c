#include "utils.h"
#include <stdio.h>
#include <string.h>

void ShowCenterText(const char *text, int yOffset, int fontSize, Color color, int screenWidth)
{
    int textWidth = MeasureText(text, fontSize);
    int x = (screenWidth - textWidth) / 2;
    DrawText(text, x, yOffset, fontSize, color);
}

const char *GetOrdinalSuffix(int n)
{
    if (n % 100 >= 11 && n % 100 <= 13)
        return "th";
    switch (n % 10)
    {
    case 1:
        return "st";
    case 2:
        return "nd";
    case 3:
        return "rd";
    default:
        return "th";
    }
}

void DrawHealthBar(Vector2 position, float width, int health, bool hasShield)
{
    float barHeight = 6.0f;
    float healthRatio = (float)health / 100.0f;
    float greenWidth = width * healthRatio;

    // Fundo vermelho (vida perdida)
    DrawRectangleV(position, (Vector2){width, barHeight}, RED);
    // Frente verde (vida atual)
    DrawRectangleV(position, (Vector2){greenWidth, barHeight}, GREEN);
    // Contorno preto
    DrawRectangleLinesEx((Rectangle){position.x, position.y, width, barHeight}, 1, BLACK);

    // Barra de escudo
    if (hasShield)
    {
        float shieldBarHeight = 3.0f;
        Vector2 shieldPos = {position.x, position.y + barHeight + 1};
        DrawRectangleV(shieldPos, (Vector2){width, shieldBarHeight}, BLUE);
        DrawRectangleLinesEx((Rectangle){shieldPos.x, shieldPos.y, width, shieldBarHeight}, 1, BLACK);
    }
}