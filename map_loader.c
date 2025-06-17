// map_loader.c
#include "map_loader.h"
#include <stdio.h>
#include <string.h>

bool CarregarMapaDoArquivo(const char *nomeArquivo, GameData *data)
{
    FILE *arquivo = fopen(nomeArquivo, "r");
    if (arquivo == NULL)
    {
        printf("Erro: Não foi possível abrir o arquivo do mapa: %s\n", nomeArquivo);
        return false;
    }

    char linha[MAX_MAP_WIDTH + 2];
    data->mapHeight = 0;
    data->mapWidth = 0;
    data->numEnemies = 0; // <--- Inicializa o contador de inimigos

    // Inicializa a posição do jogador para garantir
    data->posJogadorInicial = (Posicao){-1, -1};

    while (fgets(linha, sizeof(linha), arquivo) != NULL)
    {
        linha[strcspn(linha, "\n")] = 0;

        if (data->mapHeight == 0)
        {
            data->mapWidth = (int)strlen(linha);
            if (data->mapWidth == 0 || data->mapWidth > MAX_MAP_WIDTH)
            {
                printf("Erro: Largura inválida ou excede o máximo (%d) na primeira linha do mapa.\n", MAX_MAP_WIDTH);
                fclose(arquivo);
                return false;
            }
        }
        else
        {
            if ((int)strlen(linha) != data->mapWidth)
            {
                printf("Erro: Largura das linhas do mapa inconsistente na linha %d.\n", data->mapHeight + 1);
                fclose(arquivo);
                return false;
            }
        }

        if (data->mapHeight >= MAX_MAP_HEIGHT)
        {
            printf("Erro: Altura do mapa (%d) excede o máximo permitido (%d).\n", data->mapHeight, MAX_MAP_HEIGHT);
            fclose(arquivo);
            return false;
        }

        for (int x = 0; x < data->mapWidth; x++)
        {
            data->map[data->mapHeight][x] = linha[x];

            if (linha[x] == 'j')
            {
                data->posJogadorInicial.x = x;
                data->posJogadorInicial.y = data->mapHeight;
            }
            else if (linha[x] == 'i')
            {
                if (data->numEnemies < MAX_ENEMIES)
                { // <--- Verifica limite
                    data->posInimigoInicial[data->numEnemies].x = x;
                    data->posInimigoInicial[data->numEnemies].y = data->mapHeight;
                    data->numEnemies++; // <--- Incrementa o contador
                }
                else
                {
                    printf("Aviso: Limite máximo de inimigos (%d) atingido no mapa '%s'. Inimigos adicionais ignorados.\n", MAX_ENEMIES, nomeArquivo);
                }
            }
        }
        data->mapHeight++;
    }

    fclose(arquivo);
    printf("Mapa '%s' carregado com sucesso! Dimensões: %dx%d\n", nomeArquivo, data->mapWidth, data->mapHeight);
    printf("Jogador inicial: (%d, %d)\n", data->posJogadorInicial.x, data->posJogadorInicial.y);
    printf("Número de inimigos encontrados: %d\n", data->numEnemies); // <--- Mensagem atualizada

    if (data->posJogadorInicial.x == -1)
    {
        printf("Aviso: Posição inicial do jogador ('j') não encontrada no mapa.\n");
    }
    // Não precisa mais verificar inimigo inicial aqui, pois o contador pode ser 0.

    return true;
}