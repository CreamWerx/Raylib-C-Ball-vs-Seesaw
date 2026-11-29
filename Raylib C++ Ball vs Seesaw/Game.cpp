#include "raylib.h"
#include "raymath.h"
#include <cmath>

int main() {
    const int screenWidth = 800;
    const int screenHeight = 450;
    InitWindow(screenWidth, screenHeight, "Raylib - Ball Tips the Seesaw");

    // Ball properties
    Vector2 ballPos = { screenWidth / 2.0f, 50.0f };
    Vector2 ballVel = { 0.0f, 0.0f };
    float ballRadius = 20.0f;
    const float moveAccel = 650.0f; // Player movement force

    // Seesaw properties
    Vector2 pivot = { screenWidth / 2.0f, screenHeight - 100.0f };
    float boardWidth = 700.0f;
    float boardHeight = 20.0f;
    float angle = 0.0f;           // Current angle in degrees
    float angularVel = 0.0f;      // Rotational speed (deg/sec)
    const float maxAngle = 28.0f; // Stops when board hits the "ground"

    // Physics constants
    const float gravity = 980.0f;
    const float frictionCoeff = 0.25f;
    const float torqueSensitivity = 0.45f; // How heavy the ball feels on the board
    const float springReturn = 1.2f;       // Slight restoring force so empty board settles slowly
    const float angularDamping = 2.5f;     // Prevents endless wobbling

    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // 1. Player input moves the ball left/right
        float moveInput = 0.0f;
        if (IsKeyDown(KEY_KP_2))  moveInput -= 1.0f;
        if (IsKeyDown(KEY_KP_6)) moveInput += 1.0f;

        // 2. Apply gravity to ball
        ballVel.y += gravity * dt;
        ballPos = Vector2Add(ballPos, Vector2Scale(ballVel, dt));

        // 3. Calculate seesaw surface vectors
        float rad = angle * DEG2RAD;
        Vector2 tangent = { cosf(rad), sinf(rad) };
        Vector2 normal = { sinf(rad), -cosf(rad) };

        // 4. Collision & interaction with seesaw
        Vector2 relPos = Vector2Subtract(ballPos, pivot);
        float distAlong = Vector2DotProduct(relPos, tangent); // Lever arm distance from pivot
        float distPerp = Vector2DotProduct(relPos, normal);

        bool onBoard = false;

        if (fabsf(distAlong) <= boardWidth / 2.0f && distPerp < ballRadius && distPerp > -boardHeight) {
            onBoard = true;

            // Snap ball cleanly onto the board surface
            float penetration = ballRadius - distPerp;
            ballPos = Vector2Add(ballPos, Vector2Scale(normal, penetration));

            // Adjust ball velocity to match the moving board surface at this point
            float boardSurfaceVel = (angularVel * DEG2RAD) * distAlong;
            float velAlongNormal = Vector2DotProduct(ballVel, normal);
            if (velAlongNormal < -boardSurfaceVel) {
                ballVel = Vector2Subtract(ballVel, Vector2Scale(normal, velAlongNormal + boardSurfaceVel));
            }

            // Apply player movement & friction along the slope
            float velAlongTangent = Vector2DotProduct(ballVel, tangent);
            velAlongTangent += moveInput * moveAccel * dt;

            float normalForce = gravity * cosf(rad);
            float frictionDecel = frictionCoeff * normalForce * dt;

            if (moveInput == 0.0f && fabsf(velAlongTangent) <= frictionDecel) {
                velAlongTangent = 0.0f;
            }
            else {
                velAlongTangent -= (velAlongTangent > 0 ? 1.0f : -1.0f) * frictionDecel;
            }

            // Reconstruct velocity (slope motion + board vertical motion)
            ballVel = Vector2Add(
                Vector2Scale(tangent, velAlongTangent),
                Vector2Scale(normal, -boardSurfaceVel)
            );

            // --- TORQUE: Ball's distance from center tips the seesaw ---
            // Torque = Force * Lever Arm (distAlong * cos(angle))
            float torque = distAlong * cosf(rad) * torqueSensitivity;
            angularVel += torque * dt;
        }

        // 5. Seesaw angular physics (restoring spring + damping + angle limits)
        angularVel -= angle * springReturn * dt;       // Gentle center balance
        angularVel *= expf(-angularDamping * dt);      // Smooth rotational damping
        angle += angularVel * dt;

        // Clamp angle at max tilt (simulating board ends hitting the floor)
        if (angle > maxAngle) {
            angle = maxAngle;
            if (angularVel > 0) angularVel = 0.0f;
        }
        else if (angle < -maxAngle) {
            angle = -maxAngle;
            if (angularVel < 0) angularVel = 0.0f;
        }

        // Reset with SPACE
        if (IsKeyPressed(KEY_SPACE)) {
            ballPos = { screenWidth / 2.0f, 50.0f };
            ballVel = { 0.0f, 0.0f };
            angle = 0.0f;
            angularVel = 0.0f;
        }

        // Draw
        BeginDrawing();
        ClearBackground(RAYWHITE);

        // Draw fulcrum base triangle
        DrawTriangle(
            { pivot.x, pivot.y + 10.0f },
            { pivot.x - 25.0f, pivot.y + 60.0f },
            { pivot.x + 25.0f, pivot.y + 60.0f },
            GRAY
        );

        // Draw seesaw plank
        Rectangle boardRec = { pivot.x, pivot.y, boardWidth, boardHeight };
        Vector2 origin = { boardWidth / 2.0f, 0.0f };
        DrawRectanglePro(boardRec, origin, angle, DARKGREEN);

        // Draw pivot pin
        DrawCircleV(pivot, 5.0f, YELLOW);

        // Draw ball
        DrawCircleV(ballPos, ballRadius, MAROON);

        DrawText("LEFT / RIGHT: Roll ball to tip the seesaw", 10, 10, 20, DARKGRAY);
        DrawText("SPACE: Reset", 10, 35, 20, DARKGRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
