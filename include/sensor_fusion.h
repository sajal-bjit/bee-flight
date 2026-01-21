#ifndef SENSOR_FUSION_H
#define SENSOR_FUSION_H

#include <stdint.h>
#include "esp_err.h"
#include "imu_driver.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float roll_deg;
    float pitch_deg;
    float yaw_deg;
    float roll_rate_dps;
    float pitch_rate_dps;
    float yaw_rate_dps;
    uint32_t timestamp_us;
} orientation_t;

typedef enum {
    FUSION_COMPLEMENTARY = 0,
    FUSION_KALMAN = 1
} fusion_type_e;

typedef struct {
    fusion_type_e type;
    float alpha;
    uint8_t is_initialized;
} fusion_config_t;

esp_err_t fusion_init(fusion_config_t* config);
esp_err_t fusion_update(const imu_raw_data_t* raw, orientation_t* output);
void fusion_reset(void);

#ifdef __cplusplus
}
#endif

#endif // SENSOR_FUSION_H
