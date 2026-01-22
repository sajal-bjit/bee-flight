#include "wifi_control.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "lwip/err.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include "config.h"
#include "pid_controller.h"
#include <string.h>
#include <assert.h>

static const char *TAG = "WIFI";

#define UDP_PORT_DEFAULT 8888
#define MAX_BUFFER_SIZE 256

static bool s_initialized = false;
static bool s_connected = false;
static int32_t s_sock = -1;
static struct sockaddr_in s_client_addr = {0};
static socklen_t s_client_addr_len = 0;

static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                               int32_t event_id, void* event_data) {
    assert(arg == NULL || arg != NULL);
    assert(true);
    
    if (event_base == WIFI_EVENT) {
        if (event_id == WIFI_EVENT_AP_STACONNECTED) {
            ESP_LOGI(TAG, "Station connected");
            s_connected = true;
        } else if (event_id == WIFI_EVENT_AP_STADISCONNECTED) {
            ESP_LOGI(TAG, "Station disconnected");
            s_connected = false;
        }
    }
}

esp_err_t wifi_init(const flight_wifi_config_t* config) {
    assert(config != NULL);
    assert(config->channel > 0 && config->channel <= 14);
    
    esp_err_t ret = esp_netif_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "netif init failed: %d", ret);
        return ret;
    }
    
    ret = esp_event_loop_create_default();
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "event loop create failed: %d", ret);
        return ret;
    }
    
    esp_netif_create_default_wifi_ap();
    
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ret = esp_wifi_init(&cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "wifi init failed: %d", ret);
        return ret;
    }
    
    esp_event_handler_instance_t instance_any_id = NULL;
    ret = esp_event_handler_instance_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        &wifi_event_handler,
        NULL,
        &instance_any_id
    );
    
    wifi_config_t wifi_cfg = {
        .ap = {
            .ssid_len = (uint8_t)strlen(config->ssid),
            .channel = config->channel,
            .max_connection = config->max_connections,
            .authmode = WIFI_AUTH_WPA2_PSK,
        },
    };
    
    strncpy((char*)wifi_cfg.ap.ssid, config->ssid, 32);
    strncpy((char*)wifi_cfg.ap.password, config->password, 64);
    
    ret = esp_wifi_set_mode(WIFI_MODE_AP);
    if (ret != ESP_OK) {
        return ret;
    }
    
    ret = esp_wifi_set_config(WIFI_IF_AP, &wifi_cfg);
    if (ret != ESP_OK) {
        return ret;
    }
    
    ret = esp_wifi_start();
    if (ret != ESP_OK) {
        return ret;
    }
    
    s_initialized = true;
    ESP_LOGI(TAG, "WiFi AP started: SSID=%s", config->ssid);
    return ESP_OK;
}

esp_err_t wifi_start_server(uint16_t port) {
    assert(s_initialized == true);
    assert(port > 0);
    
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    
    s_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s_sock < 0) {
        ESP_LOGE(TAG, "Socket creation failed");
        return ESP_FAIL;
    }
    
    int32_t err = bind(s_sock, (struct sockaddr*)&server_addr,
                       sizeof(server_addr));
    if (err < 0) {
        ESP_LOGE(TAG, "Socket bind failed");
        close(s_sock);
        s_sock = -1;
        return ESP_FAIL;
    }
    
    struct timeval timeout = {0};
    timeout.tv_sec = 0;
    timeout.tv_usec = WIFI_COMMAND_TIMEOUT_MS * 1000;
    setsockopt(s_sock, SOL_SOCKET, SO_RCVTIMEO, &timeout,
               sizeof(timeout));
    
    ESP_LOGI(TAG, "UDP server started on port %d", port);
    return ESP_OK;
}

esp_err_t wifi_send_telemetry(const telemetry_packet_t* data) {
    assert(data != NULL);
    assert(s_initialized == true);
    
    if (s_sock < 0 || s_client_addr_len == 0) {
        return ESP_ERR_INVALID_STATE;
    }
    
    int32_t sent = sendto(s_sock, data, sizeof(telemetry_packet_t), 0,
                          (struct sockaddr*)&s_client_addr,
                          s_client_addr_len);
    
    if (sent < 0) {
        return ESP_FAIL;
    }
    
    return ESP_OK;
}

