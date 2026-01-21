#ifndef FRAME_CONFIG_H
#define FRAME_CONFIG_H

#include <stdint.h>
#include "esp_err.h"
#include "pid_controller.h"
#include "motor_control.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    FRAME_TYPE_X = 0,
    FRAME_TYPE_PLUS = 1,
    FRAME_TYPE_MAX = 2
} frame_type_e;

esp_err_t frame_set_type(frame_type_e type);
esp_err_t frame_mix_motors(const pid_outputs_t* pid,
                           int16_t throttle,
                           motor_speeds_t* motors);

#ifdef __cplusplus
}
#endif

#endif // FRAME_CONFIG_H
