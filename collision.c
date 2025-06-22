#include "collision.h"
#include "game_states.h" // Para CheckCollisionWithMapWalls

void VerificarE_ResolverColisoesEntreCarros(GameData *data)
{
    float carWidth = data->tileSize * 0.8f;
    float carHeight = data->tileSize * 0.6f;

    // --- Colisão Jogador vs Inimigos ---
    for (int i = 0; i < data->numEnemies; i++)
    {
        Rectangle playerRect = {data->playerPixelPos.x, data->playerPixelPos.y, carWidth, carHeight};
        Rectangle enemyRect = {data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight};

        if (CheckCollisionRecs(playerRect, enemyRect))
        {
            // Aplica dano ao jogador se não estiver invencível
            if (!data->isInvincible && data->damageCooldownTimer <= 0.0f)
            {
                data->vidaJogador -= 10;
                data->isInvincible = true;
                data->invincibilityTimer = data->invincibilityDuration;
                data->damageCooldownTimer = data->damageCooldownDuration;
            }

            // Resolução física da colisão (empurrar)
            Vector2 originalPlayerPos = data->playerPixelPos;
            Vector2 originalEnemyPos = data->enemyPixelPos[i];
            Rectangle overlap = GetCollisionRec(playerRect, enemyRect);

            float pushX = (overlap.width < overlap.height) ? (playerRect.x < enemyRect.x ? -overlap.width : overlap.width) : 0;
            float pushY = (overlap.height <= overlap.width) ? (playerRect.y < enemyRect.y ? -overlap.height : overlap.height) : 0;

            data->playerPixelPos.x += pushX / 2.0f;
            data->playerPixelPos.y += pushY / 2.0f;
            data->enemyPixelPos[i].x -= pushX / 2.0f;
            data->enemyPixelPos[i].y -= pushY / 2.0f;

            // Evita que os carros sejam empurrados para dentro das paredes
            if (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x, data->playerPixelPos.y, carWidth, carHeight}, data))
                data->playerPixelPos = originalPlayerPos;
            if (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight}, data))
                data->enemyPixelPos[i] = originalEnemyPos;
        }
    }

    // --- Colisão Inimigo vs Inimigo ---
    for (int i = 0; i < data->numEnemies - 1; i++)
    {
        for (int j = i + 1; j < data->numEnemies; j++)
        {
            Rectangle r1 = {data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight};
            Rectangle r2 = {data->enemyPixelPos[j].x, data->enemyPixelPos[j].y, carWidth, carHeight};

            if (CheckCollisionRecs(r1, r2))
            {
                Vector2 originalPosI = data->enemyPixelPos[i];
                Vector2 originalPosJ = data->enemyPixelPos[j];
                Rectangle overlap = GetCollisionRec(r1, r2);

                float pushX = (overlap.width < overlap.height) ? (r1.x < r2.x ? -overlap.width : overlap.width) : 0;
                float pushY = (overlap.height <= overlap.width) ? (r1.y < r2.y ? -overlap.height : overlap.height) : 0;

                data->enemyPixelPos[i].x += pushX / 2.0f;
                data->enemyPixelPos[i].y += pushY / 2.0f;
                data->enemyPixelPos[j].x -= pushX / 2.0f;
                data->enemyPixelPos[j].y -= pushY / 2.0f;

                if (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[i].x, data->enemyPixelPos[i].y, carWidth, carHeight}, data))
                    data->enemyPixelPos[i] = originalPosI;
                if (CheckCollisionWithMapWalls((Rectangle){data->enemyPixelPos[j].x, data->enemyPixelPos[j].y, carWidth, carHeight}, data))
                    data->enemyPixelPos[j] = originalPosJ;
            }
        }
    }
}