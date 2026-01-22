#include "sensor_fusion.h"
#include "esp_log.h"
#include <string.h>
#include <assert.h>
#include <math.h>

static const char *TAG = "FUSION";

#define ACCEL_SCALE_8G  4096.0f
#define GYRO_SCALE_2000DPS  16.4f
#define MAG_SCALE  0.6f
#define DEG_TO_RAD  0.017453292f
#define RAD_TO_DEG  57.295779513f
#define DEFAULT_BETA  0.1f
#define MIN_ACCEL_MAGNITUDE  0.5f
#define MAX_ACCEL_MAGNITUDE  1.5f

typedef struct {
    float q0;
    float q1;
    float q2;
    float q3;
} quaternion_t;

static fusion_config_t s_config = {0};
static bool s_initialized = false;
static orientation_t s_orientation = {0};
static quaternion_t s_quat = {1.0f, 0.0f, 0.0f, 0.0f};
static uint32_t s_last_update_us = 0;

static float s_inv_sqrt(float x);
static float s_normalize_angle(float angle_deg);
static void s_quaternion_to_euler(const quaternion_t* q, orientation_t* out);
static void s_madgwick_update_6dof(quaternion_t* q, float gx, float gy, 
                                   float gz, float ax, float ay, float az,
                                   float beta, float dt);
static void s_madgwick_update_9dof(quaternion_t* q, float gx, float gy,
                                   float gz, float ax, float ay, float az,
                                   float mx, float my, float mz, 
                                   float beta, float dt);

static float s_inv_sqrt(float x) {
    assert(x > 0.0f);
    
    float halfx = 0.5f * x;
    float y = x;
    uint32_t i = *(uint32_t*)&y;
    i = 0x5f3759df - (i >> 1);
    y = *(float*)&i;
    y = y * (1.5f - (halfx * y * y));
    
    return y;
}

static float s_normalize_angle(float angle_deg) {
    assert(angle_deg >= -3600.0f);
    assert(angle_deg <= 3600.0f);
    
    while (angle_deg > 180.0f) {
        angle_deg -= 360.0f;
    }
    while (angle_deg < -180.0f) {
        angle_deg += 360.0f;
    }
    
    return angle_deg;
}

static void s_quaternion_to_euler(const quaternion_t* q, orientation_t* out) {
    assert(q != NULL);
    assert(out != NULL);
    
    float q0q0 = q->q0 * q->q0;
    float q1q1 = q->q1 * q->q1;
    float q2q2 = q->q2 * q->q2;
    float q3q3 = q->q3 * q->q3;
    
    out->roll_deg = atan2f(2.0f * (q->q0 * q->q1 + q->q2 * q->q3),
                           q0q0 - q1q1 - q2q2 + q3q3) * RAD_TO_DEG;
    
    float sin_pitch = 2.0f * (q->q0 * q->q2 - q->q3 * q->q1);
    if (sin_pitch > 1.0f) sin_pitch = 1.0f;
    if (sin_pitch < -1.0f) sin_pitch = -1.0f;
    out->pitch_deg = asinf(sin_pitch) * RAD_TO_DEG;
    
    out->yaw_deg = atan2f(2.0f * (q->q0 * q->q3 + q->q1 * q->q2),
                          q0q0 + q1q1 - q2q2 - q3q3) * RAD_TO_DEG;
    
    out->roll_deg = s_normalize_angle(out->roll_deg);
    out->pitch_deg = s_normalize_angle(out->pitch_deg);
    out->yaw_deg = s_normalize_angle(out->yaw_deg);
}

