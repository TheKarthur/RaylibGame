#include <stdio.h>
#include <stdbool.h>
#include <raylib.h>

typedef enum {
    MENU,
    MAPA,
    JOGO
} TelaJogo;

const int screenWidth = 800;
const int screenHeight = 600;

void MostrarTextoCentral(const char *texto, int y, int fontSize, Color cor) {
    int textWidth = MeasureText(texto, fontSize);
    DrawText(texto, (screenWidth - textWidth) / 2, y, fontSize, cor);
}

void MostrarMenu(bool jogoIniciado) {
    MostrarTextoCentral("== MENU PRINCIPAL ==", 50, 40, YELLOW);
    MostrarTextoCentral("Pressione N para Novo Jogo", 120, 28, RAYWHITE);
    MostrarTextoCentral("Pressione S para Salvar Jogo", 180, 28, RAYWHITE);
    MostrarTextoCentral("Pressione C para Carregar Jogo", 240, 28, RAYWHITE);
    MostrarTextoCentral("Pressione Q para Sair", 300, 28, RAYWHITE);

    if (jogoIniciado)
        MostrarTextoCentral("Pressione ENTER para Continuar Jogo", 360, 28, LIGHTGRAY);
}

void MostrarMapa(void) {
    MostrarTextoCentral("== SELECIONE O MAPA ==", 50, 40, GREEN);
    MostrarTextoCentral("Mapa 1 (tecla 1)", 160, 28, RAYWHITE);
    MostrarTextoCentral("Mapa 2 (tecla 2)", 220, 28, RAYWHITE);
    MostrarTextoCentral("Pressione BACKSPACE para voltar", 300, 24, GRAY);
}

void MostrarJogo(int mapaAtual) {
    if (mapaAtual == 1)
        MostrarTextoCentral("Jogo rodando no Mapa 1", 200, 30, SKYBLUE);
    else if (mapaAtual == 2)
        MostrarTextoCentral("Jogo rodando no Mapa 2", 200, 30, ORANGE);

    MostrarTextoCentral("Pressione BACKSPACE para voltar ao menu", 280, 24, GRAY);
}

void AtualizarMenu(TelaJogo *telaAtual, bool jogoIniciado) {
    if (IsKeyPressed(KEY_N)) {
        *telaAtual = MAPA;
    } else if (IsKeyPressed(KEY_S)) {
        printf("Salvar jogo\n");
    } else if (IsKeyPressed(KEY_C)) {
        printf("Carregar jogo\n");
    } else if (IsKeyPressed(KEY_Q)) {
        CloseWindow();
    } else if (jogoIniciado && IsKeyPressed(KEY_ENTER)) {
        *telaAtual = JOGO;
    }
}

void AtualizarMapa(TelaJogo *telaAtual, int *mapaAtual, bool *jogoIniciado) {
    if (IsKeyPressed(KEY_ONE)) {
        *mapaAtual = 1;
        *telaAtual = JOGO;
        *jogoIniciado = true;
    } else if (IsKeyPressed(KEY_TWO)) {
        *mapaAtual = 2;
        *telaAtual = JOGO;
        *jogoIniciado = true;
    } else if (IsKeyPressed(KEY_BACKSPACE)) {
        *telaAtual = MENU;
    }
}

void AtualizarJogo(TelaJogo *telaAtual) {
    if (IsKeyPressed(KEY_BACKSPACE)) {
        *telaAtual = MENU;
    }
}

int main(void) {
    InitWindow(screenWidth, screenHeight, "raylib - Menu com BACKSPACE");
    SetTargetFPS(60);

    TelaJogo telaAtual = MENU;
    int mapaAtual = 0;
    bool jogoIniciado = false;

    while (!WindowShouldClose()) {
        switch (telaAtual) {
            case MENU:
                AtualizarMenu(&telaAtual, jogoIniciado);
                break;
            case MAPA:
                AtualizarMapa(&telaAtual, &mapaAtual, &jogoIniciado);
                break;
            case JOGO:
                AtualizarJogo(&telaAtual);
                break;
        }

        BeginDrawing();
        ClearBackground((Color){30, 30, 30, 255});

        switch (telaAtual) {
            case MENU:
                MostrarMenu(jogoIniciado);
                break;
            case MAPA:
                MostrarMapa();
                break;
            case JOGO:
                MostrarJogo(mapaAtual);
                break;
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
