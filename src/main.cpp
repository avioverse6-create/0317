#include "raylib.h"
#include "raymath.h"

#include <algorithm>
#include <cmath>
#include <cstring>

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
            if (length > 62.0f) delta = Vector2Scale(Vector2Normalize(delta), 62.0f);
            if (length > 8.0f) move = Vector2Scale(delta, 1.0f / 62.0f);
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

static int FindAnimation(const ModelAnimation *animations, int count, const char *needle) {
    for (int i = 0; i < count; ++i) {
        if (std::strstr(animations[i].name, needle)) return i;
    }
    return -1;
}

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "0317");
    SetTargetFPS(60);

    Texture2D groundTexture = LoadTexture("assets/textures/ground.png");
    Texture2D wallTexture = LoadTexture("assets/textures/wall.png");
    const bool hasGroundTexture = groundTexture.id != 0;
    const bool hasWallTexture = wallTexture.id != 0;

    // 48 x 48 metre enclosed test space.
    const Vector3 floorCenter{0.0f, -0.15f, 0.0f};
    const Vector3 floorSize{48.0f, 0.3f, 48.0f};
    const Vector3 walls[] = {
        {0.0f, 2.5f, -24.0f}, {0.0f, 2.5f, 24.0f},
        {-24.0f, 2.5f, 0.0f}, {24.0f, 2.5f, 0.0f}
    };
    const Vector3 wallSizes[] = {
        {48.0f, 5.0f, 0.35f}, {48.0f, 5.0f, 0.35f},
        {0.35f, 5.0f, 48.0f}, {0.35f, 5.0f, 48.0f}
    };

    // The full-detail CC0 character is downloaded by CMake into this path.
    Model character{};
    bool hasCharacter = false;
    ModelAnimation *animations = nullptr;
    unsigned int animationCount = 0;
    int idleAnimation = -1;
    int walkAnimation = -1;
    int activeAnimation = -1;
    int animationFrame = 0;

    if (FileExists("assets/characters/casual-walker.glb")) {
        character = LoadModel("assets/characters/casual-walker.glb");
        hasCharacter = character.meshCount > 0;
        if (hasCharacter) {
            int loadedAnimationCount = 0;
            animations = LoadModelAnimations("assets/characters/casual-walker.glb", &loadedAnimationCount);
            animationCount = (unsigned int)std::max(loadedAnimationCount, 0);
            idleAnimation = FindAnimation(animations, (int)animationCount, "idle");
            walkAnimation = FindAnimation(animations, (int)animationCount, "walk");
            activeAnimation = idleAnimation >= 0 ? idleAnimation : (animationCount > 0 ? 0 : -1);
        }
    }

    Model floorModel = LoadModelFromMesh(GenMeshCube(floorSize.x, floorSize.y, floorSize.z));
    Model wallModels[4];
    for (int i = 0; i < 4; ++i) {
        wallModels[i] = LoadModelFromMesh(GenMeshCube(wallSizes[i].x, wallSizes[i].y, wallSizes[i].z));
    }
    if (hasGroundTexture) floorModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = groundTexture;
    for (int i = 0; i < 4; ++i) {
        if (hasWallTexture) wallModels[i].materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = wallTexture;
    }

    Player player;
    Camera3D camera{};
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = 58.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose()) {
        const float dt = std::min(GetFrameTime(), 0.033f);
        Vector2 input = ReadMobileMove();

        // Keyboard controls are kept for optional desktop preview.
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) input.y += 1.0f;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) input.y -= 1.0f;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) input.x -= 1.0f;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) input.x += 1.0f;
        if (Vector2Length(input) > 1.0f) input = Vector2Normalize(input);

        const Vector3 forward{0.0f, 0.0f, -1.0f};
        const Vector3 right{1.0f, 0.0f, 0.0f};
        Vector3 movement = Vector3Add(Vector3Scale(right, input.x), Vector3Scale(forward, input.y));
        if (Vector3Length(movement) > 0.001f) movement = Vector3Normalize(movement);
        Vector3 delta = Vector3Scale(movement, player.speed * dt);

        Vector3 candidate = player.position;
        candidate.x = std::clamp(candidate.x + delta.x, -22.8f, 22.8f);
        candidate.z = std::clamp(candidate.z + delta.z, -22.8f, 22.8f);

        bool blocked = false;
        for (int i = 0; i < 4; ++i) {
            if (CircleHitsBox(candidate, 0.42f, walls[i], wallSizes[i])) {
                blocked = true;
                break;
            }
        }
        if (!blocked) player.position = candidate;

        const bool moving = Vector2Length(input) > 0.08f;
        if (moving) {
            player.yaw = std::atan2(movement.x, -movement.z);
        }

        const int wantedAnimation = moving && walkAnimation >= 0 ? walkAnimation : idleAnimation;
        if (wantedAnimation >= 0 && wantedAnimation != activeAnimation) {
            activeAnimation = wantedAnimation;
        }
        if (hasCharacter && activeAnimation >= 0 && animations) {
            const int count = animations[activeAnimation].frameCount;
            if (count > 0) {
                const float fps = 30.0f;
                animationFrame = (int)(GetTime() * fps) % count;
                UpdateModelAnimation(character, animations[activeAnimation], animationFrame);
            }
        }

        const Vector3 back{std::sin(player.yaw), 0.0f, std::cos(player.yaw)};
        camera.target = Vector3Add(player.position, Vector3{0.0f, 1.35f, 0.0f});
        camera.position = Vector3Add(camera.target,
            Vector3Add(Vector3Scale(back, 4.0f), Vector3{0.0f, 1.75f, 0.0f}));

        BeginDrawing();
        ClearBackground(Color{105, 115, 123, 255});
        BeginMode3D(camera);

        DrawModel(floorModel, floorCenter, 1.0f, hasGroundTexture ? WHITE : DARKGRAY);

        for (int i = 0; i < 4; ++i) {
            DrawModel(wallModels[i], walls[i], 1.0f, hasWallTexture ? WHITE : GRAY);
        }

        // No primitive or low-poly character substitute: the real rigged GLB is required.
        if (hasCharacter) {
            DrawModelEx(character, player.position, Vector3{0.0f, 1.0f, 0.0f},
                player.yaw * RAD2DEG + 180.0f, Vector3{1.0f, 1.0f, 1.0f}, WHITE);
        }

        EndMode3D();

        const Vector2 joyCenter{105.0f, (float)GetScreenHeight() - 112.0f};
        DrawCircleV(joyCenter, 62.0f, Fade(DARKGRAY, 0.48f));
        DrawCircleLines((int)joyCenter.x, (int)joyCenter.y, 62.0f, Fade(RAYWHITE, 0.65f));
        DrawCircleV(Vector2Add(joyCenter, Vector2Scale(Vector2{input.x, -input.y}, 42.0f)),
            25.0f, Fade(RAYWHITE, 0.78f));
        DrawText("0317", 22, 22, 20, RAYWHITE);
        EndDrawing();
    }

    UnloadModel(floorModel);
    for (int i = 0; i < 4; ++i) UnloadModel(wallModels[i]);
    if (animations) UnloadModelAnimations(animations, (int)animationCount);
    if (hasCharacter) UnloadModel(character);
    if (hasGroundTexture) UnloadTexture(groundTexture);
    if (hasWallTexture) UnloadTexture(wallTexture);
    CloseWindow();
    return 0;
}
