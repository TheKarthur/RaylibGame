#ifndef UTILS_H
#define UTILS_H

#include <raylib.h>

void MostrarTextoCentral(const char *texto, int y, int fontSize, Color cor, int screenWidth);
const char *GetOrdinalSuffix(int number); // <-- NOVA FUNÇÃO

#endif // UTILS_H