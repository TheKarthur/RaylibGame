// map_loader.c
#include "map_loader.h" // Inclui o proprio cabecalho (que agora inclui game_data.h)
#include <stdio.h>      // Para fopen, fgets, fclose
#include <string.h>     // Para strlen, strcspn

bool CarregarMapaDoArquivo(const char *nomeArquivo, GameData *data) {
    FILE *arquivo = fopen(nomeArquivo, "r");
    if (arquivo == NULL) {
        printf("Erro: Nao foi possivel abrir o arquivo do mapa: %s\n", nomeArquivo);
        return false;
    }

    char linha[MAX_MAP_WIDTH + 2];
    data->mapHeight = 0;
    data->mapWidth = 0;

    data->posJogadorInicial = (Posicao){-1, -1};
    data->posInimigoInicial = (Posicao){-1, -1};

    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        linha[strcspn(linha, "\n")] = 0; // Remove o '\n'

        if (data->mapHeight == 0) {
            data->mapWidth = (int)strlen(linha); // Explicitamente converter para int
            if (data->mapWidth == 0 || data->mapWidth > MAX_MAP_WIDTH) {
                printf("Erro: Largura invalida ou excede o maximo (%d) na primeira linha do mapa.\n", MAX_MAP_WIDTH);
                fclose(arquivo);
                return false;
            }
        } else {
            if ((int)strlen(linha) != data->mapWidth) {
                printf("Erro: Largura das linhas do mapa inconsistente na linha %d.\n", data->mapHeight + 1);
                fclose(arquivo);
                return false;
            }
        }

        if (data->mapHeight >= MAX_MAP_HEIGHT) {
            printf("Erro: Altura do mapa (%d) excede o maximo permitido (%d).\n", data->mapHeight, MAX_MAP_HEIGHT);
            fclose(arquivo);
            return false;
        }

        for (int x = 0; x < data->mapWidth; x++) {
            data->map[data->mapHeight][x] = linha[x];

            if (linha[x] == 'j') {
                data->posJogadorInicial.x = x;
                data->posJogadorInicial.y = data->mapHeight;
            } else if (linha[x] == 'i') {
                data->posInimigoInicial.x = x;
                data->posInimigoInicial.y = data->mapHeight;
            }
        }
        data->mapHeight++;
    }

    fclose(arquivo);
    printf("Mapa '%s' carregado com sucesso! Dimensoes: %dx%d\n", nomeArquivo, data->mapWidth, data->mapHeight);
    printf("Jogador inicial: (%d, %d)\n", data->posJogadorInicial.x, data->posJogadorInicial.y);
    printf("Inimigo inicial: (%d, %d)\n", data->posInimigoInicial.x, data->posInimigoInicial.y);

    if (data->posJogadorInicial.x == -1 || data->posInimigoInicial.x == -1) {
        printf("Aviso: Posicao inicial do jogador ('j') ou inimigo ('i') nao encontrada no mapa.\n");
    }

    return true;
}