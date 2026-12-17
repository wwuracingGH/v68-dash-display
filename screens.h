/*
 * Based loosely on raylib template
 */
#ifndef SCREENS_H
#define SCREENS_H

#ifdef __cplusplus
extern "C" {            // Prevents name mangling of functions
#endif

#include "raylib.h"

#define SCREEN_WIDTH  1280
#define SCREEN_HEIGHT  480

extern Font font;
extern Font errfont;
extern Camera camera;
extern Shader shader;

void DrawLoadingScreen(void);
void DrawDefaultScreen(void);
void DrawBrakeTestScreen(void);

void StartLoadingEndAnim(void);
int LoadingFinished(void);
int LoadingAnimFinished(void);
void Draw3dCarScene(void);

#ifdef __cplusplus
}
#endif

#endif  /* SCREENS_H */
