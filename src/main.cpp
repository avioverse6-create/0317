#include "raylib.h"
#include "raymath.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include <cstdio>
#include <csignal>
#include <fcntl.h>
#include <unistd.h>
#include <android/log.h>

static char diagnosticLog[8192] = {0};
static char diagnosticStage[160] = "BOOT";
static char previousSession[2048] = {0};
static bool hadPreviousCrash = false;
static const char *DIAG_DIR = "/data/user/0/com.avioverse.game0317/files";
static volatile sig_atomic_t crashSignal = 0;
static char crashStage[160] = "NATIVE ENTRY";

static void WritePersistentStage(const char *stage) {
    char path[256];
    std::snprintf(path, sizeof(path), "%s/0317_stage.txt", DIAG_DIR);
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0) { write(fd, stage, std::strlen(stage)); fsync(fd); close(fd); }
    __android_log_print(ANDROID_LOG_INFO, "0317-DIAG", "STAGE: %s", stage);
}

static void NativeCrashHandler(int sig) {
    crashSignal = sig;
    const char prefix[] = "NATIVE CRASH: signal=";
    char number[24];
    int n = std::snprintf(number, sizeof(number), "%d", (int)sig);
    char path[256];
    std::snprintf(path, sizeof(path), "%s/0317_crash.txt", DIAG_DIR);
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0) {
        write(fd, prefix, sizeof(prefix) - 1);
        if (n > 0) write(fd, number, (size_t)n);
        const char mid[] = "\\nLast native stage: ";
        write(fd, mid, sizeof(mid) - 1);
        write(fd, crashStage, strnlen(crashStage, sizeof(crashStage)));
        write(fd, "\\n", 1);
        fsync(fd);
        close(fd);
    }
    const struct sigaction action = {};
    sigaction(sig, &action, nullptr);
    kill(getpid(), sig);
}

static void DiagnosticLog(const char *message) {
    const size_t used = std::strlen(diagnosticLog);
    if (used > sizeof(diagnosticLog) - 320) {
        std::memmove(diagnosticLog, diagnosticLog + 2048, sizeof(diagnosticLog) - 2048);
        diagnosticLog[sizeof(diagnosticLog) - 2048] = '\0';
    }
    const size_t pos = std::strlen(diagnosticLog);
    std::snprintf(diagnosticLog + pos, sizeof(diagnosticLog) - pos, "%s\n", message);
    SaveFileText("0317_diagnostic.log", diagnosticLog);
    char state[256];
    std::snprintf(state, sizeof(state), "RUNNING | stage=%s", diagnosticStage);
    SaveFileText("0317_session.state", state);
}

static void DiagnosticStage(const char *stage) {
    std::snprintf(diagnosticStage, sizeof(diagnosticStage), "%s", stage);
    std::snprintf(crashStage, sizeof(crashStage), "%s", stage);
    WritePersistentStage(stage);
    DiagnosticLog(stage);
}

