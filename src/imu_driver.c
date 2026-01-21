#include "imu_driver.h"
#include "esp_log.h"
#include "driver/i2c_master.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <assert.h>

static const char *TAG = "IMU";

#define MPU9250_ADDR            0x68
#define MPU9250_WHO_AM_I        0x75
#define MPU9250_WHO_AM_I_VALUE  0x71
#define MPU9250_PWR_MGMT_1      0x6B
#define MPU9250_PWR_MGMT_2      0x6C
#define MPU9250_ACCEL_XOUT_H    0x3B
#define MPU9250_GYRO_XOUT_H     0x43
#define MPU9250_CONFIG          0x1A
#define MPU9250_GYRO_CONFIG     0x1B
#define MPU9250_ACCEL_CONFIG    0x1C
#define MPU9250_ACCEL_CONFIG2   0x1D
#define MPU9250_SMPLRT_DIV      0x19
#define MPU9250_INT_PIN_CFG     0x37
#define MPU9250_INT_ENABLE      0x38
#define MPU9250_USER_CTRL       0x6A

#define AK8963_ADDR             0x0C
#define AK8963_WHO_AM_I         0x00
#define AK8963_WHO_AM_I_VALUE   0x48
#define AK8963_CNTL1            0x0A
#define AK8963_CNTL2            0x0B
#define AK8963_ASAX             0x10
#define AK8963_ST1              0x02
#define AK8963_HXL              0x03

#define I2C_MASTER_TIMEOUT_MS   100
#define I2C_MASTER_FREQ_HZ      400000

static bool s_imu_initialized = false;
static imu_calibration_t s_calibration = {0};
static i2c_master_bus_handle_t s_bus_handle = NULL;
static i2c_master_dev_handle_t s_dev_handle = NULL;
static i2c_master_dev_handle_t s_mag_handle = NULL;
static uint32_t s_last_read_us = 0;
static float s_mag_asa[3] = {1.0f, 1.0f, 1.0f};

static esp_err_t s_write_reg(uint8_t reg, uint8_t value);
static esp_err_t s_read_reg(uint8_t reg, uint8_t* value);
static esp_err_t s_read_regs(uint8_t reg, uint8_t* buf, uint32_t len);
static esp_err_t s_mag_write_reg(uint8_t reg, uint8_t value);
static esp_err_t s_mag_read_reg(uint8_t reg, uint8_t* value);
static esp_err_t s_mag_read_regs(uint8_t reg, uint8_t* buf, uint32_t len);
static esp_err_t s_init_magnetometer(void);

static esp_err_t s_write_reg(uint8_t reg, uint8_t value) {
    assert(s_dev_handle != NULL);
    assert(reg <= 0x7F);
    
    uint8_t write_buf[2] = {reg, value};
    esp_err_t err = i2c_master_transmit(s_dev_handle, write_buf, 2, 
                                        I2C_MASTER_TIMEOUT_MS);
    return err;
}

static esp_err_t s_read_reg(uint8_t reg, uint8_t* value) {
    assert(s_dev_handle != NULL);
    assert(value != NULL);
    
    esp_err_t err = i2c_master_transmit_receive(s_dev_handle, &reg, 1,
                                                value, 1, 
                                                I2C_MASTER_TIMEOUT_MS);
    return err;
}

static esp_err_t s_read_regs(uint8_t reg, uint8_t* buf, uint32_t len) {
    assert(s_dev_handle != NULL);
    assert(buf != NULL);
    assert(len > 0);
    assert(len <= 128);
    
    esp_err_t err = i2c_master_transmit_receive(s_dev_handle, &reg, 1,
                                                buf, len,
                                                I2C_MASTER_TIMEOUT_MS);
    return err;
}

static esp_err_t s_mag_write_reg(uint8_t reg, uint8_t value) {
    assert(s_mag_handle != NULL);
    assert(reg <= 0x7F);
    
    uint8_t write_buf[2] = {reg, value};
    esp_err_t err = i2c_master_transmit(s_mag_handle, write_buf, 2,
                                        I2C_MASTER_TIMEOUT_MS);
    return err;
}

static esp_err_t s_mag_read_reg(uint8_t reg, uint8_t* value) {
    assert(s_mag_handle != NULL);
    assert(value != NULL);
    
    esp_err_t err = i2c_master_transmit_receive(s_mag_handle, &reg, 1,
                                                value, 1,
                                                I2C_MASTER_TIMEOUT_MS);
    return err;
}

