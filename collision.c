#include "collision.h"
#include "game_states.h" // Para CheckCollisionWithMapWalls

void CheckAndResolveCarCollisions(GameData *data)
{
    float carWidth = data->map.tileSize * 0.8f;
    float carHeight = data->map.tileSize * 0.6f;

    // --- Colisão Jogador vs Inimigos ---
    for (int i = 0; i < data->map.numEnemies; i++)
    {
        Rectangle playerRect = {data->player.pixelPos.x, data->player.pixelPos.y, carWidth, carHeight};
        Rectangle enemyRect = {data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carWidth, carHeight};

        if (CheckCollisionRecs(playerRect, enemyRect))
        {
            // Aplica dano ao jogador se não estiver invencível
            if (!data->timers.isInvincible && data->timers.damageCooldownTimer <= 0.0f)
            {
                data->player.health -= 10;
                data->timers.isInvincible = true;
                data->timers.invincibilityTimer = data->timers.invincibilityDuration;
                data->timers.damageCooldownTimer = data->timers.damageCooldownDuration;
            }

            // Resolução física da colisão (empurrar)
            Vector2 originalPlayerPos = data->player.pixelPos;
            Vector2 originalEnemyPos = data->enemies[i].pixelPos[i];
            Rectangle overlap = GetCollisionRec(playerRect, enemyRect);

            float pushX = (overlap.width < overlap.height) ? (playerRect.x < enemyRect.x ? -overlap.width : overlap.width) : 0;
            float pushY = (overlap.height <= overlap.width) ? (playerRect.y < enemyRect.y ? -overlap.height : overlap.height) : 0;

            data->player.pixelPos.x += pushX / 2.0f;
            data->player.pixelPos.y += pushY / 2.0f;
            data->enemies[i].pixelPos[i].x -= pushX / 2.0f;
            data->enemies[i].pixelPos[i].y -= pushY / 2.0f;

            // Evita que os carros sejam empurrados para dentro das paredes
            if (CheckCollisionWithMapWalls((Rectangle){data->player.pixelPos.x, data->player.pixelPos.y, carWidth, carHeight}, data))
                data->player.pixelPos = originalPlayerPos;
            if (CheckCollisionWithMapWalls((Rectangle){data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carWidth, carHeight}, data))
                data->enemies[i].pixelPos[i] = originalEnemyPos;
        }
    }

    // --- Colisão Inimigo vs Inimigo ---
    for (int i = 0; i < data->map.numEnemies - 1; i++)
    {
        for (int j = i + 1; j < data->map.numEnemies; j++)
        {
            Rectangle r1 = {data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carWidth, carHeight};
            Rectangle r2 = {data->enemies[j].pixelPos[j].x, data->enemies[j].pixelPos[j].y, carWidth, carHeight};

            if (CheckCollisionRecs(r1, r2))
            {
                Vector2 originalPosI = data->enemies[i].pixelPos[i];
                Vector2 originalPosJ = data->enemies[j].pixelPos[j];
                Rectangle overlap = GetCollisionRec(r1, r2);

                float pushX = (overlap.width < overlap.height) ? (r1.x < r2.x ? -overlap.width : overlap.width) : 0;
                float pushY = (overlap.height <= overlap.width) ? (r1.y < r2.y ? -overlap.height : overlap.height) : 0;

                data->enemies[i].pixelPos[i].x += pushX / 2.0f;
                data->enemies[i].pixelPos[i].y += pushY / 2.0f;
                data->enemies[j].pixelPos[j].x -= pushX / 2.0f;
                data->enemies[j].pixelPos[j].y -= pushY / 2.0f;

                if (CheckCollisionWithMapWalls((Rectangle){data->enemies[i].pixelPos[i].x, data->enemies[i].pixelPos[i].y, carWidth, carHeight}, data))
                    data->enemies[i].pixelPos[i] = originalPosI;
                if (CheckCollisionWithMapWalls((Rectangle){data->enemies[j].pixelPos[j].x, data->enemies[j].pixelPos[j].y, carWidth, carHeight}, data))
                    data->enemies[j].pixelPos[j] = originalPosJ;
            }
        }
    }
}