static void DrawDiagnosticConsole(void) {
    const int sw = GetScreenWidth();
    DrawRectangle(12, 12, sw - 24, 164, Fade(BLACK, 0.82f));
    DrawRectangleLines(12, 12, sw - 24, 164, LIME);
    DrawText("0317 DIAGNOSTIC CONSOLE", 22, 20, 17, LIME);
    if (hadPreviousCrash) {
        DrawText("PREVIOUS RUN INTERRUPTED - LAST SAVED LOG:", 22, 43, 14, ORANGE);
        int y = 62;
        char copy[sizeof(previousSession)];
        std::snprintf(copy, sizeof(copy), "%s", previousSession);
        char *line = std::strtok(copy, "\n");
        int count = 0;
        while (line && count < 4) {
            DrawText(line, 22, y, 12, RAYWHITE);
            y += 17;
            line = std::strtok(nullptr, "\n");
            ++count;
        }
    } else {
        DrawText(TextFormat("STAGE: %s", diagnosticStage), 22, 45, 14, RAYWHITE);
        int y = 66;
        char copy[sizeof(diagnosticLog)];
        std::snprintf(copy, sizeof(copy), "%s", diagnosticLog);
        char *lines[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
        int count = 0;
        char *line = std::strtok(copy, "\n");
        while (line) {
            if (count < 5) lines[count++] = line;
            else {
                for (int i = 0; i < 4; ++i) lines[i] = lines[i + 1];
                lines[4] = line;
            }
            line = std::strtok(nullptr, "\n");
        }
        for (int i = 0; i < count; ++i) {
            DrawText(lines[i], 22, y, 12, RAYWHITE);
            y += 17;
        }
    }
}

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


int main() {
    struct sigaction crashAction = {};
    crashAction.sa_handler = NativeCrashHandler;
    sigemptyset(&crashAction.sa_mask);
    crashAction.sa_flags = SA_RESETHAND;
    sigaction(SIGSEGV, &crashAction, nullptr);
    sigaction(SIGABRT, &crashAction, nullptr);
    sigaction(SIGBUS, &crashAction, nullptr);
    sigaction(SIGILL, &crashAction, nullptr);
    sigaction(SIGFPE, &crashAction, nullptr);
    DiagnosticStage("NATIVE MAIN ENTERED");
    if (FileExists("0317_diagnostic.log")) {
        char *oldLog = LoadFileText("0317_diagnostic.log");
        if (oldLog) {
            std::snprintf(previousSession, sizeof(previousSession), "%s", oldLog);
            UnloadFileText(oldLog);
        }
    }
    if (FileExists("0317_session.state")) {
        char *oldState = LoadFileText("0317_session.state");
        if (oldState) {
            hadPreviousCrash = std::strncmp(oldState, "RUNNING", 7) == 0;
            UnloadFileText(oldState);
        }
    }
    DiagnosticStage("ENTER MAIN");
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    DiagnosticStage("BEFORE InitWindow");
    InitWindow(1280, 720, "0317");
    DiagnosticStage("AFTER InitWindow");
    SetTargetFPS(60);

    DiagnosticStage("BEFORE GROUND TEXTURE");
    Texture2D groundTexture = LoadTexture("assets/textures/ground.png");
    DiagnosticLog(TextFormat("GROUND texture id=%u", groundTexture.id));
    DiagnosticStage("BEFORE WALL TEXTURE");
    Texture2D wallTexture = LoadTexture("assets/textures/wall.png");
    DiagnosticLog(TextFormat("WALL texture id=%u", wallTexture.id));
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

    // DIAGNOSTIC BUILD: disable GLB loading to isolate the startup crash.
    const bool hasCharacter = false;

    DiagnosticStage("BEFORE FLOOR MESH");
    Model floorModel = LoadModelFromMesh(GenMeshCube(floorSize.x, floorSize.y, floorSize.z));
    DiagnosticStage("AFTER FLOOR MESH");
    Model wallModels[4];
    for (int i = 0; i < 4; ++i) {
        wallModels[i] = LoadModelFromMesh(GenMeshCube(wallSizes[i].x, wallSizes[i].y, wallSizes[i].z));
        DiagnosticLog(TextFormat("WALL MESH %d created", i));
    }
    if (hasGroundTexture) floorModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = groundTexture;
    for (int i = 0; i < 4; ++i) {
        if (hasWallTexture) wallModels[i].materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = wallTexture;
    }

    DiagnosticStage("SCENE READY");
    Player player;
    Camera3D camera{};
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = 58.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    DiagnosticStage("ENTER GAME LOOP");
    int diagnosticFrameCounter = 0;
    while (!WindowShouldClose()) {
        if ((diagnosticFrameCounter++ % 120) == 0) DiagnosticStage("GAME LOOP RUNNING");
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

        // Character and animation code disabled in diagnostic build.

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

        // DIAGNOSTIC BUILD: character rendering disabled.
        DrawText("DIAGNOSTIC: MODEL OFF", 22, 50, 18, YELLOW);

        EndMode3D();

        const Vector2 joyCenter{105.0f, (float)GetScreenHeight() - 112.0f};
        DrawCircleV(joyCenter, 62.0f, Fade(DARKGRAY, 0.48f));
        DrawCircleLines((int)joyCenter.x, (int)joyCenter.y, 62.0f, Fade(RAYWHITE, 0.65f));
        DrawCircleV(Vector2Add(joyCenter, Vector2Scale(Vector2{input.x, -input.y}, 42.0f)),
            25.0f, Fade(RAYWHITE, 0.78f));
        DrawText("0317", 22, 184, 20, RAYWHITE);
        DrawDiagnosticConsole();
        EndDrawing();
    }

    DiagnosticStage("NORMAL EXIT");
    SaveFileText("0317_session.state", "CLOSED NORMALLY");
    UnloadModel(floorModel);
    for (int i = 0; i < 4; ++i) UnloadModel(wallModels[i]);
    if (hasGroundTexture) UnloadTexture(groundTexture);
    if (hasWallTexture) UnloadTexture(wallTexture);
    CloseWindow();
    return 0;
}
