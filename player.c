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
    float carCollisionWidth = data->map.tileSize * 0.8f;
    float carCollisionHeight = data->map.tileSize * 0.6f;

    data->player.turningLeft = IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A);
    data->player.turningRight = IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D);
    data->player.movingForward = IsKeyDown(KEY_UP) || IsKeyDown(KEY_W);
    data->player.movingBackward = IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S);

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

    data->player.pixelPos.x += data->player.velocity.x;
    if (CheckCollisionWithMapWalls((Rectangle){data->player.pixelPos.x, data->player.pixelPos.y, carCollisionWidth, carCollisionHeight}, data))
    {
        data->player.pixelPos.x -= data->player.velocity.x;
        data->player.velocity.x = 0;
    }

    data->player.pixelPos.y += data->player.velocity.y;
    if (CheckCollisionWithMapWalls((Rectangle){data->player.pixelPos.x, data->player.pixelPos.y, carCollisionWidth, carCollisionHeight}, data))
    {
        data->player.pixelPos.y -= data->player.velocity.y;
        data->player.velocity.y = 0;
    }
}

void DrawPlayer(GameData *data, float offsetX, float offsetY)
{
    float carCollisionWidth = data->map.tileSize * 0.8f;
    float carCollisionHeight = data->map.tileSize * 0.6f;
    float carDrawWidth = data->map.tileSize * 0.8f;
    float carDrawHeight = carDrawWidth * 1.8f;

    Rectangle playerSourceRec = {0, 0, (float)data->playerCarTexture.width, (float)data->playerCarTexture.height};
    Vector2 playerOrigin = {carDrawWidth / 2.0f, carDrawHeight / 2.0f};

    float collisionCenterX = data->player.pixelPos.x + carCollisionWidth / 2.0f;
    float collisionCenterY = data->player.pixelPos.y + carCollisionHeight / 2.0f;

    Rectangle destRec = {
        offsetX + collisionCenterX,
        offsetY + collisionCenterY,
        carDrawWidth,
        carDrawHeight};

    DrawTexturePro(data->playerCarTexture, playerSourceRec, destRec, playerOrigin, data->player.rotation + 90.0f, WHITE);

    // --- DESENHO DA BARRA DE VIDA E ESCUDO (USANDO A FUNÇÃO AUXILIAR) ---
    float healthBarWidth = carCollisionWidth * 1.5f;
    Vector2 healthBarPos = {
        offsetX + collisionCenterX - (healthBarWidth / 2.0f),
        offsetY + data->player.pixelPos.y - 20.0f // Posição logo acima do carro
    };
    DrawHealthBar(healthBarPos, healthBarWidth, data->player.health, data->player.hasShield);

    if (data->settings.debugMode)
    {
        DrawRectangleLines(offsetX + data->player.pixelPos.x, offsetY + data->player.pixelPos.y, carCollisionWidth, carCollisionHeight, Fade(RED, 0.7f));
    }

    if (data->player.rank > 0)
    {
        char rankTextSmall = (data->player.rank > 9) ? 2 : 1;
        char rankTextBuffer[(rankTextSmall * 2) + 3];
        sprintf(rankTextBuffer, "%d%s", data->player.rank, GetOrdinalSuffix(data->player.rank));
        int fontSize = 10;
        int textWidth = MeasureText(rankTextBuffer, fontSize);
        float textX = offsetX + collisionCenterX - (textWidth / 2.0f);
        float textY = healthBarPos.y - 12.0f; // Posição acima da barra de vida
        DrawText(rankTextBuffer, textX + 1, textY + 1, fontSize, BLACK);
        DrawText(rankTextBuffer, textX, textY, fontSize, GOLD);
    }
}