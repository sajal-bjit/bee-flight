#include "motor_control.h"
#include "esp_log.h"
#include "driver/ledc.h"
#include "driver/gpio.h"
#include <string.h>
#include <assert.h>

static const char *TAG = "MOTOR";

#define LEDC_TIMER LEDC_TIMER_0
#define LEDC_MODE LEDC_LOW_SPEED_MODE
#define LEDC_DUTY_RES LEDC_TIMER_10_BIT
#define LEDC_MAX_DUTY 1023

static motor_config_t s_config = {0};
static bool s_initialized = false;
static bool s_armed = false;
static ledc_channel_t s_pwm_channels[MOTOR_COUNT] = {
    LEDC_CHANNEL_0,
    LEDC_CHANNEL_1,
    LEDC_CHANNEL_2,
    LEDC_CHANNEL_3
};

static esp_err_t s_init_pwm_timer(uint32_t freq_hz);
static esp_err_t s_init_pwm_channel(ledc_channel_t channel, uint8_t gpio);
static esp_err_t s_init_direction_pins(void);
static void s_set_motor_pwm_duty(ledc_channel_t channel, uint32_t duty);
static void s_set_motor_direction(uint8_t motor_idx, int16_t speed);

static esp_err_t s_init_pwm_timer(uint32_t freq_hz) {
    assert(freq_hz > 0);
    assert(freq_hz <= 100000);
    
    ledc_timer_config_t timer_conf = {
        .speed_mode = LEDC_MODE,
        .duty_resolution = LEDC_DUTY_RES,
        .timer_num = LEDC_TIMER,
        .freq_hz = freq_hz,
        .clk_cfg = LEDC_AUTO_CLK
    };
    
    esp_err_t err = ledc_timer_config(&timer_conf);
    return err;
}

static esp_err_t s_init_pwm_channel(ledc_channel_t channel, uint8_t gpio) {
    assert(channel < LEDC_CHANNEL_MAX);
    assert(gpio < 32);
    
    ledc_channel_config_t ch_conf = {
        .gpio_num = gpio,
        .speed_mode = LEDC_MODE,
        .channel = channel,
        .timer_sel = LEDC_TIMER,
        .duty = 0,
        .hpoint = 0
    };
    
    esp_err_t err = ledc_channel_config(&ch_conf);
    return err;
}

static esp_err_t s_init_direction_pins(void) {
    assert(s_config.driver1_in1_pin < 32);
    
    uint8_t pins[] = {
        s_config.driver1_in1_pin, s_config.driver1_in2_pin,
        s_config.driver1_in3_pin, s_config.driver1_in4_pin,
        s_config.driver2_in1_pin, s_config.driver2_in2_pin,
        s_config.driver2_in3_pin, s_config.driver2_in4_pin
    };
    
    for (uint8_t i = 0; i < 8; i++) {
        gpio_config_t io_conf = {
            .pin_bit_mask = (1ULL << pins[i]),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE
        };
        gpio_config(&io_conf);
        gpio_set_level(pins[i], 0);
    }
    
    return ESP_OK;
}

static void s_set_motor_pwm_duty(ledc_channel_t channel, uint32_t duty) {
    assert(channel < LEDC_CHANNEL_MAX);
    assert(duty <= LEDC_MAX_DUTY);
    
    ledc_set_duty(LEDC_MODE, channel, duty);
    ledc_update_duty(LEDC_MODE, channel);
}

