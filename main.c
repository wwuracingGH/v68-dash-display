/*
 * Based loosely on raylib template
 */
#include <time.h>
#include "raylib.h"
#include "screens.h"
#include "can_interface.h"
#include "car_state.h"
#include "datalogging.h"

#define NUM_SCREENS 2

Font font = { 0 };
Font errfont = { 0 };
Camera camera = { 0 };

static void UpdateDrawFrame(void);

static const int screenWidth    =  SCREEN_WIDTH;
static const int screenHeight   = SCREEN_HEIGHT;

extern float load_end_anim;
int current_screen = 0;
void (*screendrawfunc[])() = {DrawDefaultScreen, DrawBrakeTestScreen};

int main(void) {
    // SetTraceLogLevel(LOG_NONE);  // Disables all raylib console logs
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(screenWidth, screenHeight, "v68-dash-display");

    camera.position = (Vector3){ 0.0f, 8.0f, 10.0f };  // Camera position
    camera.target = (Vector3){ 0.0f, 1.0f, 0.0f };       // Camera looking at point
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };           // Camera up vector (rotation towards target)
    camera.fovy = 12.5f;                                 // Camera field-of-view Y
    camera.projection = CAMERA_ORTHOGRAPHIC;             // Camera mode type

    SetupCAN();
    CST_Setup(GetTime());
    construct_blacklist();

    /* these fonts come with the raspberry pi */
    font = LoadFontEx("fonts/NimbusSans-Bold.otf", (int)(SCREEN_HEIGHT * 0.625), 0, 250);
    errfont = LoadFontEx("fonts/NimbusSansNarrow-Bold.otf", (int)(SCREEN_HEIGHT * 0.1), 0, 250);

    /* set to escape key by default. */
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

    if (load_end_anim < 0.01f) {
        if (IsKeyDown(KEY_RIGHT)) current_screen++;

        if (current_screen == -1) current_screen = NUM_SCREENS - 1;
        if (current_screen == NUM_SCREENS) current_screen = 0;
    }

    BeginDrawing();
        ClearBackground(BLACK);
        if (load_end_anim < 1.0f)
            screendrawfunc[current_screen]();
        if (load_end_anim > 0.0f)
            DrawLoadingScreen();
    EndDrawing();
    //----------------------------------------------------------------------------------
}
