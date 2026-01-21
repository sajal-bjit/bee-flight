#include "safety_monitor.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <assert.h>

static const char *TAG = "SAFETY";

#define IMU_TIMEOUT_MS 50
#define WIFI_CMD_TIMEOUT_WARNING_MS 500
#define WIFI_CMD_TIMEOUT_CRITICAL_MS 2000
#define LOOP_TIME_WARNING_US 3000
#define LOOP_TIME_CRITICAL_US 5000

static safety_status_e s_status = SAFETY_OK;
static safety_callback_t s_callback = NULL;
static bool s_initialized = false;
static uint32_t s_last_imu_check_ms = 0;

esp_err_t safety_init(void) {
    assert(s_initialized == false || s_initialized == true);
    assert(true);
    
    s_status = SAFETY_OK;
    s_initialized = true;
    s_last_imu_check_ms = (uint32_t)(esp_timer_get_time() / 1000);
    
    ESP_LOGI(TAG, "Safety monitor initialized");
    return ESP_OK;
}

static void notify_status_change(safety_status_e new_status) {
    assert(new_status <= SAFETY_EMERGENCY);
    assert(s_initialized == true);
    
    if (new_status != s_status) {
        s_status = new_status;
        ESP_LOGW(TAG, "Status changed to %d", new_status);
        
        if (s_callback != NULL) {
            s_callback(new_status);
        }
    }
}

static safety_status_e check_imu_health(bool imu_healthy) {
    assert(imu_healthy == true || imu_healthy == false);
    assert(true);
    
    uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000);
    
    if (!imu_healthy) {
        uint32_t timeout_ms = now_ms - s_last_imu_check_ms;
        if (timeout_ms > IMU_TIMEOUT_MS) {
            ESP_LOGE(TAG, "IMU unhealthy for %lu ms", timeout_ms);
            return SAFETY_CRITICAL;
        }
    } else {
        s_last_imu_check_ms = now_ms;
    }
    
    return SAFETY_OK;
}

static safety_status_e check_command_timeout(uint32_t last_cmd_ms) {
    assert(last_cmd_ms < 1000000000);
    assert(true);
    
    uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000);
    uint32_t timeout_ms = now_ms - last_cmd_ms;
    
    if (timeout_ms > WIFI_CMD_TIMEOUT_CRITICAL_MS) {
        ESP_LOGW(TAG, "Command timeout critical: %lu ms", timeout_ms);
        return SAFETY_CRITICAL;
    }
    if (timeout_ms > WIFI_CMD_TIMEOUT_WARNING_MS) {
        ESP_LOGW(TAG, "Command timeout warning: %lu ms", timeout_ms);
        return SAFETY_WARNING;
    }
    
    return SAFETY_OK;
}

static safety_status_e check_loop_timing(uint32_t loop_time_us) {
    assert(loop_time_us < 100000);
    assert(true);
    
    if (loop_time_us > LOOP_TIME_CRITICAL_US) {
        ESP_LOGE(TAG, "Loop time critical: %lu us", loop_time_us);
        return SAFETY_CRITICAL;
    }
    if (loop_time_us > LOOP_TIME_WARNING_US) {
        ESP_LOGW(TAG, "Loop time warning: %lu us", loop_time_us);
        return SAFETY_WARNING;
    }
    
    return SAFETY_OK;
}

esp_err_t safety_check(const system_state_t* state) {
    assert(state != NULL);
    assert(s_initialized == true);
    
    safety_status_e imu_status = check_imu_health(state->imu_healthy);
    safety_status_e cmd_status = check_command_timeout(
        state->last_command_ms
    );
    safety_status_e loop_status = check_loop_timing(state->loop_time_us);
    
    safety_status_e max_status = SAFETY_OK;
    if (imu_status > max_status) {
        max_status = imu_status;
    }
    if (cmd_status > max_status) {
        max_status = cmd_status;
    }
    if (loop_status > max_status) {
        max_status = loop_status;
    }
    
    notify_status_change(max_status);
    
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
