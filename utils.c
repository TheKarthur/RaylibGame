#include "utils.h"

void MostrarTextoCentral(const char *texto, int y, int fontSize, Color cor, int screenWidth)
{
    int textWidth = MeasureText(texto, fontSize);
    DrawText(texto, (screenWidth - textWidth) / 2, y, fontSize, cor);
}

// --- NOVA FUNÇÃO ---
// Retorna o sufixo ordinal ("st", "nd", "rd", "th") para um número.
const char *GetOrdinalSuffix(int number)
{
    if (number % 100 >= 11 && number % 100 <= 13)
    {
        return "th";
    }
    switch (number % 10)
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