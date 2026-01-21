#ifndef IMU_DRIVER_H
#define IMU_DRIVER_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int16_t accel_x;
    int16_t accel_y;
    int16_t accel_z;
    int16_t gyro_x;
    int16_t gyro_y;
    int16_t gyro_z;
    int16_t mag_x;
    int16_t mag_y;
    int16_t mag_z;
    uint32_t timestamp_us;
} imu_raw_data_t;

typedef struct {
    int16_t accel_offset[3];
    int16_t gyro_offset[3];
    int16_t mag_offset[3];
    uint8_t is_valid;
} imu_calibration_t;

esp_err_t imu_init(uint8_t i2c_port, uint8_t sda_pin, uint8_t scl_pin);
esp_err_t imu_read_raw(imu_raw_data_t* data);
esp_err_t imu_apply_calibration(const imu_calibration_t* cal);
bool imu_is_healthy(void);

#ifdef __cplusplus
}
#endif

#endif // IMU_DRIVER_H