static void s_set_motor_direction(uint8_t motor_idx, int16_t speed) {
    assert(motor_idx < MOTOR_COUNT);
    assert(speed >= MOTOR_SPEED_MIN);
    assert(speed <= MOTOR_SPEED_MAX);
    
    uint8_t in1_pin = 0;
    uint8_t in2_pin = 0;
    
    if (motor_idx == 0) {
        in1_pin = s_config.driver1_in1_pin;
        in2_pin = s_config.driver1_in2_pin;
    } else if (motor_idx == 1) {
        in1_pin = s_config.driver1_in3_pin;
        in2_pin = s_config.driver1_in4_pin;
    } else if (motor_idx == 2) {
        in1_pin = s_config.driver2_in1_pin;
        in2_pin = s_config.driver2_in2_pin;
    } else {
        in1_pin = s_config.driver2_in3_pin;
        in2_pin = s_config.driver2_in4_pin;
    }
    
    if (speed > 0) {
        gpio_set_level(in1_pin, 1);
        gpio_set_level(in2_pin, 0);
    } else if (speed < 0) {
        gpio_set_level(in1_pin, 0);
        gpio_set_level(in2_pin, 1);
    } else {
        gpio_set_level(in1_pin, 0);
        gpio_set_level(in2_pin, 0);
    }
}

esp_err_t motor_init(const motor_config_t* config) {
    assert(config != NULL);
    assert(config->pwm_freq_hz > 0);
    assert(config->motor1_pwm_pin < 32);
    
    memcpy(&s_config, config, sizeof(motor_config_t));
    
    esp_err_t err = s_init_pwm_timer(config->pwm_freq_hz);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "PWM timer init failed");
        return err;
    }
    
    err = s_init_pwm_channel(s_pwm_channels[0], config->motor1_pwm_pin);
    if (err != ESP_OK) return err;
    
    err = s_init_pwm_channel(s_pwm_channels[1], config->motor2_pwm_pin);
    if (err != ESP_OK) return err;
    
    err = s_init_pwm_channel(s_pwm_channels[2], config->motor3_pwm_pin);
    if (err != ESP_OK) return err;
    
    err = s_init_pwm_channel(s_pwm_channels[3], config->motor4_pwm_pin);
    if (err != ESP_OK) return err;
    
    err = s_init_direction_pins();
    if (err != ESP_OK) return err;
    
    s_initialized = true;
    ESP_LOGI(TAG, "Motor control initialized (PWM=%luHz)", 
             config->pwm_freq_hz);
    
    return ESP_OK;
}

esp_err_t motor_set_speeds(const motor_speeds_t* speeds) {
    assert(speeds != NULL);
    assert(s_initialized == true);
    assert(speeds->motor1 >= MOTOR_SPEED_MIN);
    assert(speeds->motor1 <= MOTOR_SPEED_MAX);
    
    if (!s_armed) {
        return ESP_OK;
    }
    
    int16_t motor_speeds[MOTOR_COUNT] = {
        speeds->motor1,
        speeds->motor2,
        speeds->motor3,
        speeds->motor4
    };
    
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        int16_t speed = motor_speeds[i];
        uint32_t duty = 0;
        
        if (speed > 0) {
            duty = (uint32_t)((speed * LEDC_MAX_DUTY) / MOTOR_SPEED_MAX);
        } else if (speed < 0) {
            duty = (uint32_t)((-speed * LEDC_MAX_DUTY) / MOTOR_SPEED_MAX);
        }
        
        s_set_motor_direction(i, speed);
        s_set_motor_pwm_duty(s_pwm_channels[i], duty);
    }
    
    return ESP_OK;
}

void motor_emergency_stop(void) {
    assert(s_initialized == true || s_initialized == false);
    
    s_armed = false;
    
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        s_set_motor_pwm_duty(s_pwm_channels[i], 0);
    }
    
    ESP_LOGW(TAG, "EMERGENCY STOP - All motors stopped");
}

esp_err_t motor_arm(void) {
    assert(s_initialized == true);
    
    s_armed = true;
    ESP_LOGI(TAG, "Motors ARMED");
    
    return ESP_OK;
}

void motor_disarm(void) {
    assert(s_initialized == true || s_initialized == false);
    
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        s_set_motor_pwm_duty(s_pwm_channels[i], 0);
    }
    
    s_armed = false;
    ESP_LOGI(TAG, "Motors DISARMED");
}

bool motor_is_armed(void) {
    assert(s_initialized == true || s_initialized == false);
    
    return s_armed;
}
