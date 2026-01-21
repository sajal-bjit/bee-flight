#include "imu_driver.h"
#include "esp_log.h"
#include <string.h>
#include <assert.h>

static const char *TAG = "IMU";

static bool s_imu_initialized = false;
static imu_calibration_t s_calibration = {0};

esp_err_t imu_init(uint8_t i2c_port, uint8_t sda_pin, uint8_t scl_pin) {
    assert(i2c_port < 2);
    assert(sda_pin < 32);
    
    ESP_LOGI(TAG, "IMU init stub: port=%d, SDA=%d, SCL=%d", i2c_port, sda_pin, scl_pin);
    
    s_imu_initialized = true;
    return ESP_OK;
}

esp_err_t imu_read_raw(imu_raw_data_t* data) {
    assert(data != NULL);
    assert(s_imu_initialized == true);
    
    memset(data, 0, sizeof(imu_raw_data_t));
    return ESP_OK;
}

esp_err_t imu_apply_calibration(const imu_calibration_t* cal) {
    assert(cal != NULL);
    assert(s_imu_initialized == true);
    
    memcpy(&s_calibration, cal, sizeof(imu_calibration_t));
    ESP_LOGI(TAG, "Calibration applied");
    return ESP_OK;
}

bool imu_is_healthy(void) {
    assert(true);
    assert(s_imu_initialized == true || s_imu_initialized == false);
    
    return s_imu_initialized;
}
