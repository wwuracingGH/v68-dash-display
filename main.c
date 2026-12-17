/*
 * Based loosely on raylib template
 */
#include "raylib.h"
#include "rlgl.h"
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


// Load render texture for shadowmap projection
// NOTE: Load framebuffer with only a texture depth attachment,
// no color attachment required for shadowmap
static RenderTexture2D LoadShadowmapRenderTexture(int width, int height)
{
    RenderTexture2D target = { 0 };

    target.id = rlLoadFramebuffer(); // Load an empty framebuffer
    target.texture.width = width;
    target.texture.height = height;

    if (target.id > 0)
    {
        rlEnableFramebuffer(target.id);

        // Create depth texture
        // NOTE: No need a color texture attachment for the shadowmap
        target.depth.id = rlLoadTextureDepth(width, height, false);
        target.depth.width = width;
        target.depth.height = height;
        target.depth.format = 19; // DEPTH_COMPONENT_24BIT?
        target.depth.mipmaps = 1;

        // Attach depth texture to FBO
        rlFramebufferAttach(target.id, target.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);

        // Check if fbo is complete with attachments (valid)
        if (rlFramebufferComplete(target.id)) TRACELOG(LOG_INFO, "FBO: [ID %i] Framebuffer object created successfully", target.id);

        rlDisableFramebuffer();
    }
    else TRACELOG(LOG_WARNING, "FBO: Framebuffer object can not be created");

    return target;
}

#define SHADOWMAP_RESOLUTION 1024
RenderTexture2D shadowMap;
Camera3D lightCamera = { 0 };
int shadowLoc, lightvppos;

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
    shader.locs[SHADER_LOC_COLOR_DIFFUSE] = GetShaderLocation(shader, "colDiffuse");
    shader.locs[SHADER_LOC_VERTEX_TANGENT] = 3;
    shader.locs[SHADER_LOC_MAP_METALNESS] = GetShaderLocation(shader, "metallic");
    shader.locs[SHADER_LOC_MAP_ROUGHNESS] = GetShaderLocation(shader, "roughness");
    shadowLoc = GetShaderLocation(shader, "shadow_tex");
    lightvppos = GetShaderLocation(shader, "lightspace");

    printf("shader loc: %d\n", shader.locs[SHADER_LOC_COLOR_DIFFUSE]);
    Light mainlight = CreateLight(LIGHT_DIRECTIONAL, (Vector3){ 2, 1, 1 }, Vector3Zero(), WHITE, shader);
    mainlight.enabled = 1;
    UpdateLightValues(shader, mainlight);

    shadowMap = LoadShadowmapRenderTexture(SHADOWMAP_RESOLUTION, SHADOWMAP_RESOLUTION);

    // Ambient light level (some basic lighting)
    int ambientLoc = GetShaderLocation(shader, "ambient");
    SetShaderValue(shader, ambientLoc, (float[4]){ 0.3f, 0.3f, 0.3f, 1.0f }, SHADER_UNIFORM_VEC4);

    LoadingStart();

    lightCamera.position = Vector3Scale(Vector3Subtract(mainlight.position, mainlight.target), -15.0f);
    lightCamera.target = Vector3Zero();
    lightCamera.projection = CAMERA_ORTHOGRAPHIC; // Use an orthographic projection for directional lights
    lightCamera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    lightCamera.fovy = 25.0f;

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


Matrix lightView = { 0 };
Matrix lightProj = { 0 };
Matrix lightViewProj = { 0 };
int textureActiveSlot = 10;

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

    if (!LoadingAnimFinished()) {
        BeginTextureMode(shadowMap);
            ClearBackground(WHITE);

            BeginMode3D(lightCamera);
                lightView = rlGetMatrixModelview();
                lightProj = rlGetMatrixProjection();
                Draw3dCarScene();
            EndMode3D();
        EndTextureMode();

        lightViewProj = MatrixMultiply(lightView, lightProj);
    }

    BeginDrawing();
        ClearBackground(BLACK);
        if (LoadingFinished())
            screendrawfunc[current_screen]();
        if (!LoadingAnimFinished()) {
            SetShaderValueMatrix(shader, lightvppos, lightViewProj);
            rlEnableShader(shader.id);

            rlActiveTextureSlot(textureActiveSlot);
            rlEnableTexture(shadowMap.depth.id);
            rlSetUniform(shadowLoc, &textureActiveSlot, SHADER_UNIFORM_INT, 1);

            DrawLoadingScreen();
        }
    EndDrawing();
}
