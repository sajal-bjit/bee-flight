#ifndef WIFI_CONTROL_H
#define WIFI_CONTROL_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "sensor_fusion.h"
#include "motor_control.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WIFI_COMMAND_TIMEOUT_MS 100
#define WIFI_TELEMETRY_RATE_HZ 10

typedef struct {
    char ssid[32];
    char password[64];
    uint8_t channel;
    uint8_t max_connections;
} flight_wifi_config_t;

typedef enum {
    COMMAND_TYPE_FLIGHT = 0,
    COMMAND_TYPE_PID_SAVE = 1,
    COMMAND_TYPE_CONFIG_SAVE = 2,
    COMMAND_TYPE_CALIBRATE = 3
} command_type_e;

typedef struct {
    int16_t throttle;
    int16_t roll;
    int16_t pitch;
    int16_t yaw;
    uint8_t arm_disarm;
    uint8_t command_type;
    uint16_t reserved;
    uint32_t timestamp_ms;
} flight_command_t;

typedef struct {
    orientation_t orientation;
    motor_speeds_t motor_speeds;
    uint8_t battery_percent;
    uint8_t armed_status;
    uint32_t uptime_ms;
} telemetry_packet_t;

esp_err_t wifi_init(const flight_wifi_config_t* config);
esp_err_t wifi_start_server(uint16_t port);
esp_err_t wifi_send_telemetry(const telemetry_packet_t* data);
esp_err_t wifi_get_command(flight_command_t* cmd, uint32_t timeout_ms);
esp_err_t wifi_handle_special_command(const flight_command_t* cmd);
bool wifi_is_connected(void);

#ifdef __cplusplus
}
#endif

#endif // WIFI_CONTROL_H
