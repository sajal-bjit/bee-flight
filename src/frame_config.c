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

esp_err_t frame_mix_motors(const pid_outputs_t* pid,
                           int16_t throttle,
                           motor_speeds_t* motors) {
    assert(pid != NULL);
    assert(motors != NULL);
    assert(throttle >= 0 && throttle <= 1000);
    
    motors->motor1 = 0;
    motors->motor2 = 0;
    motors->motor3 = 0;
    motors->motor4 = 0;
    
    return ESP_OK;
}
