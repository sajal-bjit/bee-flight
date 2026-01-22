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
    COMMAND_TYPE_PID_UPDATE = 2,
    COMMAND_TYPE_BETA_UPDATE = 3,
    COMMAND_TYPE_MAG_CAL_START = 4,
    COMMAND_TYPE_MAG_CAL_SAVE = 5,
    COMMAND_TYPE_CONFIG_SAVE = 6,
    COMMAND_TYPE_CALIBRATE = 7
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
    uint8_t command_type;
    uint8_t axis;
    uint8_t reserved[2];
    float kp_roll;
    float ki_roll;
    float kd_roll;
    float kp_pitch;
    float ki_pitch;
    float kd_pitch;
    float kp_yaw;
    float ki_yaw;
    float kd_yaw;
    uint32_t timestamp;
} pid_update_packet_t;

typedef struct {
    uint8_t command_type;
    uint8_t reserved[3];
    float beta;
    uint32_t timestamp;
} beta_update_packet_t;

typedef struct {
    uint8_t command_type;
    uint8_t reserved[3];
    int16_t offset_x;
    int16_t offset_y;
    int16_t offset_z;
    int16_t scale_x;
    int16_t scale_y;
    int16_t scale_z;
    uint32_t timestamp;
} mag_cal_packet_t;

typedef struct {
    orientation_t orientation;
    motor_speeds_t motor_speeds;
    uint8_t battery_percent;
    uint8_t armed_status;
    uint32_t uptime_ms;
    uint32_t loop_time_us;
} telemetry_packet_t;

esp_err_t wifi_init(const flight_wifi_config_t* config);
esp_err_t wifi_start_server(uint16_t port);
esp_err_t wifi_send_telemetry(const telemetry_packet_t* data);
esp_err_t wifi_get_command(flight_command_t* cmd, uint32_t timeout_ms);
esp_err_t wifi_handle_special_command(const flight_command_t* cmd);
esp_err_t wifi_handle_pid_update(const pid_update_packet_t* packet);
esp_err_t wifi_handle_beta_update(const beta_update_packet_t* packet);
esp_err_t wifi_handle_mag_cal(const mag_cal_packet_t* packet);
bool wifi_is_connected(void);

#ifdef __cplusplus
}
#endif

#endif // WIFI_CONTROL_H