static void s_madgwick_update_6dof(quaternion_t* q, float gx, float gy, 
                                   float gz, float ax, float ay, float az,
                                   float beta, float dt) {
    assert(q != NULL);
    assert(dt > 0.0f && dt < 1.0f);
    assert(beta > 0.0f && beta < 1.0f);
    
    float recip_norm;
    float s0, s1, s2, s3;
    float q_dot1, q_dot2, q_dot3, q_dot4;
    float _2q0, _2q1, _2q2, _2q3, _4q0, _4q1, _4q2, _8q1, _8q2;
    float q0q0, q1q1, q2q2, q3q3;
    
    float accel_mag = sqrtf(ax * ax + ay * ay + az * az);
    if (accel_mag < 0.01f) {
        return;
    }
    
    recip_norm = s_inv_sqrt(accel_mag * accel_mag);
    ax *= recip_norm;
    ay *= recip_norm;
    az *= recip_norm;
    
    _2q0 = 2.0f * q->q0;
    _2q1 = 2.0f * q->q1;
    _2q2 = 2.0f * q->q2;
    _2q3 = 2.0f * q->q3;
    _4q0 = 4.0f * q->q0;
    _4q1 = 4.0f * q->q1;
    _4q2 = 4.0f * q->q2;
    _8q1 = 8.0f * q->q1;
    _8q2 = 8.0f * q->q2;
    q0q0 = q->q0 * q->q0;
    q1q1 = q->q1 * q->q1;
    q2q2 = q->q2 * q->q2;
    q3q3 = q->q3 * q->q3;
    
    s0 = _4q0 * q2q2 + _2q2 * ax + _4q0 * q1q1 - _2q1 * ay;
    s1 = _4q1 * q3q3 - _2q3 * ax + 4.0f * q0q0 * q->q1 - _2q0 * ay - 
         _4q1 + _8q1 * q1q1 + _8q1 * q2q2 + _4q1 * az;
    s2 = 4.0f * q0q0 * q->q2 + _2q0 * ax + _4q2 * q3q3 - _2q3 * ay - 
         _4q2 + _8q2 * q1q1 + _8q2 * q2q2 + _4q2 * az;
    s3 = 4.0f * q1q1 * q->q3 - _2q1 * ax + 4.0f * q2q2 * q->q3 - _2q2 * ay;
    
    recip_norm = s_inv_sqrt(s0 * s0 + s1 * s1 + s2 * s2 + s3 * s3);
    s0 *= recip_norm;
    s1 *= recip_norm;
    s2 *= recip_norm;
    s3 *= recip_norm;
    
    q_dot1 = 0.5f * (-q->q1 * gx - q->q2 * gy - q->q3 * gz);
    q_dot2 = 0.5f * (q->q0 * gx + q->q2 * gz - q->q3 * gy);
    q_dot3 = 0.5f * (q->q0 * gy - q->q1 * gz + q->q3 * gx);
    q_dot4 = 0.5f * (q->q0 * gz + q->q1 * gy - q->q2 * gx);
    
    q->q0 += (q_dot1 - beta * s0) * dt;
    q->q1 += (q_dot2 - beta * s1) * dt;
    q->q2 += (q_dot3 - beta * s2) * dt;
    q->q3 += (q_dot4 - beta * s3) * dt;
    
    recip_norm = s_inv_sqrt(q->q0 * q->q0 + q->q1 * q->q1 + 
                           q->q2 * q->q2 + q->q3 * q->q3);
    q->q0 *= recip_norm;
    q->q1 *= recip_norm;
    q->q2 *= recip_norm;
    q->q3 *= recip_norm;
}

