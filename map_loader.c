// map_loader.c
#include "map_loader.h"
#include <stdio.h>
#include <string.h>

bool LoadMapFromFile(const char *filename, GameData *data)
{
    FILE *arquivo = fopen(filename, "r");
    if (arquivo == NULL)
    {
        printf("Erro: Não foi possível abrir o arquivo do mapa: %s\n", filename);
        return false;
    }

    char row[MAX_MAP_WIDTH + 2];
    data->map.mapHeight = 0;
    data->map.mapWidth = 0;
    data->map.numEnemies = 0; // <--- Inicializa o contador de inimigos

    // Inicializa a posição do jogador para garantir
    data->map.startPlayerPosition = (Position){-1, -1};

    while (fgets(row, sizeof(row), arquivo) != NULL)
    {
        row[strcspn(row, "\n")] = 0;

        if (data->map.mapHeight == 0)
        {
            data->map.mapWidth = (int)strlen(row);
            if (data->map.mapWidth == 0 || data->map.mapWidth > MAX_MAP_WIDTH)
            {
                printf("Erro: Largura inválida ou excede o máximo (%d) na primeira row do mapa.\n", MAX_MAP_WIDTH);
                fclose(arquivo);
                return false;
            }
        }
        else
        {
            if ((int)strlen(row) != data->map.mapWidth)
            {
                printf("Erro: Largura das rows do mapa inconsistente na row %d.\n", data->map.mapHeight + 1);
                fclose(arquivo);
                return false;
            }
        }

        if (data->map.mapHeight >= MAX_MAP_HEIGHT)
        {
            printf("Erro: Altura do mapa (%d) excede o máximo permitido (%d).\n", data->map.mapHeight, MAX_MAP_HEIGHT);
            fclose(arquivo);
            return false;
        }

        for (int x = 0; x < data->map.mapWidth; x++)
        {
            data->map.map[data->map.mapHeight][x] = row[x];

            if (row[x] == 'j')
            {
                data->map.startPlayerPosition.x = x;
                data->map.startPlayerPosition.y = data->map.mapHeight;
            }
            else if (row[x] == 'i')
            {
                if (data->map.numEnemies < MAX_ENEMIES)
                { // <--- Verifica limite
                    data->map.startEnemyPosition[data->map.numEnemies].x = x;
                    data->map.startEnemyPosition[data->map.numEnemies].y = data->map.mapHeight;
                    data->map.numEnemies++; // <--- Incrementa o contador
                }
                else
                {
                    printf("Aviso: Limite máximo de inimigos (%d) atingido no mapa '%s'. Inimigos adicionais ignorados.\n", MAX_ENEMIES, filename);
                }
            }
        }
        data->map.mapHeight++;
    }

    fclose(arquivo);
    printf("Mapa '%s' carregado com sucesso! Dimensões: %dx%d\n", filename, data->map.mapWidth, data->map.mapHeight);
    printf("Jogador inicial: (%d, %d)\n", data->map.startPlayerPosition.x, data->map.startPlayerPosition.y);
    printf("Número de inimigos encontrados: %d\n", data->map.numEnemies); // <--- Mensagem atualizada

    if (data->map.startPlayerPosition.x == -1)
    {
        printf("Aviso: Posição inicial do jogador ('j') não encontrada no mapa.\n");
    }
    // Não precisa mais verificar inimigo inicial aqui, pois o contador pode ser 0.

    return true;
}

void DiscoverAvailableMaps(GameData *data)
{
    data->availableMaps = 0;
    char filename[50];
    int mapCounter = 1;

    // Prepara o nome do primeiro arquivo para a verificação inicial
    sprintf(filename, "assets/maps/pista%d.txt", mapCounter);

    // O laço continua SOMENTE ENQUANTO o arquivo verificado existir
    while (FileExists(filename))
    {
        data->availableMaps++;
        mapCounter++;
        // Prepara o nome do PRÓXIMO arquivo para a próxima iteração
        sprintf(filename, "assets/maps/pista%d.txt", mapCounter);
    }

    printf("Encontrado(s) %d mapa(s).\n", data->availableMaps);
}