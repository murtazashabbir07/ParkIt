#include "raylib.h"

int main(void)
{
    InitWindow(800, 450, "raylib test - it works!");
    SetTargetFPS(60);

    Vector2 ball = { 400.0f, 225.0f };
    Vector2 speed = { 4.0f, 3.0f };

    while (!WindowShouldClose())
    {
        ball.x += speed.x;
        ball.y += speed.y;
        if (ball.x >= 780 || ball.x <= 20) speed.x *= -1;
        if (ball.y >= 430 || ball.y <= 20) speed.y *= -1;

        BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawCircleV(ball, 20, MAROON);
            DrawText("raylib is working", 230, 40, 30, DARKGRAY);
            DrawFPS(10, 10);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}