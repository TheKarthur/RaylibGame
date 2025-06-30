#include "save_load.h"
#include <stdio.h>
#include <raylib.h> // Para FileExists e DirectoryExists

// --- Inclusões e Definições para Criar Diretórios ---
#if defined(_WIN32)
#include <direct.h> // Para a função _mkdir no Windows
#define MKDIR(path) _mkdir(path)
#else
#include <sys/stat.h> // Para a função mkdir no Linux/Mac
#define MKDIR(path) mkdir(path, 0777)
#endif
// ----------------------------------------------------

// Salva o jogo em um arquivo binário
bool SaveGame(GameData *data, int slotNumber)
{
    // Garante que o diretório "saves" exista
    if (!DirectoryExists("saves"))
    {
        // Usa a macro multiplataforma para criar o diretório
        MKDIR("saves");
        printf("Diretorio 'saves' criado.\n");
    }

    char filename[50];
    sprintf(filename, "saves/savegame%d.bin", slotNumber);

    FILE *file = fopen(filename, "wb"); // "wb" = write binary
    if (file == NULL)
    {
        printf("ERRO: Nao foi possivel abrir o arquivo para salvar: %s\n", filename);
        return false;
    }

    // Escreve a struct GameData inteira de uma vez no arquivo
    size_t written = fwrite(data, sizeof(GameData), 1, file);
    fclose(file);

    if (written == 1)
    {
        printf("Jogo salvo com sucesso no slot %d!\n", slotNumber);
        return true;
    }
    else
    {
        printf("ERRO: Falha ao escrever no arquivo de save: %s\n", filename);
        return false;
    }
}

// Carrega o jogo de um arquivo binário
bool LoadGame(GameData *data, int slotNumber)
{
    char filename[50];
    sprintf(filename, "saves/savegame%d.bin", slotNumber);

    if (!SaveSlotExists(slotNumber))
    {
        printf("AVISO: Tentativa de carregar um slot vazio (%d).\n", slotNumber);
        return false;
    }

    FILE *file = fopen(filename, "rb"); // "rb" = read binary
    if (file == NULL)
    {
        printf("ERRO: Nao foi possivel abrir o arquivo para carregar: %s\n", filename);
        return false;
    }

    // Lê os dados do arquivo diretamente para a struct GameData
    size_t read = fread(data, sizeof(GameData), 1, file);
    fclose(file);

    if (read == 1)
    {
        printf("Jogo carregado com sucesso do slot %d!\n", slotNumber);
        return true;
    }
    else
    {
        printf("ERRO: Falha ao ler o arquivo de save: %s\n", filename);
        return false;
    }
}

// Verifica a existência de um save
bool SaveSlotExists(int slotNumber)
{
    char filename[50];
    sprintf(filename, "saves/savegame%d.bin", slotNumber);
    return FileExists(filename);
}