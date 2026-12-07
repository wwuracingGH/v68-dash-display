#include "car_state.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "raylib.h"
#include "can_interface.h"
#include "v68-vsw-definitions/outputs/canDefinitions.h"

static int battery = 99;
static int vcu_state = 0;

static double vcu_timeout_start = 0;
static double vcu_timeout_time = 2.0; /* 2 seconds by default */

static double speed = 15.0;
static double accelX;
static double accelY;

Wheelspeeds_Groundspeed wheelspeeds;

struct {
    double lapstarttime;
    int laps;
    double bestlap;
    double last_delta;
    int delta_disp_timer;
    double pred_delta;
} lapTiming = {0, 0, 3599.99, 0, 0, 0.0};

static uint64_t mc_errors = 0;//0b100010000010001;
static uint32_t bms_errors = 0;//1 << 16 | 1 << 20;
static uint16_t vcu_flags = 0;//1 << 14 | 1 << 15;
static uint16_t plaus_latch = 0;//1;

void vcu_state_handler(struct can_frame);
void mc_error_handler(struct can_frame);
void bms_error_handler(struct can_frame);
void battery_handler(struct can_frame);
void time_cmd_handler(struct can_frame);
void vcu_wheelspeed_handler(struct can_frame frame);
void vcu_ctrl_handler(struct can_frame frame);
void vcu_estimator_handler(struct can_frame frame);
void lap(uint16_t);

void vcu_wheelspeed_handler(struct can_frame frame) {
    const double wheel_radius = 0.2;
    uint16_t speeds[4];
    memcpy(&speed, &frame.data, 8);
    /* might be 1024 */
    wheelspeeds.fl_wheelspeed = (double)speeds[0] * 1000.0 * wheel_radius;
    wheelspeeds.fr_wheelspeed = (double)speeds[1] * 1000.0 * wheel_radius;
    wheelspeeds.rl_wheelspeed = (double)speeds[2] * 1000.0 * wheel_radius;
    wheelspeeds.rr_wheelspeed = (double)speeds[3] * 1000.0 * wheel_radius;
}

void vcu_estimator_handler(struct can_frame frame) {
    CAN_VCUInternalEstimators est;
    memcpy(&est, &frame.data, 8);

    accelX = (double)est.EstAx * pow(2, -12);
    accelY = (double)est.EstAy * pow(2, -12);
    speed = (double)est.EstVx * 0.01;
}

void vcu_ctrl_handler(struct can_frame frame) {
    CAN_VCUCtrlVec ctrl;
    memcpy(&ctrl, &frame.data, 8);
    vcu_flags = ctrl.CtrlFlags;
}

void vcu_state_handler(struct can_frame frame) {
    CAN_VCUVCUState state;
    memcpy(&state, &frame.data, sizeof(state));
    vcu_state = state.State;
    plaus_latch = state.PlausabilityLatch;
    vcu_timeout_start = GetTime();
}

void mc_error_handler(struct can_frame frame) {
    uint64_t faults;
    memcpy(&faults, &frame.data, sizeof(faults));
    mc_errors = faults;
}

void bms_error_handler(struct can_frame frame) {
    CAN_BMSFaultsAndStatus faults;
    memcpy(&faults, &frame.data, sizeof(faults));
    bms_errors = (uint64_t)faults.DTCStatus1 + ((uint64_t)faults.DTCStatus2 << 16);
}

void battery_handler(struct can_frame frame) {
    battery = frame.data[0] >> 1;
}

void lap(uint16_t end_time) {
    lapTiming.last_delta = end_time - lapTiming.bestlap;
    lapTiming.delta_disp_timer = 60;
}

void time_cmd_handler(struct can_frame frame) {
    CAN_DLDashCommand dc;
    memcpy(&dc, &frame.data, sizeof(dc));

    double os_time = GetTime();
    double can_time = (0.01f * dc.TimingCurrentTime);
    
    lapTiming.pred_delta = 0.01f * dc.TimingPredictedDelta;
            
    if (frame.can_dlc == 8) {
        lapTiming.bestlap = 0.01f * dc.TimingBestLapTime;
        lap(0.01f * dc.TimingLastLapTime);
    }
    
    lapTiming.lapstarttime = os_time - can_time;
}


void CST_Setup(double flstarttime) {
    lapTiming.lapstarttime = flstarttime;

    register_message(CANID_VCU_VCUSTATE, vcu_state_handler);
    register_message(CANID_VCU_CTRL_VEC, vcu_ctrl_handler);
    register_message(CANID_VCU_WHEELSPEEDRAW, vcu_wheelspeed_handler);
    register_message(CANID_VCU_INTERNALESTIMATORS, vcu_estimator_handler);
    register_message(CANID_INV_FAULT_CODES, mc_error_handler);
    register_message(CANID_BMS_FAULTS_AND_STATUS, bms_error_handler);
    register_message(CANID_BMS_INFERRED_VALUES, battery_handler);
    register_message(CANID_DL_DASHCOMMAND, time_cmd_handler);
}

void CST_Update() {
    if (vcu_timeout_start + vcu_timeout_time < GetTime()) {
        vcu_state = 4;
    }
}

int CST_VCUState() {
    return vcu_state;
}

int CST_BatteryPercentage() {
    return battery;
}

double CST_GetElapsedLapTime(double time) {
    return time - lapTiming.lapstarttime;
}

double CST_GetBestLapTime() {
    return lapTiming.bestlap;
}

double CST_GetDeltaTime() {
    return lapTiming.last_delta;
}

int CST_GetLaps() {
    return lapTiming.laps;
}

uint64_t CST_GetMCFaults() {
    return mc_errors;
}
uint16_t CST_GetVCUFaults() {
    return vcu_flags;
}

uint32_t CST_GetBMSFaults() {
    return bms_errors;
}

int CST_GetVCUPlausabilityLatch() {
    return plaus_latch;
}

double CST_GetSpeed(void) {
    return speed;
}

double CST_GetAccelerationX(void) {
    return accelX;
}

double CST_GetAccelerationY(void) {
    return accelY;
}

Wheelspeeds_Groundspeed CST_GetWheelspeeds(void) {
    return wheelspeeds;
}
