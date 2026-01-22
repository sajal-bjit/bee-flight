#include <stdio.h>
#include <assert.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"

#include "imu_driver.h"
#include "sensor_fusion.h"
#include "pid_controller.h"
#include "motor_control.h"
#include "frame_config.h"
#include "wifi_control.h"
#include "config.h"
#include "safety_monitor.h"
#include "pin_config.h"
#include "battery_monitor.h"

static const char *TAG = "MAIN";

#define IMU_QUEUE_DEPTH 2
#define COMMAND_QUEUE_DEPTH 1
#define MOTOR_QUEUE_DEPTH 1

static QueueHandle_t g_imu_queue = NULL;
static QueueHandle_t g_command_queue = NULL;
static QueueHandle_t g_motor_queue = NULL;

static volatile uint32_t g_last_command_timestamp_ms = 0;
static volatile uint32_t g_control_loop_time_us = 0;

static void imu_task(void* pvParameters) {
    assert(pvParameters == NULL);
    
    imu_raw_data_t raw_data = {0};
    const TickType_t period_ticks = pdMS_TO_TICKS(2);
    TickType_t last_wake_time = xTaskGetTickCount();
    
    ESP_LOGI(TAG, "IMU task started");
    
    while (1) {
        esp_err_t err = imu_read_raw(&raw_data);
        assert(err == ESP_OK || err == ESP_ERR_TIMEOUT);
        
        if (err == ESP_OK) {
            xQueueSend(g_imu_queue, &raw_data, 0);
        }
        
        vTaskDelayUntil(&last_wake_time, period_ticks);
    }
    
    assert(false && "IMU task should never exit");
}

static void control_task(void* pvParameters) {
    assert(pvParameters == NULL);
    
    imu_raw_data_t raw_data = {0};
    orientation_t orientation = {0};
    flight_command_t command = {0};
    pid_outputs_t pid_outputs = {0};
    motor_speeds_t motor_speeds = {0};
    
    const TickType_t period_ticks = pdMS_TO_TICKS(2);
    TickType_t last_wake_time = xTaskGetTickCount();
    
    ESP_LOGI(TAG, "Control task started");
    
    while (1) {
        uint32_t start_time_us = esp_timer_get_time();
        
        if (xQueueReceive(g_imu_queue, &raw_data, 0) == pdTRUE) {
            fusion_update(&raw_data, &orientation);
            
            xQueuePeek(g_command_queue, &command, 0);
            
            pid_outputs.roll = pid_calculate(PID_AXIS_ROLL,
                                             command.roll * 0.001f,
                                             orientation.roll_deg,
                                             2.0f);
            pid_outputs.pitch = pid_calculate(PID_AXIS_PITCH,
                                              command.pitch * 0.001f,
                                              orientation.pitch_deg,
                                              2.0f);
            pid_outputs.yaw = pid_calculate(PID_AXIS_YAW,
                                            command.yaw * 0.001f,
                                            orientation.yaw_deg,
                                            2.0f);
            
            frame_mix_motors(&pid_outputs, command.throttle, &motor_speeds);
            
            xQueueOverwrite(g_motor_queue, &motor_speeds);
        }
        
        uint32_t end_time_us = esp_timer_get_time();
        g_control_loop_time_us = end_time_us - start_time_us;
        
        vTaskDelayUntil(&last_wake_time, period_ticks);
    }
    
    assert(false && "Control task should never exit");
}

static void motor_task(void* pvParameters) {
    assert(pvParameters == NULL);
    
    motor_speeds_t speeds = {0};
    const TickType_t period_ticks = pdMS_TO_TICKS(2);
    TickType_t last_wake_time = xTaskGetTickCount();
    
    ESP_LOGI(TAG, "Motor task started");
    
    while (1) {
        if (xQueueReceive(g_motor_queue, &speeds, 0) == pdTRUE) {
            if (motor_is_armed()) {
                motor_set_speeds(&speeds);
            }
        }
        
        vTaskDelayUntil(&last_wake_time, period_ticks);
    }
    
    assert(false && "Motor task should never exit");
}

static void safety_task(void* pvParameters) {
    assert(pvParameters == NULL);
    
    system_state_t state = {0};
    const TickType_t period_ticks = pdMS_TO_TICKS(10);
    TickType_t last_wake_time = xTaskGetTickCount();
    
    ESP_LOGI(TAG, "Safety task started");
    
    while (1) {
        state.imu_healthy = imu_is_healthy();
        state.wifi_connected = wifi_is_connected();
        state.last_command_ms = g_last_command_timestamp_ms;
        state.loop_time_us = g_control_loop_time_us;
        
        safety_check(&state);
        
        safety_status_e status = safety_get_status();
        if (status == SAFETY_CRITICAL || status == SAFETY_EMERGENCY) {
            motor_emergency_stop();
            motor_disarm();
            ESP_LOGE(TAG, "SAFETY CRITICAL - MOTORS STOPPED");
        }
        
        vTaskDelayUntil(&last_wake_time, period_ticks);
    }
    
    assert(false && "Safety task should never exit");
}

