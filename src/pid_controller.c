#include "pid_controller.h"
#include "esp_log.h"
#include <string.h>
#include <assert.h>

static const char *TAG = "PID";

static pid_gains_t s_gains[PID_AXIS_MAX] = {0};
static pid_state_t s_state[PID_AXIS_MAX] = {0};
static bool s_initialized[PID_AXIS_MAX] = {false};

esp_err_t pid_init(pid_axis_e axis, const pid_gains_t* gains) {
    assert(axis < PID_AXIS_MAX);
    assert(gains != NULL);
    assert(gains->output_max > gains->output_min);
    
    memcpy(&s_gains[axis], gains, sizeof(pid_gains_t));
    memset(&s_state[axis], 0, sizeof(pid_state_t));
    s_initialized[axis] = true;
    
    ESP_LOGI(TAG, "PID axis %d initialized (Kp=%.2f, Ki=%.2f, Kd=%.2f)", 
             axis, gains->kp, gains->ki, gains->kd);
    return ESP_OK;
}

int32_t pid_calculate(pid_axis_e axis, float setpoint, float actual, float dt_ms) {
    assert(axis < PID_AXIS_MAX);
    assert(s_initialized[axis] == true);
    assert(dt_ms > 0.0f);
    
    s_state[axis].update_count++;
    return 0;
}

esp_err_t pid_update_gains(pid_axis_e axis, const pid_gains_t* gains) {
    assert(axis < PID_AXIS_MAX);
    assert(gains != NULL);
    
    memcpy(&s_gains[axis], gains, sizeof(pid_gains_t));
    ESP_LOGI(TAG, "PID axis %d gains updated", axis);
    return ESP_OK;
}

void pid_reset(pid_axis_e axis) {
    assert(axis < PID_AXIS_MAX);
    assert(s_initialized[axis] == true || s_initialized[axis] == false);
    
    memset(&s_state[axis], 0, sizeof(pid_state_t));
    ESP_LOGI(TAG, "PID axis %d reset", axis);
}

void pid_get_state(pid_axis_e axis, pid_state_t* state) {
    assert(axis < PID_AXIS_MAX);
    assert(state != NULL);
    
    memcpy(state, &s_state[axis], sizeof(pid_state_t));
}