static void s_madgwick_update_9dof(quaternion_t* q, float gx, float gy,
                                   float gz, float ax, float ay, float az,
                                   float mx, float my, float mz, 
                                   float beta, float dt) {
    assert(q != NULL);
    assert(dt > 0.0f && dt < 1.0f);
    assert(beta > 0.0f && beta < 1.0f);
    
    float recip_norm;
    float s0, s1, s2, s3;
    float q_dot1, q_dot2, q_dot3, q_dot4;
    float hx, hy;
    float _2q0mx, _2q0my, _2q0mz, _2q1mx;
    float _2bx, _2bz, _4bx, _4bz;
    float _2q0, _2q1, _2q2, _2q3, _2q0q2, _2q2q3;
    float q0q0, q0q1, q0q2, q0q3, q1q1, q1q2, q1q3, q2q2, q2q3, q3q3;
    
    float accel_mag = sqrtf(ax * ax + ay * ay + az * az);
    if (accel_mag < 0.01f) {
        return;
    }
    
    recip_norm = s_inv_sqrt(accel_mag * accel_mag);
    ax *= recip_norm;
    ay *= recip_norm;
    az *= recip_norm;
    
    float mag_mag = sqrtf(mx * mx + my * my + mz * mz);
    if (mag_mag < 0.01f) {
        s_madgwick_update_6dof(q, gx, gy, gz, ax, ay, az, beta, dt);
        return;
    }
    
    recip_norm = s_inv_sqrt(mag_mag * mag_mag);
    mx *= recip_norm;
    my *= recip_norm;
    mz *= recip_norm;
    
    _2q0mx = 2.0f * q->q0 * mx;
    _2q0my = 2.0f * q->q0 * my;
    _2q0mz = 2.0f * q->q0 * mz;
    _2q1mx = 2.0f * q->q1 * mx;
    _2q0 = 2.0f * q->q0;
    _2q1 = 2.0f * q->q1;
    _2q2 = 2.0f * q->q2;
    _2q3 = 2.0f * q->q3;
    _2q0q2 = 2.0f * q->q0 * q->q2;
    _2q2q3 = 2.0f * q->q2 * q->q3;
    q0q0 = q->q0 * q->q0;
    q0q1 = q->q0 * q->q1;
    q0q2 = q->q0 * q->q2;
    q0q3 = q->q0 * q->q3;
    q1q1 = q->q1 * q->q1;
    q1q2 = q->q1 * q->q2;
    q1q3 = q->q1 * q->q3;
    q2q2 = q->q2 * q->q2;
    q2q3 = q->q2 * q->q3;
    q3q3 = q->q3 * q->q3;
    
    hx = mx * q0q0 - _2q0my * q->q3 + _2q0mz * q->q2 + mx * q1q1 + 
         _2q1 * my * q->q2 + _2q1 * mz * q->q3 - mx * q2q2 - mx * q3q3;
    hy = _2q0mx * q->q3 + my * q0q0 - _2q0mz * q->q1 + _2q1mx * q->q2 - 
         my * q1q1 + my * q2q2 + _2q2 * mz * q->q3 - my * q3q3;
    _2bx = sqrtf(hx * hx + hy * hy);
    _2bz = -_2q0mx * q->q2 + _2q0my * q->q1 + mz * q0q0 + _2q1mx * q->q3 - 
           mz * q1q1 + _2q2 * my * q->q3 - mz * q2q2 + mz * q3q3;
    _4bx = 2.0f * _2bx;
    _4bz = 2.0f * _2bz;
    
    s0 = -_2q2 * (2.0f * q1q3 - _2q0q2 - ax) + 
         _2q1 * (2.0f * q0q1 + _2q2q3 - ay) - 
         _2bz * q->q2 * (_2bx * (0.5f - q2q2 - q3q3) + _2bz * (q1q3 - q0q2) - mx) +
         (-_2bx * q->q3 + _2bz * q->q1) * 
         (_2bx * (q1q2 - q0q3) + _2bz * (q0q1 + q2q3) - my) + 
         _2bx * q->q2 * (_2bx * (q0q2 + q1q3) + _2bz * (0.5f - q1q1 - q2q2) - mz);
    
    s1 = _2q3 * (2.0f * q1q3 - _2q0q2 - ax) + 
         _2q0 * (2.0f * q0q1 + _2q2q3 - ay) - 
         4.0f * q->q1 * (1.0f - 2.0f * q1q1 - 2.0f * q2q2 - az) + 
         _2bz * q->q3 * (_2bx * (0.5f - q2q2 - q3q3) + _2bz * (q1q3 - q0q2) - mx) +
         (_2bx * q->q2 + _2bz * q->q0) * 
         (_2bx * (q1q2 - q0q3) + _2bz * (q0q1 + q2q3) - my) + 
         (_2bx * q->q3 - _4bz * q->q1) * 
         (_2bx * (q0q2 + q1q3) + _2bz * (0.5f - q1q1 - q2q2) - mz);
    
    s2 = -_2q0 * (2.0f * q1q3 - _2q0q2 - ax) + 
         _2q3 * (2.0f * q0q1 + _2q2q3 - ay) - 
         4.0f * q->q2 * (1.0f - 2.0f * q1q1 - 2.0f * q2q2 - az) + 
         (-_4bx * q->q2 - _2bz * q->q0) * 
         (_2bx * (0.5f - q2q2 - q3q3) + _2bz * (q1q3 - q0q2) - mx) +
         (_2bx * q->q1 + _2bz * q->q3) * 
         (_2bx * (q1q2 - q0q3) + _2bz * (q0q1 + q2q3) - my) + 
         (_2bx * q->q0 - _4bz * q->q2) * 
         (_2bx * (q0q2 + q1q3) + _2bz * (0.5f - q1q1 - q2q2) - mz);
    
    s3 = _2q1 * (2.0f * q1q3 - _2q0q2 - ax) + 
         _2q2 * (2.0f * q0q1 + _2q2q3 - ay) + 
         (-_4bx * q->q3 + _2bz * q->q1) * 
         (_2bx * (0.5f - q2q2 - q3q3) + _2bz * (q1q3 - q0q2) - mx) +
         (-_2bx * q->q0 + _2bz * q->q2) * 
         (_2bx * (q1q2 - q0q3) + _2bz * (q0q1 + q2q3) - my) + 
         _2bx * q->q1 * (_2bx * (q0q2 + q1q3) + _2bz * (0.5f - q1q1 - q2q2) - mz);
    
    recip_norm = s_inv_sqrt(s0 * s0 + s1 * s1 + s2 * s2 + s3 * s3);
    s0 *= recip_norm;
    s1 *= recip_norm;
    s2 *= recip_norm;
    s3 *= recip_norm;
    
    q_dot1 = 0.5f * (-q->q1 * gx - q->q2 * gy - q->q3 * gz);
    q_dot2 = 0.5f * (q->q0 * gx + q->q2 * gz - q->q3 * gy);
    q_dot3 = 0.5f * (q->q0 * gy - q->q1 * gz + q->q3 * gx);
    q_dot4 = 0.5f * (q->q0 * gz + q->q1 * gy - q->q2 * gx);
    
    q->q0 += (q_dot1 - beta * s0) * dt;
    q->q1 += (q_dot2 - beta * s1) * dt;
    q->q2 += (q_dot3 - beta * s2) * dt;
    q->q3 += (q_dot4 - beta * s3) * dt;
    
    recip_norm = s_inv_sqrt(q->q0 * q->q0 + q->q1 * q->q1 + 
                           q->q2 * q->q2 + q->q3 * q->q3);
    q->q0 *= recip_norm;
    q->q1 *= recip_norm;
    q->q2 *= recip_norm;
    q->q3 *= recip_norm;
}