static void wifi_task(void* pvParameters) {
    assert(pvParameters == NULL);
    
    flight_command_t command = {0};
    const TickType_t period_ticks = pdMS_TO_TICKS(20);
    TickType_t last_wake_time = xTaskGetTickCount();
    
    ESP_LOGI(TAG, "WiFi task started");
    
    while (1) {
        esp_err_t err = wifi_get_command(&command, 10);
        
        if (err == ESP_OK) {
            g_last_command_timestamp_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;
            
            if (command.command_type != COMMAND_TYPE_FLIGHT) {
                wifi_handle_special_command(&command);
            } else {
                xQueueOverwrite(g_command_queue, &command);
                
                if (command.arm_disarm == 1) {
                    motor_arm();
                } else {
                    motor_disarm();
                }
            }
        } else if (err != ESP_ERR_TIMEOUT) {
            ESP_LOGD(TAG, "WiFi command processed or error: %s",
                     esp_err_to_name(err));
        }
        
        vTaskDelayUntil(&last_wake_time, period_ticks);
    }
    
    assert(false && "WiFi task should never exit");
}

static void telemetry_task(void* pvParameters) {
    assert(pvParameters == NULL);
    
    telemetry_packet_t telemetry = {0};
    const TickType_t period_ticks = pdMS_TO_TICKS(100);
    TickType_t last_wake_time = xTaskGetTickCount();
    
    ESP_LOGI(TAG, "Telemetry task started");
    
    while (1) {
        telemetry.armed_status = motor_is_armed() ? 1 : 0;
        telemetry.uptime_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;
        telemetry.battery_percent = battery_get_percentage();
        telemetry.loop_time_us = g_control_loop_time_us;
        
        wifi_send_telemetry(&telemetry);
        
        vTaskDelayUntil(&last_wake_time, period_ticks);
    }
    
    assert(false && "Telemetry task should never exit");
}

static esp_err_t init_modules(void) {
    esp_err_t err;
    
    ESP_LOGI(TAG, "Initializing configuration module...");
    err = config_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Config init failed: %s", esp_err_to_name(err));
        return err;
    }
    
    ESP_LOGI(TAG, "Initializing IMU driver...");
    err = imu_init(0, I2C_MASTER_SDA_IO, I2C_MASTER_SCL_IO);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "IMU init failed: %s", esp_err_to_name(err));
        return err;
    }
    
    ESP_LOGI(TAG, "Initializing sensor fusion...");
    fusion_config_t fusion_config = {
        .type = FUSION_MADGWICK,
        .alpha = 0.98f,
        .beta = 0.1f,
        .use_magnetometer = 1,
        .is_initialized = 0,
        .mag_cal = {
            .mag_offset_x = 0,
            .mag_offset_y = 0,
            .mag_offset_z = 0,
            .mag_scale_x = 1000,
            .mag_scale_y = 1000,
            .mag_scale_z = 1000,
            .is_calibrated = 0
        }
    };
    err = fusion_init(&fusion_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Fusion init failed: %s", esp_err_to_name(err));
        return err;
    }
    
    imu_calibration_t mag_cal;
    err = config_load_imu_calibration(&mag_cal);
    if (err == ESP_OK && mag_cal.is_valid) {
        mag_calibration_t fusion_mag_cal = {
            .mag_offset_x = mag_cal.mag_offset[0],
            .mag_offset_y = mag_cal.mag_offset[1],
            .mag_offset_z = mag_cal.mag_offset[2],
            .mag_scale_x = 1000,
            .mag_scale_y = 1000,
            .mag_scale_z = 1000,
            .is_calibrated = 1
        };
        fusion_set_mag_calibration(&fusion_mag_cal);
        ESP_LOGI(TAG, "Loaded magnetometer calibration from NVS");
    } else {
        ESP_LOGW(TAG, "No magnetometer calibration found, using defaults");
    }
    
    ESP_LOGI(TAG, "Initializing PID controllers...");
    pid_gains_t pid_gains;
    
    err = config_load_pid_gains(PID_AXIS_ROLL, &pid_gains);
    if (err == ESP_OK) {
        pid_init(PID_AXIS_ROLL, &pid_gains);
    }
    
    err = config_load_pid_gains(PID_AXIS_PITCH, &pid_gains);
    if (err == ESP_OK) {
        pid_init(PID_AXIS_PITCH, &pid_gains);
    }
    
    err = config_load_pid_gains(PID_AXIS_YAW, &pid_gains);
    if (err == ESP_OK) {
        pid_init(PID_AXIS_YAW, &pid_gains);
    }
    
    ESP_LOGI(TAG, "Initializing motor control...");
    motor_config_t motor_config;
    err = config_load_pins(&motor_config);
    if (err == ESP_OK) {
        err = motor_init(&motor_config);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Motor init failed: %s", esp_err_to_name(err));
            return err;
        }
    }
    
    ESP_LOGI(TAG, "Initializing frame configuration...");
    frame_type_e frame_type;
    err = config_load_frame_type(&frame_type);
    if (err == ESP_OK) {
        frame_set_type(frame_type);
    }
    
    ESP_LOGI(TAG, "Initializing WiFi control...");
    flight_wifi_config_t wifi_config = {
        .ssid = "BeeFlightController",
        .password = "beeflight123",
        .channel = 6,
        .max_connections = 1
    };
    err = wifi_init(&wifi_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "WiFi init failed: %s", esp_err_to_name(err));
        return err;
    }
    
    ESP_LOGI(TAG, "Starting WiFi UDP server...");
    err = wifi_start_server(8888);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "WiFi server start failed: %s", esp_err_to_name(err));
        return err;
    }
    
    ESP_LOGI(TAG, "Initializing safety monitor...");
    err = safety_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Safety init failed: %s", esp_err_to_name(err));
        return err;
    }
    
    ESP_LOGI(TAG, "Initializing battery monitor...");
    battery_config_t battery_config = {
        .adc_channel = BATTERY_ADC_CHANNEL,
        .voltage_min_mv = BATTERY_VOLTAGE_MIN_MV,
        .voltage_max_mv = BATTERY_VOLTAGE_MAX_MV,
        .voltage_divider_ratio = BATTERY_VOLTAGE_DIVIDER_RATIO
    };
    err = battery_init(&battery_config);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Battery monitor init failed (non-critical): %s", 
                 esp_err_to_name(err));
    }
    
    ESP_LOGI(TAG, "All modules initialized successfully");
    return ESP_OK;
}