static esp_err_t s_mag_read_regs(uint8_t reg, uint8_t* buf, uint32_t len) {
    assert(s_mag_handle != NULL);
    assert(buf != NULL);
    assert(len > 0);
    assert(len <= 128);
    
    esp_err_t err = i2c_master_transmit_receive(s_mag_handle, &reg, 1,
                                                buf, len,
                                                I2C_MASTER_TIMEOUT_MS);
    return err;
}

static esp_err_t s_init_magnetometer(void) {
    assert(s_bus_handle != NULL);
    
    i2c_device_config_t mag_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = AK8963_ADDR,
        .scl_speed_hz = I2C_MASTER_FREQ_HZ,
    };
    
    esp_err_t err = i2c_master_bus_add_device(s_bus_handle, &mag_config,
                                              &s_mag_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Magnetometer device add failed");
        return err;
    }
    
    uint8_t mag_id = 0;
    err = s_mag_read_reg(AK8963_WHO_AM_I, &mag_id);
    if (err != ESP_OK || mag_id != AK8963_WHO_AM_I_VALUE) {
        ESP_LOGW(TAG, "AK8963 not found (WHO_AM_I=0x%02X)", mag_id);
        return ESP_ERR_NOT_FOUND;
    }
    
    ESP_LOGI(TAG, "AK8963 magnetometer detected (0x%02X)", mag_id);
    
    err = s_mag_write_reg(AK8963_CNTL1, 0x00);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(10));
    
    err = s_mag_write_reg(AK8963_CNTL1, 0x0F);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(10));
    
    uint8_t asa_data[3] = {0};
    err = s_mag_read_regs(AK8963_ASAX, asa_data, 3);
    if (err == ESP_OK) {
        s_mag_asa[0] = ((float)asa_data[0] - 128.0f) / 256.0f + 1.0f;
        s_mag_asa[1] = ((float)asa_data[1] - 128.0f) / 256.0f + 1.0f;
        s_mag_asa[2] = ((float)asa_data[2] - 128.0f) / 256.0f + 1.0f;
        ESP_LOGI(TAG, "Mag ASA: %.3f, %.3f, %.3f", 
                 s_mag_asa[0], s_mag_asa[1], s_mag_asa[2]);
    }
    
    err = s_mag_write_reg(AK8963_CNTL1, 0x00);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(10));
    
    err = s_mag_write_reg(AK8963_CNTL1, 0x16);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(10));
    
    return ESP_OK;
}


esp_err_t imu_init(uint8_t i2c_port, uint8_t sda_pin, uint8_t scl_pin) {
    assert(i2c_port < 2);
    assert(sda_pin < 32);
    assert(scl_pin < 32);
    
    ESP_LOGI(TAG, "Initializing MPU9250 on I2C%d (SDA:%d SCL:%d)", 
             i2c_port, sda_pin, scl_pin);
    
    i2c_master_bus_config_t bus_config = {
        .i2c_port = i2c_port,
        .sda_io_num = sda_pin,
        .scl_io_num = scl_pin,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    
    esp_err_t err = i2c_new_master_bus(&bus_config, &s_bus_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C bus init failed: %s", esp_err_to_name(err));
        return err;
    }
    
    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = MPU9250_ADDR,
        .scl_speed_hz = I2C_MASTER_FREQ_HZ,
    };
    
    err = i2c_master_bus_add_device(s_bus_handle, &dev_config, 
                                    &s_dev_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C device add failed: %s", esp_err_to_name(err));
        i2c_del_master_bus(s_bus_handle);
        return err;
    }
    
    uint8_t who_am_i = 0;
    err = s_read_reg(MPU9250_WHO_AM_I, &who_am_i);
    if (err != ESP_OK || who_am_i != MPU9250_WHO_AM_I_VALUE) {
        ESP_LOGE(TAG, "MPU9250 not found (WHO_AM_I=0x%02X)", who_am_i);
        return ESP_ERR_NOT_FOUND;
    }
    
    ESP_LOGI(TAG, "MPU9250 detected (WHO_AM_I=0x%02X)", who_am_i);
    
    err = s_write_reg(MPU9250_PWR_MGMT_1, 0x80);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(100));
    
    err = s_write_reg(MPU9250_PWR_MGMT_1, 0x01);
    if (err != ESP_OK) return err;
    
    err = s_write_reg(MPU9250_PWR_MGMT_2, 0x00);
    if (err != ESP_OK) return err;
    
    err = s_write_reg(MPU9250_CONFIG, 0x03);
    if (err != ESP_OK) return err;
    
    err = s_write_reg(MPU9250_SMPLRT_DIV, 0x00);
    if (err != ESP_OK) return err;
    
    err = s_write_reg(MPU9250_GYRO_CONFIG, 0x18);
    if (err != ESP_OK) return err;
    
    err = s_write_reg(MPU9250_ACCEL_CONFIG, 0x10);
    if (err != ESP_OK) return err;
    
    err = s_write_reg(MPU9250_ACCEL_CONFIG2, 0x03);
    if (err != ESP_OK) return err;
    
    err = s_write_reg(MPU9250_USER_CTRL, 0x00);
    if (err != ESP_OK) return err;
    
    err = s_write_reg(MPU9250_INT_PIN_CFG, 0x02);
    if (err != ESP_OK) return err;
    
    vTaskDelay(pdMS_TO_TICKS(10));
    
    esp_err_t mag_err = s_init_magnetometer();
    if (mag_err != ESP_OK) {
        ESP_LOGW(TAG, "Magnetometer init failed, continuing without mag");
    }
    
    s_imu_initialized = true;
    ESP_LOGI(TAG, "MPU9250 initialized successfully");
    
    return ESP_OK;
}

