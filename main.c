/*
 * Based loosely on raylib template
 */
#include "raylib.h"
#include "raymath.h"
#include "screens.h"
#include "car_state.h"
#include "loader.h"

#include "stdio.h"

#define RLIGHTS_IMPLEMENTATION
#include "../examples/shaders/rlights.h"

#if defined(PLATFORM_DESKTOP)
    #define GLSL_VERSION            330
#else   // PLATFORM_ANDROID, PLATFORM_WEB
    #define GLSL_VERSION            100
#endif

#define NUM_SCREENS 2

Font font = { 0 };
Font errfont = { 0 };
Camera camera = { 0 };
Shader shader;

static void UpdateDrawFrame(void);

static const int screenWidth    =  SCREEN_WIDTH;
static const int screenHeight   = SCREEN_HEIGHT;

int current_screen = 0;
void (*screendrawfunc[])() = {DrawDefaultScreen, DrawBrakeTestScreen};

int main(void) {
    // SetTraceLogLevel(LOG_NONE);  // Disables all raylib console logs
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(screenWidth, screenHeight, "v68-dash-display");

    camera.position = (Vector3){ 0.0f, 4.0f, 10.0f };    // Camera position
    camera.target = (Vector3){ 0.0f, 1.0f, 0.0f };       // Camera looking at point
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };           // Camera up vector (rotation towards target)
    camera.fovy = 12.5f;                                 // Camera field-of-view Y
    camera.projection = CAMERA_ORTHOGRAPHIC;             // Camera mode type

    shader = LoadShader("./model/lighting.vs", "./model/lighting.fs");
    // Get some required shader locations
    shader.locs[SHADER_LOC_VECTOR_VIEW] = GetShaderLocation(shader, "viewPos");
    printf("shader loc: %d\n", shader.locs[SHADER_LOC_COLOR_DIFFUSE]);
    Light mainlight = CreateLight(LIGHT_DIRECTIONAL, (Vector3){ 2, 1, 1 }, Vector3Zero(), WHITE, shader);
    mainlight.enabled = 1;
    UpdateLightValues(shader, mainlight);

    // Ambient light level (some basic lighting)
    int ambientLoc = GetShaderLocation(shader, "ambient");
    SetShaderValue(shader, ambientLoc, (float[4]){ 0.3f, 0.3f, 0.3f, 1.0f }, SHADER_UNIFORM_VEC4);

    LoadingStart();

    /* these fonts come with the raspberry pi */
    font = LoadFontEx("fonts/NimbusSans-Bold.otf", (int)(SCREEN_HEIGHT * 0.625), 0, 250);
    errfont = LoadFontEx("fonts/NimbusSansNarrow-Bold.otf", (int)(SCREEN_HEIGHT * 0.1), 0, 250);

    /* set to escape key by default. */
    while (!WindowShouldClose() && (LoadingStage() < LOADING_DONE_STAGE)) {
        UpdateDrawFrame();
    }

    StartLoadingEndAnim();
    LoadingCleanup();

    while (!WindowShouldClose()) {
        UpdateDrawFrame();
    }

    UnloadFont(font);
    UnloadFont(errfont);

    CloseAudioDevice();
    CloseWindow();

    return 0;
}

// Update and draw game frame
static void UpdateDrawFrame(void) {
    CST_Update(); /* update carstate timers */

    float cameraPos[3] = { camera.position.x, camera.position.y, camera.position.z };
    SetShaderValue(shader, shader.locs[SHADER_LOC_VECTOR_VIEW], cameraPos, SHADER_UNIFORM_VEC3);

    if (!LoadingAnimFinished()) {
        if (IsKeyDown(KEY_RIGHT)) current_screen++;

        if (current_screen == -1) current_screen = NUM_SCREENS - 1;
        if (current_screen == NUM_SCREENS) current_screen = 0;
    }

    BeginDrawing();
        ClearBackground(BLACK);
        if (LoadingFinished())
            screendrawfunc[current_screen]();
        if (!LoadingAnimFinished())
            DrawLoadingScreen();
    EndDrawing();
    //----------------------------------------------------------------------------------
}
