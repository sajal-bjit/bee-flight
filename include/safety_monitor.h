#ifndef SAFETY_MONITOR_H
#define SAFETY_MONITOR_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SAFETY_OK = 0,
    SAFETY_WARNING = 1,
    SAFETY_CRITICAL = 2,
    SAFETY_EMERGENCY = 3
} safety_status_e;

typedef struct {
    bool imu_healthy;
    bool wifi_connected;
    uint32_t last_command_ms;
    uint32_t loop_time_us;
    uint32_t cpu_usage_percent;
    uint8_t battery_voltage_mv;
} system_state_t;

typedef void (*safety_callback_t)(safety_status_e status);

esp_err_t safety_init(void);
esp_err_t safety_check(const system_state_t* state);
safety_status_e safety_get_status(void);
esp_err_t safety_register_callback(safety_callback_t callback);

#ifdef __cplusplus
}
#endif

#endif // SAFETY_MONITOR_H
