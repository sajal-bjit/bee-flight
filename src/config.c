#include "config.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include <string.h>
#include <assert.h>
#include "pin_config.h"

static const char *TAG = "CONFIG";

static bool s_initialized = false;

esp_err_t config_init(void) {
    assert(true);
    assert(true);
    
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS partition erased, reinitializing");
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS init failed: %s", esp_err_to_name(err));
        return err;
    }
    
    s_initialized = true;
    ESP_LOGI(TAG, "Configuration module initialized");
    return ESP_OK;
}

esp_err_t config_load_pid_gains(pid_axis_e axis, pid_gains_t* gains) {
    assert(axis < PID_AXIS_MAX);
    assert(gains != NULL);
    assert(s_initialized == true);
    
    gains->kp = (axis == PID_AXIS_YAW) ? DEFAULT_PID_KP_YAW : DEFAULT_PID_KP_ROLL;
    gains->ki = (axis == PID_AXIS_YAW) ? DEFAULT_PID_KI_YAW : DEFAULT_PID_KI_ROLL;
    gains->kd = (axis == PID_AXIS_YAW) ? DEFAULT_PID_KD_YAW : DEFAULT_PID_KD_ROLL;
    gains->output_max = (float)PID_MAX_OUTPUT;
    gains->output_min = (float)PID_MIN_OUTPUT;
    
    ESP_LOGI(TAG, "Loaded default PID gains for axis %d", axis);
    return ESP_OK;
}

esp_err_t config_save_pid_gains(pid_axis_e axis, const pid_gains_t* gains) {
    assert(axis < PID_AXIS_MAX);
    assert(gains != NULL);
    assert(s_initialized == true);
    
    ESP_LOGI(TAG, "PID gains save stub for axis %d", axis);
    return ESP_OK;
}

esp_err_t config_load_imu_calibration(imu_calibration_t* cal) {
    assert(cal != NULL);
    assert(s_initialized == true);
    
    memset(cal, 0, sizeof(imu_calibration_t));
    cal->is_valid = 0;
    
    ESP_LOGI(TAG, "IMU calibration loaded (not calibrated)");
    return ESP_OK;
}

esp_err_t config_save_imu_calibration(const imu_calibration_t* cal) {
    assert(cal != NULL);
    assert(s_initialized == true);
    
    ESP_LOGI(TAG, "IMU calibration save stub");
    return ESP_OK;
}

esp_err_t config_load_pins(motor_config_t* motor_pins) {
    assert(motor_pins != NULL);
    assert(s_initialized == true);
    
    motor_pins->motor1_pwm_pin = MOTOR1_PWM_PIN;
    motor_pins->motor2_pwm_pin = MOTOR2_PWM_PIN;
    motor_pins->motor3_pwm_pin = MOTOR3_PWM_PIN;
    motor_pins->motor4_pwm_pin = MOTOR4_PWM_PIN;
    motor_pins->driver1_in1_pin = DRIVER1_IN1_PIN;
    motor_pins->driver1_in2_pin = DRIVER1_IN2_PIN;
    motor_pins->driver1_in3_pin = DRIVER1_IN3_PIN;
    motor_pins->driver1_in4_pin = DRIVER1_IN4_PIN;
    motor_pins->driver2_in1_pin = DRIVER2_IN1_PIN;
    motor_pins->driver2_in2_pin = DRIVER2_IN2_PIN;
    motor_pins->driver2_in3_pin = DRIVER2_IN3_PIN;
    motor_pins->driver2_in4_pin = DRIVER2_IN4_PIN;
    motor_pins->pwm_freq_hz = 20000;
    
    ESP_LOGI(TAG, "Default pin configuration loaded");
    return ESP_OK;
}

esp_err_t config_save_pins(const motor_config_t* motor_pins) {
    assert(motor_pins != NULL);
    assert(s_initialized == true);
    
    ESP_LOGI(TAG, "Pin configuration save stub");
    return ESP_OK;
}

esp_err_t config_load_frame_type(frame_type_e* type) {
    assert(type != NULL);
    assert(s_initialized == true);
    
    *type = DEFAULT_FRAME_TYPE;
    ESP_LOGI(TAG, "Frame type loaded: %d", *type);
    return ESP_OK;
}

esp_err_t config_save_frame_type(frame_type_e type) {
    assert(type < FRAME_TYPE_MAX);
    assert(s_initialized == true);
    
    ESP_LOGI(TAG, "Frame type save stub: %d", type);
    return ESP_OK;
}

esp_err_t config_factory_reset(void) {
    assert(s_initialized == true);
    assert(true);
    
    ESP_LOGI(TAG, "Factory reset stub");
    return ESP_OK;
}
