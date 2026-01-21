#include "pid_controller.h"
#include "esp_log.h"
#include <string.h>
#include <assert.h>
#include <math.h>

static const char *TAG = "PID";

#define INTEGRAL_WINDUP_LIMIT 500.0f
#define MIN_DT_MS 0.1f
#define MAX_DT_MS 100.0f

static pid_gains_t s_gains[PID_AXIS_MAX] = {0};
static pid_state_t s_state[PID_AXIS_MAX] = {0};
static bool s_initialized[PID_AXIS_MAX] = {false};
static float s_prev_error[PID_AXIS_MAX] = {0.0f};

static float s_clamp(float value, float min_val, float max_val);

static float s_clamp(float value, float min_val, float max_val) {
    assert(max_val >= min_val);
    
    if (value > max_val) {
        return max_val;
    }
    if (value < min_val) {
        return min_val;
    }
    return value;
}

esp_err_t pid_init(pid_axis_e axis, const pid_gains_t* gains) {
    assert(axis < PID_AXIS_MAX);
    assert(gains != NULL);
    assert(gains->output_max > gains->output_min);
    assert(gains->kp >= 0.0f);
    
    memcpy(&s_gains[axis], gains, sizeof(pid_gains_t));
    memset(&s_state[axis], 0, sizeof(pid_state_t));
    s_prev_error[axis] = 0.0f;
    s_initialized[axis] = true;
    
    ESP_LOGI(TAG, "PID axis %d init: Kp=%.3f Ki=%.4f Kd=%.3f", 
             axis, gains->kp, gains->ki, gains->kd);
    
    return ESP_OK;
}

int32_t pid_calculate(pid_axis_e axis, float setpoint, float actual, 
                      float dt_ms) {
    assert(axis < PID_AXIS_MAX);
    assert(s_initialized[axis] == true);
    assert(dt_ms > 0.0f);
    assert(dt_ms < 1000.0f);
    
    float dt_clamped = s_clamp(dt_ms, MIN_DT_MS, MAX_DT_MS);
    float dt_s = dt_clamped / 1000.0f;
    
    float error = setpoint - actual;
    s_state[axis].error = error;
    
    float p_term = s_gains[axis].kp * error;
    
    s_state[axis].integral += error * dt_s;
    s_state[axis].integral = s_clamp(s_state[axis].integral,
                                     -INTEGRAL_WINDUP_LIMIT,
                                     INTEGRAL_WINDUP_LIMIT);
    float i_term = s_gains[axis].ki * s_state[axis].integral;
    
    float error_delta = (error - s_prev_error[axis]) / dt_s;
    s_state[axis].derivative = error_delta;
    float d_term = s_gains[axis].kd * error_delta;
    s_prev_error[axis] = error;
    
    float output = p_term + i_term + d_term;
    
    output = s_clamp(output, s_gains[axis].output_min, 
                    s_gains[axis].output_max);
    
    s_state[axis].output = output;
    s_state[axis].update_count++;
    
    return (int32_t)output;
}

esp_err_t pid_update_gains(pid_axis_e axis, const pid_gains_t* gains) {
    assert(axis < PID_AXIS_MAX);
    assert(gains != NULL);
    assert(gains->output_max > gains->output_min);
    
    memcpy(&s_gains[axis], gains, sizeof(pid_gains_t));
    ESP_LOGI(TAG, "PID axis %d gains updated", axis);
    
    return ESP_OK;
}

esp_err_t pid_get_gains(pid_axis_e axis, pid_gains_t* gains) {
    assert(axis < PID_AXIS_MAX);
    assert(gains != NULL);
    
    memcpy(gains, &s_gains[axis], sizeof(pid_gains_t));
    return ESP_OK;
}

void pid_reset(pid_axis_e axis) {
    assert(axis < PID_AXIS_MAX);
    
    memset(&s_state[axis], 0, sizeof(pid_state_t));
    s_prev_error[axis] = 0.0f;
    
    ESP_LOGI(TAG, "PID axis %d reset", axis);
}

void pid_get_state(pid_axis_e axis, pid_state_t* state) {
    assert(axis < PID_AXIS_MAX);
    assert(state != NULL);
    
    memcpy(state, &s_state[axis], sizeof(pid_state_t));
}
