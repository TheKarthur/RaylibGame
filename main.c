#include <stdio.h>
#include <raylib.h>

typedef enum { // definindo numero interios com nome 
    MENU, 
    MAPA, 
    JOGO 
} TelaJogo;

void MostrarMenu() { // funcao para mostrar tela principal
    DrawText("Pressione N para Novo Jogo", 120, 100, 30, WHITE);
    DrawText("Pressione S para Salvar", 120, 200, 30, WHITE);
    DrawText("Pressione C para Carregar o Jogo", 120, 300, 30, WHITE);
    DrawText("Pressione Q para Sair", 120, 400, 30, WHITE);
}

void MostrarMapa() { //funcao para mostrar a tela de escolha dos mapas
    DrawText("Selecione o mapa:", 120, 100, 30, WHITE);
    DrawText("Mapa 1 (tecla 1)", 120, 200, 30, WHITE);
    DrawText("Mapa 2 (tecla 2)", 120, 300, 30, WHITE);
    DrawText("Pressione ESPACO para voltar", 120, 400, 20, WHITE);
}

void MostrarJogo(int mapaAtual) { //funcao para mostrar o jogo rodando conforme mapa escolhido
    if (mapaAtual == 1) {
        DrawText("JOGO RODANDO NO MAPA 1", 120, 300, 30, WHITE);
    } else if (mapaAtual == 2) {
        DrawText("JOGO RODANDO NO MAPA 2", 120, 300, 30, WHITE);
    }
    DrawText("ESPACO para voltar", 120, 400, 20, WHITE);
}

void AtualizarMenu(TelaJogo *telaAtual){
    if(IsKeyPressed(KEY_N))
        *telaAtual = MAPA; //altera o valor apontado em telaAtual para TELA_MAPA
    else if(IsKeyPressed(KEY_Q))
        CloseWindow();
    else if(IsKeyPressed(KEY_S))
        printf("\nSALVAR JOGO \n");
    else if(IsKeyPressed(KEY_C))
        printf("\nCARREGAR JOGO \n");       
}

void AtualizarMapa(TelaJogo *telaAtual, int *mapaAtual){
    if(IsKeyPressed(KEY_ONE)){
        *mapaAtual = 1;
        *telaAtual = JOGO;
    }else if(IsKeyPressed(KEY_TWO)){
        *mapaAtual = 2;
        *telaAtual = JOGO;
    }else if(IsKeyPressed(KEY_SPACE))
         *telaAtual = MENU;
}

void AtualizarJogo(TelaJogo *telaAtual){
    if (IsKeyPressed(KEY_SPACE))
        *telaAtual = MENU; 
}

int main(void)
{
    const int SCREEN_WIDTH = 800;
    const int SCREEN_HEIGHT = 600;
    int mapaAtual = 0; 

    TelaJogo telaAtual = MENU; // para comecar na tela inicial
    
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "RAYLIB program!");
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {        
        if(telaAtual == MENU)
            AtualizarMenu(&telaAtual);
        else if(telaAtual == MAPA)
            AtualizarMapa(&telaAtual, &mapaAtual); 
        else if(telaAtual == JOGO)
            AtualizarJogo(&telaAtual);
        
        BeginDrawing();
        ClearBackground(BLACK);

        if(telaAtual == MENU)
            MostrarMenu();
        else if(telaAtual == MAPA)
            MostrarMapa(); 
        else if(telaAtual == JOGO)
            MostrarJogo(mapaAtual);
         
        EndDrawing();
    }

    CloseWindow();

    return 0;
}