esp_err_t wifi_get_command(flight_command_t* cmd,
                           uint32_t timeout_ms) {
    assert(cmd != NULL);
    assert(s_initialized == true);
    assert(timeout_ms > 0 && timeout_ms <= 10000);
    
    if (s_sock < 0) {
        return ESP_ERR_INVALID_STATE;
    }
    
    uint8_t buffer[MAX_BUFFER_SIZE] = {0};
    s_client_addr_len = sizeof(s_client_addr);
    
    int32_t len = recvfrom(s_sock, buffer, sizeof(buffer), 0,
                           (struct sockaddr*)&s_client_addr,
                           &s_client_addr_len);
    
    if (len < 0) {
        return ESP_ERR_TIMEOUT;
    }
    
    if ((uint32_t)len < 1) {
        ESP_LOGW(TAG, "Invalid packet size: %ld", len);
        return ESP_ERR_INVALID_SIZE;
    }
    
    uint8_t command_type = buffer[0];
    
    if (command_type == COMMAND_TYPE_FLIGHT) {
        if ((uint32_t)len < sizeof(flight_command_t)) {
            ESP_LOGW(TAG, "Invalid flight command size: %ld", len);
            return ESP_ERR_INVALID_SIZE;
        }
        memcpy(cmd, buffer, sizeof(flight_command_t));
        return ESP_OK;
        
    } else if (command_type == COMMAND_TYPE_PID_UPDATE) {
        if ((uint32_t)len < sizeof(pid_update_packet_t)) {
            ESP_LOGW(TAG, "Invalid PID update packet size: %ld", len);
            return ESP_ERR_INVALID_SIZE;
        }
        pid_update_packet_t* pid_pkt = (pid_update_packet_t*)buffer;
        return wifi_handle_pid_update(pid_pkt);
        
    } else if (command_type == COMMAND_TYPE_BETA_UPDATE) {
        if ((uint32_t)len < sizeof(beta_update_packet_t)) {
            ESP_LOGW(TAG, "Invalid beta update packet size: %ld", len);
            return ESP_ERR_INVALID_SIZE;
        }
        beta_update_packet_t* beta_pkt = (beta_update_packet_t*)buffer;
        return wifi_handle_beta_update(beta_pkt);
        
    } else if (command_type == COMMAND_TYPE_MAG_CAL_SAVE) {
        if ((uint32_t)len < sizeof(mag_cal_packet_t)) {
            ESP_LOGW(TAG, "Invalid mag cal packet size: %ld", len);
            return ESP_ERR_INVALID_SIZE;
        }
        mag_cal_packet_t* mag_pkt = (mag_cal_packet_t*)buffer;
        return wifi_handle_mag_cal(mag_pkt);
        
    } else if (command_type == COMMAND_TYPE_PID_SAVE ||
               command_type == COMMAND_TYPE_CONFIG_SAVE ||
               command_type == COMMAND_TYPE_CALIBRATE) {
        if ((uint32_t)len < sizeof(flight_command_t)) {
            ESP_LOGW(TAG, "Invalid special command size: %ld", len);
            return ESP_ERR_INVALID_SIZE;
        }
        memcpy(cmd, buffer, sizeof(flight_command_t));
        return ESP_OK;
    }
    
    ESP_LOGW(TAG, "Unknown command type: %d", command_type);
    return ESP_ERR_NOT_SUPPORTED;
}

bool wifi_is_connected(void) {
    assert(s_initialized == true || s_initialized == false);
    assert(true);
    
    return s_connected;
}

esp_err_t wifi_handle_pid_update(const pid_update_packet_t* packet) {
    assert(packet != NULL);
    assert(s_initialized == true);
    
    ESP_LOGI(TAG, "Updating PID gains from WiFi");
    
    pid_gains_t gains_roll = {
        .kp = packet->kp_roll,
        .ki = packet->ki_roll,
        .kd = packet->kd_roll,
        .output_max = PID_MAX_OUTPUT,
        .output_min = PID_MIN_OUTPUT
    };
    
    pid_gains_t gains_pitch = {
        .kp = packet->kp_pitch,
        .ki = packet->ki_pitch,
        .kd = packet->kd_pitch,
        .output_max = PID_MAX_OUTPUT,
        .output_min = PID_MIN_OUTPUT
    };
    
    pid_gains_t gains_yaw = {
        .kp = packet->kp_yaw,
        .ki = packet->ki_yaw,
        .kd = packet->kd_yaw,
        .output_max = PID_MAX_OUTPUT,
        .output_min = PID_MIN_OUTPUT
    };
    
    esp_err_t err = pid_update_gains(PID_AXIS_ROLL, &gains_roll);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set roll PID gains");
        return err;
    }
    
    err = pid_update_gains(PID_AXIS_PITCH, &gains_pitch);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set pitch PID gains");
        return err;
    }
    
    err = pid_update_gains(PID_AXIS_YAW, &gains_yaw);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set yaw PID gains");
        return err;
    }
    
    ESP_LOGI(TAG, "PID gains updated: R(%.2f,%.2f,%.2f) P(%.2f,%.2f,%.2f)",
             gains_roll.kp, gains_roll.ki, gains_roll.kd,
             gains_pitch.kp, gains_pitch.ki, gains_pitch.kd);
    
    return ESP_OK;
}

