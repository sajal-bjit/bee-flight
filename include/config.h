#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include "esp_err.h"
#include "pid_controller.h"
#include "imu_driver.h"
#include "motor_control.h"
#include "frame_config.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DEFAULT_PID_KP_ROLL  1.0f
#define DEFAULT_PID_KI_ROLL  0.0f
#define DEFAULT_PID_KD_ROLL  0.1f

#define DEFAULT_PID_KP_PITCH 1.0f
#define DEFAULT_PID_KI_PITCH 0.0f
#define DEFAULT_PID_KD_PITCH 0.1f

#define DEFAULT_PID_KP_YAW   2.0f
#define DEFAULT_PID_KI_YAW   0.0f
#define DEFAULT_PID_KD_YAW   0.0f

#define DEFAULT_FRAME_TYPE FRAME_TYPE_X

esp_err_t config_init(void);
esp_err_t config_load_pid_gains(pid_axis_e axis, pid_gains_t* gains);
esp_err_t config_save_pid_gains(pid_axis_e axis, const pid_gains_t* gains);
esp_err_t config_load_imu_calibration(imu_calibration_t* cal);
esp_err_t config_save_imu_calibration(const imu_calibration_t* cal);
esp_err_t config_load_pins(motor_config_t* motor_pins);
esp_err_t config_save_pins(const motor_config_t* motor_pins);
esp_err_t config_load_frame_type(frame_type_e* type);
esp_err_t config_save_frame_type(frame_type_e type);
esp_err_t config_factory_reset(void);

#ifdef __cplusplus
}
#endif

#endif // CONFIG_H
