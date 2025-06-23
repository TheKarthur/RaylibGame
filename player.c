#include "player.h"
#include "game_states.h"
#include "utils.h" // <-- Incluído para usar GetOrdinalSuffix
#include <stdio.h> // <-- Incluído para usar sprintf
#include <math.h>

static float NormalizeAngle(float angle)
{
    angle = fmodf(angle, 360.0f);
    if (angle < 0)
        angle += 360.0f;
    return angle;
}

void RefreshPlayer(GameData *data)
{
    float carWidth = data->map.tileSize * 0.8f;
    float carHeight = data->map.tileSize * 0.6f;

    // --- PROCESSAR INPUTS ---
    data->player.turningLeft = IsKeyDown(KEY_LEFT);
    data->player.turningRight = IsKeyDown(KEY_RIGHT);
    data->player.movingForward = IsKeyDown(KEY_UP);
    data->player.movingBackward = IsKeyDown(KEY_DOWN);

    // --- CALCULAR MOVIMENTO E FÍSICA ---
    float playerSpeed = sqrtf(data->player.velocity.x * data->player.velocity.x + data->player.velocity.y * data->player.velocity.y);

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

    playerSpeed = sqrtf(data->player.velocity.x * data->player.velocity.x + data->player.velocity.y * data->player.velocity.y);
    if (playerSpeed > 0.01f)
    {
        Vector2 forwardVec = {cosf(data->player.rotation * DEG2RAD), sinf(data->player.rotation * DEG2RAD)};
        float forwardSpeed = data->player.velocity.x * forwardVec.x + data->player.velocity.y * forwardVec.y;
        Vector2 targetVelocity = {forwardVec.x * forwardSpeed, forwardVec.y * forwardSpeed};
        data->player.velocity.x += (targetVelocity.x - data->player.velocity.x) * LATERAL_GRIP_FACTOR;
        data->player.velocity.y += (targetVelocity.y - data->player.velocity.y) * LATERAL_GRIP_FACTOR;
    }

    playerSpeed = sqrtf(data->player.velocity.x * data->player.velocity.x + data->player.velocity.y * data->player.velocity.y);
    float currentMaxSpeed = (acceleration < 0) ? MAX_REVERSE_SPEED : MAX_SPEED;
    if (playerSpeed > currentMaxSpeed)
    {
        data->player.velocity.x = (data->player.velocity.x / playerSpeed) * currentMaxSpeed;
        data->player.velocity.y = (data->player.velocity.y / playerSpeed) * currentMaxSpeed;
    }

    // --- RESOLVER COLISÃO COM O MAPA ---
    data->player.pixelPos.x += data->player.velocity.x;
    if (CheckCollisionWithMapWalls((Rectangle){data->player.pixelPos.x, data->player.pixelPos.y, carWidth, carHeight}, data))
    {
        data->player.pixelPos.x -= data->player.velocity.x;
        data->player.velocity.x = 0;
    }
    data->player.pixelPos.y += data->player.velocity.y;
    if (CheckCollisionWithMapWalls((Rectangle){data->player.pixelPos.x, data->player.pixelPos.y, carWidth, carHeight}, data))
    {
        data->player.pixelPos.y -= data->player.velocity.y;
        data->player.velocity.y = 0;
    }
}

void DrawPlayer(GameData *data, float offsetX, float offsetY)
{
    float carWidth = data->map.tileSize * 0.8f;
    float carHeight = data->map.tileSize * 0.6f;

    Vector2 playerOrigin = {carWidth / 2.0f, carHeight / 2.0f};
    Rectangle pDrawRect = {offsetX + data->player.pixelPos.x + playerOrigin.x, offsetY + data->player.pixelPos.y + playerOrigin.y, carWidth, carHeight};
    Color pColor = RED;

    if (data->timers.isInvincible)
    {
        pColor.a = (unsigned char)(fabsf(sinf(GetTime() * 20.0f)) * 128 + 127);
    }

    DrawRectanglePro(pDrawRect, playerOrigin, data->player.rotation, pColor);

    if (data->settings.debugMode)
    {
        DrawRectangleLines(offsetX + data->player.pixelPos.x, offsetY + data->player.pixelPos.y, carWidth, carHeight, BLUE);
    }

    if (data->player.rank > 0)
    {
        char rankText[8];
        sprintf(rankText, "%d%s", data->player.rank, GetOrdinalSuffix(data->player.rank));

        int fontSize = 14;
        int textWidth = MeasureText(rankText, fontSize);

        float textX = offsetX + data->player.pixelPos.x + (carWidth / 2) - (textWidth / 2);
        float textY = offsetY + data->player.pixelPos.y - 20;

        DrawText(rankText, textX + 1, textY + 1, fontSize, BLACK);
        DrawText(rankText, textX, textY, fontSize, GOLD);
    }
}