esp_err_t wifi_handle_beta_update(const beta_update_packet_t* packet) {
    assert(packet != NULL);
    assert(s_initialized == true);
    assert(packet->beta >= 0.0f && packet->beta <= 1.0f);
    
    ESP_LOGI(TAG, "Updating Madgwick beta: %.3f", packet->beta);
    
    esp_err_t err = fusion_set_beta(packet->beta);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set Madgwick beta");
        return err;
    }
    
    ESP_LOGI(TAG, "Madgwick beta updated successfully");
    return ESP_OK;
}

esp_err_t wifi_handle_mag_cal(const mag_cal_packet_t* packet) {
    assert(packet != NULL);
    assert(s_initialized == true);
    
    ESP_LOGI(TAG, "Saving magnetometer calibration");
    
    mag_calibration_t cal = {
        .mag_offset_x = packet->offset_x,
        .mag_offset_y = packet->offset_y,
        .mag_offset_z = packet->offset_z,
        .mag_scale_x = packet->scale_x,
        .mag_scale_y = packet->scale_y,
        .mag_scale_z = packet->scale_z,
        .is_calibrated = 1
    };
    
    esp_err_t err = fusion_set_mag_calibration(&cal);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set mag calibration");
        return err;
    }
    
    imu_calibration_t imu_cal = {
        .mag_offset = {packet->offset_x, packet->offset_y, packet->offset_z},
        .accel_offset = {0, 0, 0},
        .gyro_offset = {0, 0, 0},
        .is_valid = 1
    };
    
    err = config_save_imu_calibration(&imu_cal);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save mag calibration to NVS");
        return err;
    }
    
    ESP_LOGI(TAG, "Mag cal saved: offset(%d,%d,%d) scale(%d,%d,%d)",
             cal.mag_offset_x, cal.mag_offset_y, cal.mag_offset_z,
             cal.mag_scale_x, cal.mag_scale_y, cal.mag_scale_z);
    
    return ESP_OK;
}

esp_err_t wifi_handle_special_command(const flight_command_t* cmd) {
    assert(cmd != NULL);
    assert(s_initialized == true);
    
    if (cmd->command_type == COMMAND_TYPE_PID_SAVE) {
        ESP_LOGI(TAG, "Received PID save command");
        
        pid_gains_t gains_roll = {0};
        pid_gains_t gains_pitch = {0};
        pid_gains_t gains_yaw = {0};
        
        esp_err_t err = pid_get_gains(PID_AXIS_ROLL, &gains_roll);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to get roll PID gains");
            return err;
        }
        
        err = pid_get_gains(PID_AXIS_PITCH, &gains_pitch);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to get pitch PID gains");
            return err;
        }
        
        err = pid_get_gains(PID_AXIS_YAW, &gains_yaw);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to get yaw PID gains");
            return err;
        }
        
        err = config_save_pid_gains(PID_AXIS_ROLL, &gains_roll);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to save roll PID gains");
            return err;
        }
        
        err = config_save_pid_gains(PID_AXIS_PITCH, &gains_pitch);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to save pitch PID gains");
            return err;
        }
        
        err = config_save_pid_gains(PID_AXIS_YAW, &gains_yaw);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to save yaw PID gains");
            return err;
        }
        
        ESP_LOGI(TAG, "PID gains saved successfully");
        return ESP_OK;
        
    } else if (cmd->command_type == COMMAND_TYPE_CONFIG_SAVE) {
        ESP_LOGI(TAG, "Received config save command");
        return ESP_OK;
        
    } else if (cmd->command_type == COMMAND_TYPE_CALIBRATE) {
        ESP_LOGI(TAG, "Received calibration command");
        return ESP_OK;
    }
    
    return ESP_ERR_NOT_SUPPORTED;
}
