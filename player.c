#include "player.h"
#include "game_states.h"
#include "collision.h"
#include "utils.h"
#include "items.h"
#include <stdio.h>
#include <math.h>
#include <raylib.h>
#include <raymath.h>

static float NormalizeAngle(float angle)
{
    angle = fmodf(angle, 360.0f);
    if (angle < 0)
        angle += 360.0f;
    return angle;
}

void RefreshPlayer(GameData *data)
{
    // Dimensões da caixa de colisão original (não rotacionada)
    float carCollisionWidth = data->map.tileSize * 0.8f;
    float carCollisionHeight = data->map.tileSize * 0.6f;

    // --- PROCESSAR INPUTS E FÍSICA ---
    data->player.turningLeft = IsKeyDown(KEY_LEFT);
    data->player.turningRight = IsKeyDown(KEY_RIGHT);
    data->player.movingForward = IsKeyDown(KEY_UP);
    data->player.movingBackward = IsKeyDown(KEY_DOWN);

    if (IsKeyPressed(KEY_SPACE))
    {
        switch (data->player.currentItem)
        {
        case ITEM_GUN:
            FireProjectile(data, -1);
            data->player.currentItem = ITEM_NONE;
            break;
        case ITEM_BOMB:
            DropBomb(data, -1);
            data->player.currentItem = ITEM_NONE;
            break;
        default:
            break;
        }
    }

    float playerSpeed = Vector2Length(data->player.velocity);
    if (playerSpeed > MIN_SPEED_TO_TURN)
    {
        if (data->player.turningLeft)
            data->player.rotation -= TURN_SPEED_DEGREES;
        if (data->player.turningRight)
            data->player.rotation += TURN_SPEED_DEGREES;
    }
    data->player.rotation = NormalizeAngle(data->player.rotation);

    float acceleration = (data->player.movingForward ? ACCELERATION_SPEED : 0) - (data->player.movingBackward ? ACCELERATION_SPEED * 0.8f : 0);
    data->player.velocity.x += cosf(data->player.rotation * DEG2RAD) * acceleration;
    data->player.velocity.y += sinf(data->player.rotation * DEG2RAD) * acceleration;
    data->player.velocity.x *= (1.0f - DRAG_FORCE);
    data->player.velocity.y *= (1.0f - DRAG_FORCE);

    playerSpeed = Vector2Length(data->player.velocity);
    if (playerSpeed > 0.01f)
    {
        Vector2 forwardVec = {cosf(data->player.rotation * DEG2RAD), sinf(data->player.rotation * DEG2RAD)};
        float forwardSpeed = Vector2DotProduct(data->player.velocity, forwardVec);
        Vector2 targetVelocity = Vector2Scale(forwardVec, forwardSpeed);
        data->player.velocity = Vector2Lerp(data->player.velocity, targetVelocity, LATERAL_GRIP_FACTOR);
    }
    playerSpeed = Vector2Length(data->player.velocity);
    float currentMaxSpeed = (acceleration < 0) ? MAX_REVERSE_SPEED : MAX_SPEED;
    if (playerSpeed > currentMaxSpeed)
    {
        data->player.velocity = Vector2Scale(Vector2Normalize(data->player.velocity), currentMaxSpeed);
    }

    // --- RESOLVER COLISÃO COM O MAPA (MÉTODO ORIGINAL RESTAURADO) ---
    data->player.pixelPos.x += data->player.velocity.x;
    if (CheckCollisionWithMapWalls((Rectangle){data->player.pixelPos.x, data->player.pixelPos.y, carCollisionWidth, carCollisionHeight}, data))
    {
        data->player.pixelPos.x -= data->player.velocity.x;
        data->player.velocity.x = 0; // Zera a velocidade no eixo para "parar"
    }

    data->player.pixelPos.y += data->player.velocity.y;
    if (CheckCollisionWithMapWalls((Rectangle){data->player.pixelPos.x, data->player.pixelPos.y, carCollisionWidth, carCollisionHeight}, data))
    {
        data->player.pixelPos.y -= data->player.velocity.y;
        data->player.velocity.y = 0; // Zera a velocidade no eixo para "parar"
    }
}

void DrawPlayer(GameData *data, float offsetX, float offsetY)
{
    // Dimensões da bounding box (colisão)
    float carCollisionWidth = data->map.tileSize * 0.8f;
    float carCollisionHeight = data->map.tileSize * 0.6f;

    // Dimensões da textura do carro (para desenho)
    float carDrawWidth = data->map.tileSize * 0.8f;
    float carDrawHeight = carDrawWidth * 1.8f;

    Rectangle playerSourceRec = {0, 0, (float)data->playerCarTexture.width, (float)data->playerCarTexture.height};

    // A origem para rotação e posicionamento é o centro da textura
    Vector2 playerOrigin = {carDrawWidth / 2.0f, carDrawHeight / 2.0f};

    // O centro da bounding box é o ponto onde queremos que o centro da textura fique
    float collisionCenterX = data->player.pixelPos.x + carCollisionWidth / 2.0f;
    float collisionCenterY = data->player.pixelPos.y + carCollisionHeight / 2.0f;

    // O retângulo de destino define o tamanho da textura na tela e ONDE seu ponto de origem será posicionado.
    Rectangle destRec = {
        offsetX + collisionCenterX,
        offsetY + collisionCenterY,
        carDrawWidth,
        carDrawHeight};

    // As linhas que aplicavam o offset manual foram removidas.
    // A Raylib agora colocará o 'playerOrigin' (centro da textura) exatamente nas coordenadas de 'destRec' (centro da bounding box).
    DrawTexturePro(data->playerCarTexture, playerSourceRec, destRec, playerOrigin, data->player.rotation + 90.0f, WHITE);

    if (data->player.hasShield)
    {
        // O escudo também usa o centro da bounding box como referência
        DrawCircleLines(
            offsetX + collisionCenterX,
            offsetY + collisionCenterY,
            carDrawWidth * 0.7f,
            Fade(SKYBLUE, 0.7f));
    }

    if (data->settings.debugMode)
    {
        // Desenha a bounding box para debug
        DrawRectangleLines(offsetX + data->player.pixelPos.x, offsetY + data->player.pixelPos.y, carCollisionWidth, carCollisionHeight, Fade(RED, 0.7f));
    }

    if (data->player.rank > 0)
    {
        // Posicionamento do texto do ranking
        char rankText[8];
        sprintf(rankText, "%d%s", data->player.rank, GetOrdinalSuffix(data->player.rank));
        int fontSize = 14;
        int textWidth = MeasureText(rankText, fontSize);
        float textX = offsetX + data->player.pixelPos.x + (carCollisionWidth / 2) - (textWidth / 2);
        float textY = offsetY + data->player.pixelPos.y - 20;
        DrawText(rankText, textX + 1, textY + 1, fontSize, BLACK);
        DrawText(rankText, textX, textY, fontSize, GOLD);
    }
}