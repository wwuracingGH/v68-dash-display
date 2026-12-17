#include "../screens.h"

#include <math.h>
#include <stdio.h>
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "loader.h"

#include "screens/common.h"
#include "../car_state.h"

Vector3 position = { -10.0f, 0.0f, 0.0f };
Vector3 rot_vec = { 0.0f, 1.0f, 0.0f };

int has_loaded_model;
Model car_model, plane_model;

const Vector3 pos_offscreen = { 10.0f, 15.0f, 0.0f };
const Vector3 pos_right     = { 10.5f, -0.5f, 0.0f };
const Vector3 pos_left      = { -10.5f,-0.5f, 0.0f };
const Vector3 pos_offscreen2 = { 30.0f,-0.5f, 0.0f };

float rot_angle = 0.0f;
const float rot_speed = 180.0f;
const float car_scale = 1.7f;

extern int current_screen;

float beginning_anim = 2.5f;
float load_end_anim = 1.5f;

float easeOutElastic(float);
float easeInQuart(float);
float easeInOutQuart(float);

float easeOutElastic(float x) {
    const float c1 = 1.70158;
    const float c3 = c1 + 1.0f;

    return 1.0f + (c3 * (x - 1.0f) * (x - 1.0f) * (x - 1.0f)) + (c1 * (x - 1.0f) * (x - 1.0f));
}

float easeInOutQuart(float x) {
    return x < 0.5f ? 8.0f * x * x * x * x : 1.0f - pow(-2.0f * x + 2.0f, 4.0f) / 2.0f;
}

float easeInQuart(float x) {
    return x * x * x * x;
}

Texture2D splash = {};
Texture2D splashbg = {};

void DrawLoadingText() {
    int stage = LoadingStage();
    const Vector2 pos = { GetScreenWidth() * 0.4f, GetScreenHeight() * 0.5f };
    DrawTextEx(errfont, LoadingGetMessage(stage), pos, errfont.baseSize*0.65f, 0, WHITE);
    for (int i = 1; i <= stage; i++) {
        Vector2 pos2 = { pos.x, pos.y + (GetScreenHeight()/14) * i };
        char message[100];
        snprintf(message, 100, "%s Done!", LoadingGetMessage(stage - i));
        DrawTextEx(errfont, message, pos2, errfont.baseSize*0.65f, 0, GRAY);
    }
}

void DrawLoadingScreen() {
    const Color bg1 = (Color){200, 195, 190, 255};
    const Color bg2 = (Color){25, 25, 25, 255};

    if (!has_loaded_model) {
        car_model = LoadModel("model/car.obj");
        splash = LoadTexture("model/splash.png");
        splashbg = LoadTexture("model/carbg.png");
        for (int i = 0; i < car_model.materialCount; i++) {
            car_model.materials[i].shader = shader;
        }
        has_loaded_model = 1;
        beginning_anim += GetFrameTime();

        plane_model = LoadModel("model/plane.obj");
        plane_model.materials[0].shader = shader;
    }

    float mix_val = beginning_anim + ((load_end_anim > 1.01f) ? 0.0f : (1.0f - load_end_anim));
    mix_val = pow(mix_val, 16);
    Color bg = ColorLerp(bg2, bg1, Clamp(mix_val, 0.0f, 1.0f));

    float end_anim_val = easeInQuart(Clamp(1.0f - load_end_anim, 0.0f, 1.0f));
    DrawRectangle(end_anim_val * 1500, 0,  GetScreenWidth() * (1.0f - end_anim_val), GetScreenHeight(), bg);


    rot_angle += rot_speed * GetFrameTime();
    if (rot_angle > 360) rot_angle -= 360;


    if (beginning_anim > 1.0f) {
        position = Vector3Lerp(pos_offscreen, pos_right, easeOutElastic(2.0f - beginning_anim));
        beginning_anim -= GetFrameTime() * 2.0f;
    } else if (beginning_anim > 0.0f) {
        position = Vector3Lerp(pos_left, pos_right, easeInOutQuart(beginning_anim));
        beginning_anim -= GetFrameTime() * 1.4f;
    } else {
        position = Vector3Lerp(pos_left, pos_offscreen2, easeInQuart(Clamp(1.0f - load_end_anim, 0.0f, 1.0f)));
    }

    float begin_anim_val = easeInOutQuart(Clamp(beginning_anim, 0.0f, 1.0f));

    if (load_end_anim > 0.15f && begin_anim_val < 0.9f) {
        Vector2 pos = {end_anim_val * 1500, 0};
        float anim_val = load_end_anim < 1.3f ? begin_anim_val : 1.0f - end_anim_val;
        Rectangle cutout = {end_anim_val * 1500, 0, (1.0f - end_anim_val) * 1500, GetScreenHeight()};
        DrawTextureRec(splash, cutout, pos, WHITE);
        if (load_end_anim > 0.24f)
            DrawLoadingText();
    }

    Vector2 carpos_2d = GetWorldToScreen(position, camera);
    float bgwidth = (begin_anim_val * GetScreenWidth() * 0.55f) + (GetScreenWidth() * 0.50f);
    Rectangle carsplash_rect = {splashbg.width - bgwidth, 0, bgwidth, GetScreenHeight()};
    Vector2 screen_left = {carpos_2d.x + (GetScreenWidth() * 0.2f) - bgwidth, 0};
    DrawTextureRec(splashbg, carsplash_rect, screen_left, WHITE);
   
    if (load_end_anim <= 1.0f)
        load_end_anim -= 1.0f * GetFrameTime();

    BeginMode3D(camera);
        Draw3dCarScene();
    EndMode3D();
}

void Draw3dCarScene() {
    DrawModel(plane_model, Vector3Add(position, (Vector3){-0.5, 0, 0}), 1.4f, WHITE);
    DrawModelEx(car_model, position, rot_vec, rot_angle, (Vector3){ car_scale, car_scale, car_scale }, WHITE);
}

void StartLoadingEndAnim(void) {
    load_end_anim = 1.0f;
    beginning_anim = 0.0f;
}

int LoadingFinished(void) {
    return load_end_anim <= 1.0f;
}

int LoadingAnimFinished(void) {
    return load_end_anim <= 0.0f;
}
