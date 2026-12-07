#ifndef _LOADER_H_
#define _LOADER_H_

#define LOADING_DONE_STAGE 3

void LoadingStart(void);

int LoadingStage(void);
const char* LoadingGetMessage(int stage);

void LoadingCleanup(void);

#endif