esp_err_t imu_read_raw(imu_raw_data_t* data) {
    assert(data != NULL);
    assert(s_imu_initialized == true);
    
    uint8_t buf[14] = {0};
    esp_err_t err = s_read_regs(MPU9250_ACCEL_XOUT_H, buf, 14);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read accel/gyro data");
        return err;
    }
    
    data->accel_x = (int16_t)((buf[0] << 8) | buf[1]);
    data->accel_y = (int16_t)((buf[2] << 8) | buf[3]);
    data->accel_z = (int16_t)((buf[4] << 8) | buf[5]);
    
    data->gyro_x = (int16_t)((buf[8] << 8) | buf[9]);
    data->gyro_y = (int16_t)((buf[10] << 8) | buf[11]);
    data->gyro_z = (int16_t)((buf[12] << 8) | buf[13]);
    
    if (s_calibration.is_valid) {
        data->accel_x -= s_calibration.accel_offset[0];
        data->accel_y -= s_calibration.accel_offset[1];
        data->accel_z -= s_calibration.accel_offset[2];
        data->gyro_x -= s_calibration.gyro_offset[0];
        data->gyro_y -= s_calibration.gyro_offset[1];
        data->gyro_z -= s_calibration.gyro_offset[2];
    }
    
    data->mag_x = 0;
    data->mag_y = 0;
    data->mag_z = 0;
    
    if (s_mag_handle != NULL) {
        uint8_t mag_st1 = 0;
        esp_err_t mag_err = s_mag_read_reg(AK8963_ST1, &mag_st1);
        
        if (mag_err == ESP_OK && (mag_st1 & 0x01)) {
            uint8_t mag_buf[7] = {0};
            mag_err = s_mag_read_regs(AK8963_HXL, mag_buf, 7);
            
            if (mag_err == ESP_OK && !(mag_buf[6] & 0x08)) {
                int16_t mx = (int16_t)((mag_buf[1] << 8) | mag_buf[0]);
                int16_t my = (int16_t)((mag_buf[3] << 8) | mag_buf[2]);
                int16_t mz = (int16_t)((mag_buf[5] << 8) | mag_buf[4]);
                
                data->mag_x = (int16_t)(mx * s_mag_asa[0]);
                data->mag_y = (int16_t)(my * s_mag_asa[1]);
                data->mag_z = (int16_t)(mz * s_mag_asa[2]);
                
                if (s_calibration.is_valid) {
                    data->mag_x -= s_calibration.mag_offset[0];
                    data->mag_y -= s_calibration.mag_offset[1];
                    data->mag_z -= s_calibration.mag_offset[2];
                }
            }
        }
    }
    
    data->timestamp_us = (uint32_t)esp_timer_get_time();
    s_last_read_us = data->timestamp_us;
    
    return ESP_OK;
}

esp_err_t imu_apply_calibration(const imu_calibration_t* cal) {
    assert(cal != NULL);
    assert(s_imu_initialized == true);
    
    memcpy(&s_calibration, cal, sizeof(imu_calibration_t));
    ESP_LOGI(TAG, "Calibration applied (valid=%d)", cal->is_valid);
    
    return ESP_OK;
}

bool imu_is_healthy(void) {
    assert(s_imu_initialized == true || s_imu_initialized == false);
    
    if (!s_imu_initialized) {
        return false;
    }
    
    uint32_t now_us = (uint32_t)esp_timer_get_time();
    uint32_t elapsed_ms = (now_us - s_last_read_us) / 1000;
    
    if (s_last_read_us > 0 && elapsed_ms > 50) {
        return false;
    }
    
    return true;
}
