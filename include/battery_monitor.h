#ifndef BATTERY_MONITOR_H
#define BATTERY_MONITOR_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BATTERY_VOLTAGE_MIN_MV 3000
#define BATTERY_VOLTAGE_MAX_MV 4200
#define BATTERY_ADC_CHANNEL 0
#define BATTERY_ADC_ATTEN ADC_ATTEN_DB_12
#define BATTERY_VOLTAGE_DIVIDER_RATIO 2.0f

typedef struct {
    uint8_t adc_channel;
    uint16_t voltage_min_mv;
    uint16_t voltage_max_mv;
    float voltage_divider_ratio;
} battery_config_t;

esp_err_t battery_init(const battery_config_t* config);
uint16_t battery_read_voltage_mv(void);
uint8_t battery_get_percentage(void);
bool battery_is_low(void);

#ifdef __cplusplus
}
#endif

#endif // BATTERY_MONITOR_H