static esp_err_t create_queues(void) {
    g_imu_queue = xQueueCreate(IMU_QUEUE_DEPTH, sizeof(imu_raw_data_t));
    assert(g_imu_queue != NULL);
    if (g_imu_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create IMU queue");
        return ESP_FAIL;
    }
    
    g_command_queue = xQueueCreate(COMMAND_QUEUE_DEPTH, sizeof(flight_command_t));
    assert(g_command_queue != NULL);
    if (g_command_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create command queue");
        return ESP_FAIL;
    }
    
    g_motor_queue = xQueueCreate(MOTOR_QUEUE_DEPTH, sizeof(motor_speeds_t));
    assert(g_motor_queue != NULL);
    if (g_motor_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create motor queue");
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "All queues created successfully");
    return ESP_OK;
}

static esp_err_t create_tasks(void) {
    BaseType_t ret;
    
    ret = xTaskCreate(imu_task, "IMU", 4096, NULL, 5, NULL);
    assert(ret == pdPASS);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create IMU task");
        return ESP_FAIL;
    }
    
    ret = xTaskCreate(control_task, "Control", 8192, NULL, 4, NULL);
    assert(ret == pdPASS);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create Control task");
        return ESP_FAIL;
    }
    
    ret = xTaskCreate(motor_task, "Motor", 4096, NULL, 3, NULL);
    assert(ret == pdPASS);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create Motor task");
        return ESP_FAIL;
    }
    
    ret = xTaskCreate(safety_task, "Safety", 4096, NULL, 2, NULL);
    assert(ret == pdPASS);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create Safety task");
        return ESP_FAIL;
    }
    
    ret = xTaskCreate(wifi_task, "WiFi", 8192, NULL, 1, NULL);
    assert(ret == pdPASS);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create WiFi task");
        return ESP_FAIL;
    }
    
    ret = xTaskCreate(telemetry_task, "Telemetry", 4096, NULL, 0, NULL);
    assert(ret == pdPASS);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create Telemetry task");
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "All tasks created successfully");
    return ESP_OK;
}

void app_main(void) {
    ESP_LOGI(TAG, "===================================");
    ESP_LOGI(TAG, "  Bee Flight Controller v1.0");
    ESP_LOGI(TAG, "===================================");
    
    esp_err_t err;
    
    err = create_queues();
    ESP_ERROR_CHECK(err);
    
    err = init_modules();
    ESP_ERROR_CHECK(err);
    
    err = create_tasks();
    ESP_ERROR_CHECK(err);
    
    ESP_LOGI(TAG, "Flight controller initialized successfully");
    ESP_LOGI(TAG, "System running...");
}
