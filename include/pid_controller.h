#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PID_MAX_OUTPUT 1000
#define PID_MIN_OUTPUT -1000

typedef enum {
    PID_AXIS_ROLL = 0,
    PID_AXIS_PITCH = 1,
    PID_AXIS_YAW = 2,
    PID_AXIS_MAX = 3
} pid_axis_e;

typedef struct {
    float kp;
    float ki;
    float kd;
    float output_max;
    float output_min;
} pid_gains_t;

typedef struct {
    float error;
    float integral;
    float derivative;
    float output;
    uint32_t update_count;
} pid_state_t;

typedef struct {
    int32_t roll;
    int32_t pitch;
    int32_t yaw;
} pid_outputs_t;

esp_err_t pid_init(pid_axis_e axis, const pid_gains_t* gains);
int32_t pid_calculate(pid_axis_e axis, float setpoint, float actual, float dt_ms);
esp_err_t pid_update_gains(pid_axis_e axis, const pid_gains_t* gains);
esp_err_t pid_get_gains(pid_axis_e axis, pid_gains_t* gains);
void pid_reset(pid_axis_e axis);
void pid_get_state(pid_axis_e axis, pid_state_t* state);

#ifdef __cplusplus
}
#endif

#endif // PID_CONTROLLER_H
