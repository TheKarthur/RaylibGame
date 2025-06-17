// map_loader.c
#include "map_loader.h" // Inclui o próprio cabeçalho (que já inclui game_data.h e types.h)
#include <stdio.h>      // Para fopen, fgets, fclose, printf
#include <string.h>     // Para strlen, strcspn

bool CarregarMapaDoArquivo(const char *nomeArquivo, GameData *data)
{
    FILE *arquivo = fopen(nomeArquivo, "r");
    if (arquivo == NULL)
    {
        printf("Erro: Não foi possível abrir o arquivo do mapa: %s\n", nomeArquivo);
        return false;
    }

    char linha[MAX_MAP_WIDTH + 2]; // +2 para o '\n' e o '\0'
    data->mapHeight = 0;
    data->mapWidth = 0;

    // Inicializa as posições iniciais para valores inválidos, indicando que ainda não foram encontradas
    data->posJogadorInicial = (Posicao){-1, -1};
    data->posInimigoInicial = (Posicao){-1, -1};

    while (fgets(linha, sizeof(linha), arquivo) != NULL)
    {
        linha[strcspn(linha, "\n")] = 0; // Remove o caractere de nova linha '\n'

        if (data->mapHeight == 0)
        {                                        // Determina a largura do mapa na primeira linha
            data->mapWidth = (int)strlen(linha); // Converte size_t para int
            if (data->mapWidth == 0 || data->mapWidth > MAX_MAP_WIDTH)
            {
                printf("Erro: Largura inválida ou excede o máximo (%d) na primeira linha do mapa.\n", MAX_MAP_WIDTH);
                fclose(arquivo);
                return false;
            }
        }
        else
        { // Verifica se as linhas subsequentes têm a mesma largura
            if ((int)strlen(linha) != data->mapWidth)
            { // Converte size_t para int
                printf("Erro: Largura das linhas do mapa inconsistente na linha %d.\n", data->mapHeight + 1);
                fclose(arquivo);
                return false;
            }
        }

        if (data->mapHeight >= MAX_MAP_HEIGHT)
        { // Verifica se a altura máxima foi excedida
            printf("Erro: Altura do mapa (%d) excede o máximo permitido (%d).\n", data->mapHeight, MAX_MAP_HEIGHT);
            fclose(arquivo);
            return false;
        }

        // Copia a linha para a matriz do mapa e procura posições iniciais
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
                data->posInimigoInicial.x = x;
                data->posInimigoInicial.y = data->mapHeight;
            }
        }
        data->mapHeight++;
    }

    fclose(arquivo);
    printf("Mapa '%s' carregado com sucesso! Dimensões: %dx%d\n", nomeArquivo, data->mapWidth, data->mapHeight);
    printf("Jogador inicial: (%d, %d)\n", data->posJogadorInicial.x, data->posJogadorInicial.y);
    printf("Inimigo inicial: (%d, %d)\n", data->posInimigoInicial.x, data->posInimigoInicial.y);

    if (data->posJogadorInicial.x == -1 || data->posInimigoInicial.x == -1)
    {
        printf("Aviso: Posição inicial do jogador ('j') ou inimigo ('i') não encontrada no mapa.\n");
    }

    return true;
}