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

void AtualizarJogador(GameData *data)
{
    float carWidth = data->tileSize * 0.8f;
    float carHeight = data->tileSize * 0.6f;

    // --- PROCESSAR INPUTS ---
    data->playerTurningLeft = IsKeyDown(KEY_LEFT);
    data->playerTurningRight = IsKeyDown(KEY_RIGHT);
    data->playerMovingForward = IsKeyDown(KEY_UP);
    data->playerMovingBackward = IsKeyDown(KEY_DOWN);

    // --- CALCULAR MOVIMENTO E FÍSICA ---
    float playerSpeed = sqrtf(data->playerVelocity.x * data->playerVelocity.x + data->playerVelocity.y * data->playerVelocity.y);

    if (playerSpeed > MIN_SPEED_TO_TURN)
    {
        if (data->playerTurningLeft)
            data->playerRotation -= TURN_SPEED_DEGREES;
        if (data->playerTurningRight)
            data->playerRotation += TURN_SPEED_DEGREES;
    }
    data->playerRotation = NormalizeAngle(data->playerRotation);

    float acceleration = (data->playerMovingForward ? ACCELERATION_SPEED : 0) - (data->playerMovingBackward ? ACCELERATION_SPEED * 0.8f : 0);

    data->playerVelocity.x += cosf(data->playerRotation * DEG2RAD) * acceleration;
    data->playerVelocity.y += sinf(data->playerRotation * DEG2RAD) * acceleration;
    data->playerVelocity.x *= (1.0f - DRAG_FORCE);
    data->playerVelocity.y *= (1.0f - DRAG_FORCE);

    playerSpeed = sqrtf(data->playerVelocity.x * data->playerVelocity.x + data->playerVelocity.y * data->playerVelocity.y);
    if (playerSpeed > 0.01f)
    {
        Vector2 forwardVec = {cosf(data->playerRotation * DEG2RAD), sinf(data->playerRotation * DEG2RAD)};
        float forwardSpeed = data->playerVelocity.x * forwardVec.x + data->playerVelocity.y * forwardVec.y;
        Vector2 targetVelocity = {forwardVec.x * forwardSpeed, forwardVec.y * forwardSpeed};
        data->playerVelocity.x += (targetVelocity.x - data->playerVelocity.x) * LATERAL_GRIP_FACTOR;
        data->playerVelocity.y += (targetVelocity.y - data->playerVelocity.y) * LATERAL_GRIP_FACTOR;
    }

    playerSpeed = sqrtf(data->playerVelocity.x * data->playerVelocity.x + data->playerVelocity.y * data->playerVelocity.y);
    float currentMaxSpeed = (acceleration < 0) ? MAX_REVERSE_SPEED : MAX_SPEED;
    if (playerSpeed > currentMaxSpeed)
    {
        data->playerVelocity.x = (data->playerVelocity.x / playerSpeed) * currentMaxSpeed;
        data->playerVelocity.y = (data->playerVelocity.y / playerSpeed) * currentMaxSpeed;
    }

    // --- RESOLVER COLISÃO COM O MAPA ---
    data->playerPixelPos.x += data->playerVelocity.x;
    if (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x, data->playerPixelPos.y, carWidth, carHeight}, data))
    {
        data->playerPixelPos.x -= data->playerVelocity.x;
        data->playerVelocity.x = 0;
    }
    data->playerPixelPos.y += data->playerVelocity.y;
    if (CheckCollisionWithMapWalls((Rectangle){data->playerPixelPos.x, data->playerPixelPos.y, carWidth, carHeight}, data))
    {
        data->playerPixelPos.y -= data->playerVelocity.y;
        data->playerVelocity.y = 0;
    }
}

void DesenharJogador(GameData *data, float offsetX, float offsetY)
{
    float carWidth = data->tileSize * 0.8f;
    float carHeight = data->tileSize * 0.6f;

    Vector2 playerOrigin = {carWidth / 2.0f, carHeight / 2.0f};
    Rectangle pDrawRect = {offsetX + data->playerPixelPos.x + playerOrigin.x, offsetY + data->playerPixelPos.y + playerOrigin.y, carWidth, carHeight};
    Color pColor = RED;

    if (data->isInvincible)
    {
        pColor.a = (unsigned char)(fabsf(sinf(GetTime() * 20.0f)) * 128 + 127);
    }

    DrawRectanglePro(pDrawRect, playerOrigin, data->playerRotation, pColor);

    if (data->debugMode)
    {
        DrawRectangleLines(offsetX + data->playerPixelPos.x, offsetY + data->playerPixelPos.y, carWidth, carHeight, BLUE);
    }

    if (data->playerRank > 0)
    {
        char rankText[8];
        sprintf(rankText, "%d%s", data->playerRank, GetOrdinalSuffix(data->playerRank));

        int fontSize = 14;
        int textWidth = MeasureText(rankText, fontSize);

        float textX = offsetX + data->playerPixelPos.x + (carWidth / 2) - (textWidth / 2);
        float textY = offsetY + data->playerPixelPos.y - 20;

        DrawText(rankText, textX + 1, textY + 1, fontSize, BLACK);
        DrawText(rankText, textX, textY, fontSize, GOLD);
    }
}