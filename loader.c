#include "loader.h"

#include <time.h>
#include <unistd.h>
#include <stdint.h>

#include "datalogging.h"
#include "pthread.h"
#include "car_state.h"
#include "can_interface.h"
#include "raylib.h"

/* minimum time before moving on in loading messages, turn off if you need a faster loading time */
#define MINIMUM_STAGE_TIME_US 100000

pthread_t loading_thread;
pthread_mutex_t stage_mtx;
volatile int stage;

const char* loading_messages[] = {
    "loading blacklist file...",
    "setting up CAN...",
    "waiting for timing message...",
    "Finished.",
    "",
    "",
};

void* loadfunc(void* args);

uint64_t thgetus() {
    struct timespec tp;
    clock_gettime(CLOCK_MONOTONIC_RAW, &tp);
    return (tp.tv_sec * 1000000) + (tp.tv_nsec / 1000);
}

void thwaituntil(uint64_t until) {
    int64_t sleeptime = until - thgetus();
    if (sleeptime > 0)
        usleep(sleeptime);
}

void* loadfunc(void* args) {
    uint64_t delay_between_loads = (uint64_t)args;
    uint64_t wait_end;

    wait_end = thgetus() + 1500000; /* wait one second */
    thwaituntil(wait_end);

    pthread_mutex_lock(&stage_mtx);
    stage = 0;
    pthread_mutex_unlock(&stage_mtx);

    wait_end = thgetus() + delay_between_loads;
    construct_blacklist();
    thwaituntil(wait_end);
    
    pthread_mutex_lock(&stage_mtx);
    stage = 1;
    pthread_mutex_unlock(&stage_mtx);

    wait_end = thgetus() + delay_between_loads;
    SetupCAN();
    thwaituntil(wait_end);
    
    pthread_mutex_lock(&stage_mtx);
    stage = 2;
    pthread_mutex_unlock(&stage_mtx);

    wait_end = thgetus() + delay_between_loads;
    /* while not recieved time message */
    while (!istimeset());
    
    CST_Setup(GetTime());
    thwaituntil(wait_end);
    
    pthread_mutex_lock(&stage_mtx);
    stage = 3;
    pthread_mutex_unlock(&stage_mtx);

    return 0;
}

void LoadingStart() {
    stage = 0;
    pthread_create(&loading_thread, NULL, loadfunc, (void*)MINIMUM_STAGE_TIME_US);
    pthread_mutex_init(&stage_mtx, NULL);
}

int LoadingStage() {
    volatile int stg;

    pthread_mutex_lock(&stage_mtx);
    stg = stage;
    pthread_mutex_unlock(&stage_mtx);
    
    return stg;
}

const char* LoadingGetMessage(int i) {
    if (i > LOADING_DONE_STAGE) return "";
    return loading_messages[i];
}

void LoadingCleanup() {
    void* retval;
    if (stage != LOADING_DONE_STAGE)
        pthread_cancel(loading_thread);
    else
        pthread_join(loading_thread, &retval);
    pthread_mutex_destroy(&stage_mtx);
}
