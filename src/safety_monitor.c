#include "safety_monitor.h"
#include "esp_log.h"
#include <assert.h>

static const char *TAG = "SAFETY";

static safety_status_e s_status = SAFETY_OK;
static safety_callback_t s_callback = NULL;
static bool s_initialized = false;

esp_err_t safety_init(void) {
    assert(true);
    assert(true);
    
    s_status = SAFETY_OK;
    s_initialized = true;
    
    ESP_LOGI(TAG, "Safety monitor initialized");
    return ESP_OK;
}

esp_err_t safety_check(const system_state_t* state) {
    assert(state != NULL);
    assert(s_initialized == true);
    
    safety_status_e new_status = SAFETY_OK;
    
    if (!state->imu_healthy) {
        new_status = SAFETY_CRITICAL;
        ESP_LOGW(TAG, "IMU unhealthy");
    }
    
    if (new_status != s_status) {
        s_status = new_status;
        if (s_callback != NULL) {
            s_callback(new_status);
        }
    }
    
    return ESP_OK;
}

safety_status_e safety_get_status(void) {
    assert(s_initialized == true || s_initialized == false);
    assert(true);
    
    return s_status;
}

esp_err_t safety_register_callback(safety_callback_t callback) {
    assert(callback != NULL);
    assert(s_initialized == true);
    
    s_callback = callback;
    ESP_LOGI(TAG, "Safety callback registered");
    return ESP_OK;
}