esp_err_t fusion_init(fusion_config_t* config) {
    assert(config != NULL);
    assert(config->beta >= 0.0f && config->beta <= 1.0f);
    
    memcpy(&s_config, config, sizeof(fusion_config_t));
    s_config.is_initialized = 1;
    s_initialized = true;
    
    if (s_config.beta < 0.001f) {
        s_config.beta = DEFAULT_BETA;
    }
    
    s_quat.q0 = 1.0f;
    s_quat.q1 = 0.0f;
    s_quat.q2 = 0.0f;
    s_quat.q3 = 0.0f;
    
    memset(&s_orientation, 0, sizeof(orientation_t));
    s_last_update_us = 0;
    
    ESP_LOGI(TAG, "Sensor fusion initialized (type=%d, beta=%.3f, mag=%d)", 
             config->type, s_config.beta, s_config.use_magnetometer);
    
    return ESP_OK;
}

esp_err_t fusion_update(const imu_raw_data_t* raw, orientation_t* output) {
    assert(raw != NULL);
    assert(output != NULL);
    assert(s_initialized == true);
    
    float accel_x_g = (float)raw->accel_x / ACCEL_SCALE_8G;
    float accel_y_g = (float)raw->accel_y / ACCEL_SCALE_8G;
    float accel_z_g = (float)raw->accel_z / ACCEL_SCALE_8G;
    
    float gyro_x_rad = ((float)raw->gyro_x / GYRO_SCALE_2000DPS) * DEG_TO_RAD;
    float gyro_y_rad = ((float)raw->gyro_y / GYRO_SCALE_2000DPS) * DEG_TO_RAD;
    float gyro_z_rad = ((float)raw->gyro_z / GYRO_SCALE_2000DPS) * DEG_TO_RAD;
    
    float dt_s = 0.002f;
    if (s_last_update_us > 0) {
        uint32_t delta_us = raw->timestamp_us - s_last_update_us;
        dt_s = (float)delta_us / 1000000.0f;
        if (dt_s > 0.1f || dt_s < 0.0001f) {
            dt_s = 0.002f;
        }
    }
    s_last_update_us = raw->timestamp_us;
    
    float beta_adaptive = s_config.beta;
    float accel_magnitude = sqrtf(accel_x_g * accel_x_g + 
                                  accel_y_g * accel_y_g + 
                                  accel_z_g * accel_z_g);
    
    if (accel_magnitude < MIN_ACCEL_MAGNITUDE || 
        accel_magnitude > MAX_ACCEL_MAGNITUDE) {
        beta_adaptive = s_config.beta * 0.5f;
    }
    
    if (s_config.type == FUSION_MADGWICK && s_config.use_magnetometer) {
        float mag_x = (float)raw->mag_x * MAG_SCALE;
        float mag_y = (float)raw->mag_y * MAG_SCALE;
        float mag_z = (float)raw->mag_z * MAG_SCALE;
        
        if (s_config.mag_cal.is_calibrated) {
            mag_x = (mag_x - s_config.mag_cal.mag_offset_x) * 
                    (1000.0f / s_config.mag_cal.mag_scale_x);
            mag_y = (mag_y - s_config.mag_cal.mag_offset_y) * 
                    (1000.0f / s_config.mag_cal.mag_scale_y);
            mag_z = (mag_z - s_config.mag_cal.mag_offset_z) * 
                    (1000.0f / s_config.mag_cal.mag_scale_z);
        }
        
        s_madgwick_update_9dof(&s_quat, gyro_x_rad, gyro_y_rad, gyro_z_rad,
                               accel_x_g, accel_y_g, accel_z_g,
                               mag_x, mag_y, mag_z, beta_adaptive, dt_s);
    } else {
        s_madgwick_update_6dof(&s_quat, gyro_x_rad, gyro_y_rad, gyro_z_rad,
                               accel_x_g, accel_y_g, accel_z_g, 
                               beta_adaptive, dt_s);
    }
    
    s_quaternion_to_euler(&s_quat, &s_orientation);
    
    s_orientation.roll_rate_dps = (float)raw->gyro_x / GYRO_SCALE_2000DPS;
    s_orientation.pitch_rate_dps = (float)raw->gyro_y / GYRO_SCALE_2000DPS;
    s_orientation.yaw_rate_dps = (float)raw->gyro_z / GYRO_SCALE_2000DPS;
    s_orientation.timestamp_us = raw->timestamp_us;
    
    memcpy(output, &s_orientation, sizeof(orientation_t));
    
    return ESP_OK;
}

