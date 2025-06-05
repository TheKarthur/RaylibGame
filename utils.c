#include "utils.h" 

void MostrarTextoCentral(const char *texto, int y, int fontSize, Color cor, int screenWidth) {
    int textWidth = MeasureText(texto, fontSize);
    DrawText(texto, (screenWidth - textWidth) / 2, y, fontSize, cor);
}