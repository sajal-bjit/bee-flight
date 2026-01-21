#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

#define I2C_MASTER_SCL_IO    GPIO_NUM_5
#define I2C_MASTER_SDA_IO    GPIO_NUM_4
#define I2C_MASTER_FREQ_HZ   400000
#define I2C_MASTER_TIMEOUT_MS 10

#define MOTOR1_PWM_PIN       GPIO_NUM_10
#define MOTOR2_PWM_PIN       GPIO_NUM_11
#define MOTOR3_PWM_PIN       GPIO_NUM_12
#define MOTOR4_PWM_PIN       GPIO_NUM_13

#define DRIVER1_IN1_PIN      GPIO_NUM_6
#define DRIVER1_IN2_PIN      GPIO_NUM_7
#define DRIVER1_IN3_PIN      GPIO_NUM_8
#define DRIVER1_IN4_PIN      GPIO_NUM_9

#define DRIVER2_IN1_PIN      GPIO_NUM_14
#define DRIVER2_IN2_PIN      GPIO_NUM_15
#define DRIVER2_IN3_PIN      GPIO_NUM_16
#define DRIVER2_IN4_PIN      GPIO_NUM_17

#ifdef __cplusplus
}
#endif

#endif // PIN_CONFIG_H