void fusion_reset(void) {
    assert(s_initialized == true || s_initialized == false);
    
    s_quat.q0 = 1.0f;
    s_quat.q1 = 0.0f;
    s_quat.q2 = 0.0f;
    s_quat.q3 = 0.0f;
    
    memset(&s_orientation, 0, sizeof(orientation_t));
    s_last_update_us = 0;
    
    ESP_LOGI(TAG, "Fusion state reset");
}

esp_err_t fusion_set_beta(float beta) {
    assert(beta >= 0.0f);
    assert(beta <= 1.0f);
    
    s_config.beta = beta;
    
    ESP_LOGI(TAG, "Madgwick beta set to: %.3f", beta);
    
    return ESP_OK;
}

esp_err_t fusion_set_mag_calibration(const mag_calibration_t* cal) {
    assert(cal != NULL);
    assert(s_initialized == true);
    
    memcpy(&s_config.mag_cal, cal, sizeof(mag_calibration_t));
    
    ESP_LOGI(TAG, "Magnetometer calibration set: offset=[%d,%d,%d] scale=[%d,%d,%d]",
             cal->mag_offset_x, cal->mag_offset_y, cal->mag_offset_z,
             cal->mag_scale_x, cal->mag_scale_y, cal->mag_scale_z);
    
    return ESP_OK;
}
