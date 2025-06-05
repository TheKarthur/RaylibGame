#include <stdio.h>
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

void MostrarMenu(void) {
    MostrarTextoCentral("== MENU PRINCIPAL ==", 50, 40, YELLOW);
    MostrarTextoCentral("Pressione N para Novo Jogo", 140, 28, RAYWHITE);
    MostrarTextoCentral("Pressione S para Salvar Jogo", 200, 28, RAYWHITE);
    MostrarTextoCentral("Pressione C para Carregar Jogo", 260, 28, RAYWHITE);
    MostrarTextoCentral("Pressione Q para Sair", 320, 28, RAYWHITE);
}

void MostrarMapa(void) {
    MostrarTextoCentral("== SELECIONE O MAPA ==", 50, 40, GREEN);
    MostrarTextoCentral("Mapa 1 (tecla 1)", 160, 28, RAYWHITE);
    MostrarTextoCentral("Mapa 2 (tecla 2)", 220, 28, RAYWHITE);
    MostrarTextoCentral("Pressione ESPACO para voltar", 300, 24, GRAY);
}

void MostrarJogo(int mapaAtual) {
    if (mapaAtual == 1)
        MostrarTextoCentral("Jogo rodando no Mapa 1", 200, 30, SKYBLUE);
    else if (mapaAtual == 2)
        MostrarTextoCentral("Jogo rodando no Mapa 2", 200, 30, ORANGE);

    MostrarTextoCentral("Pressione ESPACO para voltar", 280, 24, GRAY);
}

void AtualizarMenu(TelaJogo *telaAtual) {
    if (IsKeyPressed(KEY_N)) {
        *telaAtual = MAPA;
    } else if (IsKeyPressed(KEY_Q)) {
        CloseWindow();
    } else if (IsKeyPressed(KEY_S)) {
        printf("Salvar jogo\n");
    } else if (IsKeyPressed(KEY_C)) {
        printf("Carregar jogo\n");
    }
}

void AtualizarMapa(TelaJogo *telaAtual, int *mapaAtual) {
    if (IsKeyPressed(KEY_ONE)) {
        *mapaAtual = 1;
        *telaAtual = JOGO;
    } else if (IsKeyPressed(KEY_TWO)) {
        *mapaAtual = 2;
        *telaAtual = JOGO;
    } else if (IsKeyPressed(KEY_SPACE)) {
        *telaAtual = MENU;
    }
}

void AtualizarJogo(TelaJogo *telaAtual) {
    if (IsKeyPressed(KEY_SPACE)) {
        *telaAtual = MENU;
    }
}

int main(void) {
    InitWindow(screenWidth, screenHeight, "raylib - Menu");
    SetTargetFPS(60);

    TelaJogo telaAtual = MENU;
    int mapaAtual = 0;

    while (!WindowShouldClose()) {
        switch (telaAtual) {
            case MENU:
                AtualizarMenu(&telaAtual);
                break;
            case MAPA:
                AtualizarMapa(&telaAtual, &mapaAtual);
                break;
            case JOGO:
                AtualizarJogo(&telaAtual);
                break;
        }

        BeginDrawing();
        ClearBackground((Color){30, 30, 30, 255}); 

        switch (telaAtual) {
            case MENU:
                MostrarMenu();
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
