#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

// I2C for MPU9250 IMU sensor
#define I2C_MASTER_SCL_IO    GPIO_NUM_5   // MTDI - I2C clock
#define I2C_MASTER_SDA_IO    GPIO_NUM_4   // MTMS - I2C data
#define I2C_MASTER_FREQ_HZ   400000       // 400kHz fast mode
#define I2C_MASTER_TIMEOUT_MS 10

// Motor PWM pins (LEDC capable, safe GPIOs)
// Using GPIO0-3: avoid conflicts with USB (12,13) and UART (16,17)
#define MOTOR1_PWM_PIN       GPIO_NUM_0   // Front-left motor
#define MOTOR2_PWM_PIN       GPIO_NUM_1   // Front-right motor
#define MOTOR3_PWM_PIN       GPIO_NUM_2   // Rear-left motor
#define MOTOR4_PWM_PIN       GPIO_NUM_3   // Rear-right motor

// DRV8833 Driver 1 control pins (for motors 1 and 2)
#define DRIVER1_IN1_PIN      GPIO_NUM_6   // MTCK - Motor 1 direction A
#define DRIVER1_IN2_PIN      GPIO_NUM_7   // MTDO - Motor 1 direction B
#define DRIVER1_IN3_PIN      GPIO_NUM_10  // Motor 2 direction A
#define DRIVER1_IN4_PIN      GPIO_NUM_11  // Motor 2 direction B

// DRV8833 Driver 2 control pins (for motors 3 and 4)
// Using GPIO18-21: safe GPIOs, no conflicts
#define DRIVER2_IN1_PIN      GPIO_NUM_18  // SDIO_CMD - Motor 3 direction A
#define DRIVER2_IN2_PIN      GPIO_NUM_19  // SDIO_CLK - Motor 3 direction B
#define DRIVER2_IN3_PIN      GPIO_NUM_20  // SDIO_DATA0 - Motor 4 direction A
#define DRIVER2_IN4_PIN      GPIO_NUM_21  // SDIO_DATA1 - Motor 4 direction B

#ifdef __cplusplus
}
#endif

#endif // PIN_CONFIG_H
