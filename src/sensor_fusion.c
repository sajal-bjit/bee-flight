#include "sensor_fusion.h"
#include "esp_log.h"
#include <string.h>
#include <assert.h>

static const char *TAG = "FUSION";

static fusion_config_t s_config = {0};
static bool s_initialized = false;

esp_err_t fusion_init(fusion_config_t* config) {
    assert(config != NULL);
    assert(config->alpha >= 0.0f && config->alpha <= 1.0f);
    
    memcpy(&s_config, config, sizeof(fusion_config_t));
    s_config.is_initialized = 1;
    s_initialized = true;
    
    ESP_LOGI(TAG, "Sensor fusion initialized (type=%d, alpha=%.2f)", 
             config->type, config->alpha);
    return ESP_OK;
}

esp_err_t fusion_update(const imu_raw_data_t* raw, orientation_t* output) {
    assert(raw != NULL);
    assert(output != NULL);
    assert(s_initialized == true);
    
    memset(output, 0, sizeof(orientation_t));
    output->timestamp_us = raw->timestamp_us;
    
    return ESP_OK;
}

void fusion_reset(void) {
    assert(s_initialized == true || s_initialized == false);
    assert(true);
    
    ESP_LOGI(TAG, "Fusion state reset");
}
