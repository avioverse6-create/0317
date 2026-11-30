#include "raylib.h"
#include "raymath.h"

#include <algorithm>
#include <cmath>

struct Player {
    Vector3 position{0.0f, 0.0f, 0.0f};
    float yaw = 0.0f;
    float speed = 4.2f;
};

static Vector2 ReadMobileMove() {
    Vector2 move{0.0f, 0.0f};
    const int count = GetTouchPointCount();
    if (count <= 0) return move;

    for (int i = 0; i < count; ++i) {
        const Vector2 p = GetTouchPosition(i);
        if (p.x < GetScreenWidth() * 0.48f) {
            const Vector2 center{105.0f, (float)GetScreenHeight() - 112.0f};
            Vector2 delta = Vector2Subtract(p, center);
            const float length = Vector2Length(delta);
            if (length > 18.0f) {
                if (length > 62.0f) delta = Vector2Scale(Vector2Normalize(delta), 62.0f);
                move = Vector2Scale(delta, 1.0f / 62.0f);
            }
            break;
        }
    }
    move.y = -move.y;
    return move;
}

static bool CircleHitsBox(Vector3 p, float radius, Vector3 center, Vector3 size) {
    const float minX = center.x - size.x * 0.5f;
    const float maxX = center.x + size.x * 0.5f;
    const float minZ = center.z - size.z * 0.5f;
    const float maxZ = center.z + size.z * 0.5f;
    const float x = std::clamp(p.x, minX, maxX);
    const float z = std::clamp(p.z, minZ, maxZ);
    const float dx = p.x - x;
    const float dz = p.z - z;
    return dx * dx + dz * dz < radius * radius;
}

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "0317");
    SetTargetFPS(60);

    Texture2D ground = LoadTexture("assets/textures/ground.png");
    Texture2D wall = LoadTexture("assets/textures/wall.png");
    const bool hasGround = ground.id != 0;
    const bool hasWall = wall.id != 0;

    // Large enclosed test area. Geometry is deliberately simple; visual detail comes from PNG maps.
    const Vector3 floorCenter{0.0f, -0.15f, 0.0f};
    const Vector3 floorSize{48.0f, 0.3f, 48.0f};
    const Vector3 wallSize{48.0f, 5.0f, 0.35f};
    const Vector3 walls[] = {
        {0.0f, 2.5f, -24.0f}, {0.0f, 2.5f, 24.0f},
        {-24.0f, 2.5f, 0.0f}, {24.0f, 2.5f, 0.0f}
    };
    const Vector3 wallSizes[] = {
        wallSize, wallSize, {0.35f, 5.0f, 48.0f}, {0.35f, 5.0f, 48.0f}
    };

    Player player;
    Camera3D camera{};
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = 58.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose()) {
        const float dt = std::min(GetFrameTime(), 0.033f);
        Vector2 input = ReadMobileMove();

        // Keyboard support is useful during desktop preview; touch remains the Android control.
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) input.y += 1.0f;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) input.y -= 1.0f;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) input.x -= 1.0f;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) input.x += 1.0f;
        if (Vector2Length(input) > 1.0f) input = Vector2Normalize(input);

        const float cameraYaw = 0.0f;
        Vector3 forward{std::sin(cameraYaw), 0.0f, -std::cos(cameraYaw)};
        Vector3 right{std::cos(cameraYaw), 0.0f, std::sin(cameraYaw)};
        Vector3 delta = Vector3Add(Vector3Scale(right, input.x), Vector3Scale(forward, input.y));
        delta = Vector3Scale(delta, player.speed * dt);

        Vector3 candidate = player.position;
        candidate.x += delta.x;
        candidate.z += delta.z;
        candidate.x = std::clamp(candidate.x, -22.8f, 22.8f);
        candidate.z = std::clamp(candidate.z, -22.8f, 22.8f);

        bool blocked = false;
        for (int i = 0; i < 4; ++i) {
            if (CircleHitsBox(candidate, 0.42f, walls[i], wallSizes[i])) {
                blocked = true;
                break;
            }
        }
        if (!blocked) player.position = candidate;

        if (Vector2Length(input) > 0.08f) {
            player.yaw = std::atan2(delta.x, -delta.z);
        }

        // Third-person follow camera, close behind the player.
        const Vector3 back{std::sin(player.yaw), 0.0f, std::cos(player.yaw)};
        camera.target = Vector3Add(player.position, Vector3{0.0f, 1.35f, 0.0f});
        camera.position = Vector3Add(camera.target, Vector3Add(Vector3Scale(back, 4.3f), Vector3{0.0f, 2.0f, 0.0f}));

        BeginDrawing();
        ClearBackground(Color{100, 112, 122, 255});
        BeginMode3D(camera);

        if (hasGround) {
            DrawCubeTexture(ground, floorCenter, floorSize.x, floorSize.y, floorSize.z, WHITE);
        } else {
            DrawCube(floorCenter, floorSize.x, floorSize.y, floorSize.z, DARKGRAY);
        }

        for (int i = 0; i < 4; ++i) {
            if (hasWall) DrawCubeTexture(wall, walls[i], wallSizes[i].x, wallSizes[i].y, wallSizes[i].z, WHITE);
            else DrawCube(walls[i], wallSizes[i].x, wallSizes[i].y, wallSizes[i].z, GRAY);
        }

        // Temporary visible rig marker until the licensed animated character asset is added.
        DrawCapsule(Vector3Add(player.position, Vector3{0.0f, 0.95f, 0.0f}),
                    Vector3Add(player.position, Vector3{0.0f, 0.25f, 0.0f}),
                    0.34f, 8, 12, BLUE);
        DrawSphere(Vector3Add(player.position, Vector3{0.0f, 1.75f, 0.0f}), 0.22f, SKYBLUE);
        EndMode3D();

        // Mobile joystick visualization.
        const Vector2 joyCenter{105.0f, (float)GetScreenHeight() - 112.0f};
        DrawCircleV(joyCenter, 62.0f, Fade(DARKGRAY, 0.48f));
        DrawCircleLines((int)joyCenter.x, (int)joyCenter.y, 62.0f, Fade(RAYWHITE, 0.65f));
        Vector2 knob = Vector2Add(joyCenter, Vector2Scale(Vector2{input.x, -input.y}, 42.0f));
        DrawCircleV(knob, 25.0f, Fade(RAYWHITE, 0.78f));
        DrawText("0317 • TEST AREA", 22, 22, 20, RAYWHITE);
        DrawText("PNG: assets/textures/ground.png + wall.png", 22, 50, 14, RAYWHITE);
        EndDrawing();
    }

    if (hasGround) UnloadTexture(ground);
    if (hasWall) UnloadTexture(wall);
    CloseWindow();
    return 0;
}
