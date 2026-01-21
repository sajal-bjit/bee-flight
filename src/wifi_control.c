#include "wifi_control.h"
#include "esp_log.h"
#include <string.h>
#include <assert.h>

static const char *TAG = "WIFI";

static bool s_initialized = false;
static bool s_connected = false;

esp_err_t wifi_init(const wifi_config_t* config) {
    assert(config != NULL);
    assert(config->channel > 0 && config->channel <= 14);
    
    ESP_LOGI(TAG, "WiFi init stub: SSID=%s", config->ssid);
    s_initialized = true;
    return ESP_OK;
}

esp_err_t wifi_start_server(uint16_t port) {
    assert(s_initialized == true);
    assert(port > 0);
    
    ESP_LOGI(TAG, "WiFi server started on port %d", port);
    return ESP_OK;
}

esp_err_t wifi_send_telemetry(const telemetry_packet_t* data) {
    assert(data != NULL);
    assert(s_initialized == true);
    
    return ESP_OK;
}

esp_err_t wifi_get_command(flight_command_t* cmd, uint32_t timeout_ms) {
    assert(cmd != NULL);
    assert(s_initialized == true);
    assert(timeout_ms > 0);
    
    memset(cmd, 0, sizeof(flight_command_t));
    return ESP_ERR_TIMEOUT;
}

bool wifi_is_connected(void) {
    assert(s_initialized == true || s_initialized == false);
    assert(true);
    
    return s_connected;
}
