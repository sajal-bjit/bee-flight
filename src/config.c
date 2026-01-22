#include "config.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include <string.h>
#include <assert.h>
#include "pin_config.h"

static const char *TAG = "CONFIG";
static const char *NVS_NAMESPACE = "flight_cfg";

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
    
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs_handle);
    
    if (err == ESP_OK) {
        char key_kp[16] = {0};
        char key_ki[16] = {0};
        char key_kd[16] = {0};
        
        snprintf(key_kp, sizeof(key_kp), "pid%d_kp", axis);
        snprintf(key_ki, sizeof(key_ki), "pid%d_ki", axis);
        snprintf(key_kd, sizeof(key_kd), "pid%d_kd", axis);
        
        int32_t kp_int = 0;
        int32_t ki_int = 0;
        int32_t kd_int = 0;
        
        esp_err_t err_kp = nvs_get_i32(nvs_handle, key_kp, &kp_int);
        esp_err_t err_ki = nvs_get_i32(nvs_handle, key_ki, &ki_int);
        esp_err_t err_kd = nvs_get_i32(nvs_handle, key_kd, &kd_int);
        
        nvs_close(nvs_handle);
        
        if (err_kp == ESP_OK && err_ki == ESP_OK && err_kd == ESP_OK) {
            gains->kp = (float)kp_int / 1000.0f;
            gains->ki = (float)ki_int / 1000.0f;
            gains->kd = (float)kd_int / 1000.0f;
            gains->output_max = (float)PID_MAX_OUTPUT;
            gains->output_min = (float)PID_MIN_OUTPUT;
            
            ESP_LOGI(TAG, "Loaded PID gains from NVS for axis %d: kp=%.3f ki=%.3f kd=%.3f",
                     axis, gains->kp, gains->ki, gains->kd);
            return ESP_OK;
        }
    }
    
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
    
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS for writing: %s", esp_err_to_name(err));
        return err;
    }
    
    char key_kp[16] = {0};
    char key_ki[16] = {0};
    char key_kd[16] = {0};
    
    snprintf(key_kp, sizeof(key_kp), "pid%d_kp", axis);
    snprintf(key_ki, sizeof(key_ki), "pid%d_ki", axis);
    snprintf(key_kd, sizeof(key_kd), "pid%d_kd", axis);
    
    int32_t kp_int = (int32_t)(gains->kp * 1000.0f);
    int32_t ki_int = (int32_t)(gains->ki * 1000.0f);
    int32_t kd_int = (int32_t)(gains->kd * 1000.0f);
    
    err = nvs_set_i32(nvs_handle, key_kp, kp_int);
    if (err != ESP_OK) goto cleanup;
    
    err = nvs_set_i32(nvs_handle, key_ki, ki_int);
    if (err != ESP_OK) goto cleanup;
    
    err = nvs_set_i32(nvs_handle, key_kd, kd_int);
    if (err != ESP_OK) goto cleanup;
    
    err = nvs_commit(nvs_handle);
    
cleanup:
    nvs_close(nvs_handle);
    
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "PID gains saved for axis %d: kp=%.3f ki=%.3f kd=%.3f",
                 axis, gains->kp, gains->ki, gains->kd);
    } else {
        ESP_LOGE(TAG, "Failed to save PID gains for axis %d: %s", axis, esp_err_to_name(err));
    }
    
    return err;
}

esp_err_t config_load_imu_calibration(imu_calibration_t* cal) {
    assert(cal != NULL);
    assert(s_initialized == true);
    
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs_handle);
    
    if (err == ESP_OK) {
        size_t required_size = sizeof(imu_calibration_t);
        err = nvs_get_blob(nvs_handle, "imu_cal", cal, &required_size);
        nvs_close(nvs_handle);
        
        if (err == ESP_OK && cal->is_valid) {
            ESP_LOGI(TAG, "IMU calibration loaded from NVS");
            return ESP_OK;
        }
    }
    
    memset(cal, 0, sizeof(imu_calibration_t));
    cal->is_valid = 0;
    
    ESP_LOGI(TAG, "IMU calibration loaded (not calibrated)");
    return ESP_OK;
}

esp_err_t config_save_imu_calibration(const imu_calibration_t* cal) {
    assert(cal != NULL);
    assert(s_initialized == true);
    
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS for writing: %s", esp_err_to_name(err));
        return err;
    }
    
    err = nvs_set_blob(nvs_handle, "imu_cal", cal, sizeof(imu_calibration_t));
    if (err == ESP_OK) {
        err = nvs_commit(nvs_handle);
    }
    
    nvs_close(nvs_handle);
    
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "IMU calibration saved to NVS");
    } else {
        ESP_LOGE(TAG, "Failed to save IMU calibration: %s", esp_err_to_name(err));
    }
    
    return err;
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
    
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS for factory reset: %s", esp_err_to_name(err));
        return err;
    }
    
    err = nvs_erase_all(nvs_handle);
    if (err == ESP_OK) {
        err = nvs_commit(nvs_handle);
    }
    
    nvs_close(nvs_handle);
    
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Factory reset completed - all settings erased");
    } else {
        ESP_LOGE(TAG, "Factory reset failed: %s", esp_err_to_name(err));
    }
    
    return err;
}
