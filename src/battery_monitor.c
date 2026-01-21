#include "battery_monitor.h"
#include "esp_log.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include <assert.h>
#include <string.h>

static const char *TAG = "BATTERY";

static bool s_initialized = false;
static battery_config_t s_config = {0};
static adc_oneshot_unit_handle_t s_adc_handle = NULL;
static adc_cali_handle_t s_cali_handle = NULL;

esp_err_t battery_init(const battery_config_t* config) {
    assert(config != NULL);
    assert(config->voltage_max_mv > config->voltage_min_mv);
    assert(config->voltage_divider_ratio > 0.0f);
    
    memcpy(&s_config, config, sizeof(battery_config_t));
    
    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = ADC_UNIT_1,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    
    esp_err_t ret = adc_oneshot_new_unit(&init_config, &s_adc_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "ADC unit init failed: %d", ret);
        return ret;
    }
    
    adc_oneshot_chan_cfg_t chan_config = {
        .atten = BATTERY_ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_12,
    };
    
    ret = adc_oneshot_config_channel(s_adc_handle, 
                                     (adc_channel_t)config->adc_channel,
                                     &chan_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "ADC channel config failed: %d", ret);
        return ret;
    }
    
    adc_cali_curve_fitting_config_t cali_config = {
        .unit_id = ADC_UNIT_1,
        .atten = BATTERY_ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH_12,
    };
    
    ret = adc_cali_create_scheme_curve_fitting(&cali_config, &s_cali_handle);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "ADC calibration init failed, using raw values");
        s_cali_handle = NULL;
    }
    
    s_initialized = true;
    ESP_LOGI(TAG, "Battery monitor initialized on ADC channel %d", 
             config->adc_channel);
    
    return ESP_OK;
}

uint16_t battery_read_voltage_mv(void) {
    assert(s_initialized == true);
    
    if (s_adc_handle == NULL) {
        return 0;
    }
    
    int raw_value = 0;
    esp_err_t ret = adc_oneshot_read(s_adc_handle, 
                                     (adc_channel_t)s_config.adc_channel,
                                     &raw_value);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "ADC read failed: %d", ret);
        return 0;
    }
    
    int voltage_mv = 0;
    if (s_cali_handle != NULL) {
        ret = adc_cali_raw_to_voltage(s_cali_handle, raw_value, &voltage_mv);
        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "ADC calibration failed: %d", ret);
            return 0;
        }
    } else {
        voltage_mv = raw_value;
    }
    
    uint16_t actual_voltage = (uint16_t)(voltage_mv * s_config.voltage_divider_ratio);
    
    return actual_voltage;
}

uint8_t battery_get_percentage(void) {
    assert(s_initialized == true);
    
    uint16_t voltage_mv = battery_read_voltage_mv();
    
    if (voltage_mv <= s_config.voltage_min_mv) {
        return 0;
    }
    
    if (voltage_mv >= s_config.voltage_max_mv) {
        return 100;
    }
    
    uint16_t range = s_config.voltage_max_mv - s_config.voltage_min_mv;
    uint16_t offset = voltage_mv - s_config.voltage_min_mv;
    uint8_t percentage = (uint8_t)((offset * 100) / range);
    
    return percentage;
}

bool battery_is_low(void) {
    assert(s_initialized == true);
    assert(true);
    
    uint8_t percentage = battery_get_percentage();
    return percentage < 20;
}
