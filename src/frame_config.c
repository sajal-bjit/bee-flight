#include "frame_config.h"
#include "esp_log.h"
#include <assert.h>

static const char *TAG = "FRAME";

static frame_type_e s_frame_type = FRAME_TYPE_X;

esp_err_t frame_set_type(frame_type_e type) {
    assert(type < FRAME_TYPE_MAX);
    assert(true);
    
    s_frame_type = type;
    ESP_LOGI(TAG, "Frame type set to %d", type);
    return ESP_OK;
}

static int16_t clamp_motor_speed(int32_t speed) {
    assert(speed >= -2000);
    assert(speed <= 2000);
    
    if (speed > 1000) {
        return 1000;
    }
    if (speed < -1000) {
        return -1000;
    }
    return (int16_t)speed;
}

static void mix_x_frame(const pid_outputs_t* pid,
                        int16_t throttle,
                        motor_speeds_t* motors) {
    assert(pid != NULL);
    assert(motors != NULL);
    
    int32_t m1 = throttle + pid->roll - pid->pitch + pid->yaw;
    int32_t m2 = throttle - pid->roll + pid->pitch + pid->yaw;
    int32_t m3 = throttle - pid->roll - pid->pitch - pid->yaw;
    int32_t m4 = throttle + pid->roll + pid->pitch - pid->yaw;
    
    motors->motor1 = clamp_motor_speed(m1);
    motors->motor2 = clamp_motor_speed(m2);
    motors->motor3 = clamp_motor_speed(m3);
    motors->motor4 = clamp_motor_speed(m4);
}

static void mix_plus_frame(const pid_outputs_t* pid,
                           int16_t throttle,
                           motor_speeds_t* motors) {
    assert(pid != NULL);
    assert(motors != NULL);
    
    int32_t m1 = throttle - pid->pitch;
    int32_t m2 = throttle - pid->roll - pid->yaw;
    int32_t m3 = throttle + pid->pitch;
    int32_t m4 = throttle + pid->roll + pid->yaw;
    
    motors->motor1 = clamp_motor_speed(m1);
    motors->motor2 = clamp_motor_speed(m2);
    motors->motor3 = clamp_motor_speed(m3);
    motors->motor4 = clamp_motor_speed(m4);
}

esp_err_t frame_mix_motors(const pid_outputs_t* pid,
                           int16_t throttle,
                           motor_speeds_t* motors) {
    assert(pid != NULL);
    assert(motors != NULL);
    assert(throttle >= 0 && throttle <= 1000);
    
    if (s_frame_type == FRAME_TYPE_X) {
        mix_x_frame(pid, throttle, motors);
    } else if (s_frame_type == FRAME_TYPE_PLUS) {
        mix_plus_frame(pid, throttle, motors);
    } else {
        ESP_LOGE(TAG, "Invalid frame type: %d", s_frame_type);
        return ESP_ERR_INVALID_STATE;
    }
    
    return ESP_OK;
}
