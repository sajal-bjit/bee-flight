#include "sensor_fusion.h"
#include "esp_log.h"
#include <string.h>
#include <assert.h>
#include <math.h>

static const char *TAG = "FUSION";

#define ACCEL_SCALE_8G  4096.0f
#define GYRO_SCALE_2000DPS  16.4f
#define DEG_TO_RAD  0.017453292f
#define RAD_TO_DEG  57.295779513f

static fusion_config_t s_config = {0};
static bool s_initialized = false;
static orientation_t s_orientation = {0};
static uint32_t s_last_update_us = 0;

static float s_normalize_angle(float angle_deg);

static float s_normalize_angle(float angle_deg) {
    assert(angle_deg >= -3600.0f);
    assert(angle_deg <= 3600.0f);
    
    while (angle_deg > 180.0f) {
        angle_deg -= 360.0f;
    }
    while (angle_deg < -180.0f) {
        angle_deg += 360.0f;
    }
    
    return angle_deg;
}

esp_err_t fusion_init(fusion_config_t* config) {
    assert(config != NULL);
    assert(config->alpha >= 0.0f && config->alpha <= 1.0f);
    
    memcpy(&s_config, config, sizeof(fusion_config_t));
    s_config.is_initialized = 1;
    s_initialized = true;
    
    memset(&s_orientation, 0, sizeof(orientation_t));
    s_last_update_us = 0;
    
    ESP_LOGI(TAG, "Sensor fusion initialized (type=%d, alpha=%.3f)", 
             config->type, config->alpha);
    
    return ESP_OK;
}

esp_err_t fusion_update(const imu_raw_data_t* raw, orientation_t* output) {
    assert(raw != NULL);
    assert(output != NULL);
    assert(s_initialized == true);
    
    float accel_x_g = (float)raw->accel_x / ACCEL_SCALE_8G;
    float accel_y_g = (float)raw->accel_y / ACCEL_SCALE_8G;
    float accel_z_g = (float)raw->accel_z / ACCEL_SCALE_8G;
    
    float gyro_x_dps = (float)raw->gyro_x / GYRO_SCALE_2000DPS;
    float gyro_y_dps = (float)raw->gyro_y / GYRO_SCALE_2000DPS;
    float gyro_z_dps = (float)raw->gyro_z / GYRO_SCALE_2000DPS;
    
    float dt_s = 0.002f;
    if (s_last_update_us > 0) {
        uint32_t delta_us = raw->timestamp_us - s_last_update_us;
        dt_s = (float)delta_us / 1000000.0f;
        if (dt_s > 0.1f) dt_s = 0.002f;
    }
    s_last_update_us = raw->timestamp_us;
    
    float accel_mag = sqrtf(accel_x_g * accel_x_g + 
                           accel_y_g * accel_y_g + 
                           accel_z_g * accel_z_g);
    
    float accel_roll_deg = 0.0f;
    float accel_pitch_deg = 0.0f;
    
    if (accel_mag > 0.1f) {
        accel_roll_deg = atan2f(accel_y_g, accel_z_g) * RAD_TO_DEG;
        accel_pitch_deg = atan2f(-accel_x_g, 
                                sqrtf(accel_y_g * accel_y_g + 
                                     accel_z_g * accel_z_g)) * RAD_TO_DEG;
    }
    
    float gyro_roll_deg = s_orientation.roll_deg + gyro_x_dps * dt_s;
    float gyro_pitch_deg = s_orientation.pitch_deg + gyro_y_dps * dt_s;
    float gyro_yaw_deg = s_orientation.yaw_deg + gyro_z_dps * dt_s;
    
    float alpha = s_config.alpha;
    s_orientation.roll_deg = alpha * gyro_roll_deg + 
                            (1.0f - alpha) * accel_roll_deg;
    s_orientation.pitch_deg = alpha * gyro_pitch_deg + 
                             (1.0f - alpha) * accel_pitch_deg;
    s_orientation.yaw_deg = gyro_yaw_deg;
    
    s_orientation.roll_deg = s_normalize_angle(s_orientation.roll_deg);
    s_orientation.pitch_deg = s_normalize_angle(s_orientation.pitch_deg);
    s_orientation.yaw_deg = s_normalize_angle(s_orientation.yaw_deg);
    
    s_orientation.roll_rate_dps = gyro_x_dps;
    s_orientation.pitch_rate_dps = gyro_y_dps;
    s_orientation.yaw_rate_dps = gyro_z_dps;
    s_orientation.timestamp_us = raw->timestamp_us;
    
    memcpy(output, &s_orientation, sizeof(orientation_t));
    
    return ESP_OK;
}

void fusion_reset(void) {
    assert(s_initialized == true || s_initialized == false);
    
    memset(&s_orientation, 0, sizeof(orientation_t));
    s_last_update_us = 0;
    
    ESP_LOGI(TAG, "Fusion state reset");
}

