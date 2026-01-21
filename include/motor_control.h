#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MOTOR_SPEED_MIN -1000
#define MOTOR_SPEED_MAX 1000
#define MOTOR_COUNT 4

typedef struct {
    uint8_t motor1_pwm_pin;
    uint8_t motor2_pwm_pin;
    uint8_t motor3_pwm_pin;
    uint8_t motor4_pwm_pin;
    uint8_t driver1_in1_pin;
    uint8_t driver1_in2_pin;
    uint8_t driver1_in3_pin;
    uint8_t driver1_in4_pin;
    uint8_t driver2_in1_pin;
    uint8_t driver2_in2_pin;
    uint8_t driver2_in3_pin;
    uint8_t driver2_in4_pin;
    uint32_t pwm_freq_hz;
} motor_config_t;

typedef struct {
    int16_t motor1;
    int16_t motor2;
    int16_t motor3;
    int16_t motor4;
} motor_speeds_t;

esp_err_t motor_init(const motor_config_t* config);
esp_err_t motor_set_speeds(const motor_speeds_t* speeds);
void motor_emergency_stop(void);
esp_err_t motor_arm(void);
void motor_disarm(void);
bool motor_is_armed(void);

#ifdef __cplusplus
}
#endif

#endif // MOTOR_CONTROL_H
