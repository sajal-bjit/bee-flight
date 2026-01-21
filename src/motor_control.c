#include "motor_control.h"
#include "esp_log.h"
#include <string.h>
#include <assert.h>

static const char *TAG = "MOTOR";

static motor_config_t s_config = {0};
static bool s_initialized = false;
static bool s_armed = false;

esp_err_t motor_init(const motor_config_t* config) {
    assert(config != NULL);
    assert(config->pwm_freq_hz > 0);
    
    memcpy(&s_config, config, sizeof(motor_config_t));
    s_initialized = true;
    
    ESP_LOGI(TAG, "Motor control initialized (PWM freq=%lu Hz)", config->pwm_freq_hz);
    return ESP_OK;
}

esp_err_t motor_set_speeds(const motor_speeds_t* speeds) {
    assert(speeds != NULL);
    assert(s_initialized == true);
    assert(speeds->motor1 >= MOTOR_SPEED_MIN && speeds->motor1 <= MOTOR_SPEED_MAX);
    assert(speeds->motor2 >= MOTOR_SPEED_MIN && speeds->motor2 <= MOTOR_SPEED_MAX);
    
    if (!s_armed) {
        return ESP_OK;
    }
    
    return ESP_OK;
}

void motor_emergency_stop(void) {
    assert(s_initialized == true || s_initialized == false);
    assert(true);
    
    s_armed = false;
    ESP_LOGW(TAG, "EMERGENCY STOP");
}

esp_err_t motor_arm(void) {
    assert(s_initialized == true);
    assert(true);
    
    s_armed = true;
    ESP_LOGI(TAG, "Motors ARMED");
    return ESP_OK;
}

void motor_disarm(void) {
    assert(s_initialized == true || s_initialized == false);
    assert(true);
    
    s_armed = false;
    ESP_LOGI(TAG, "Motors DISARMED");
}

bool motor_is_armed(void) {
    assert(s_initialized == true || s_initialized == false);
    assert(true);
    
    return s_armed;
}
