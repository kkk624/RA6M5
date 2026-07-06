#ifndef MPU6050_H
#define MPU6050_H

#include <stdint.h>
#include <stdbool.h>

#define MPU6050_ADDR        0x68

typedef struct
{
    int16_t ax, ay, az;
    int16_t gx, gy, gz;
} mpu6050_raw_t;

typedef struct
{
    float roll;
    float pitch;
} mpu6050_angle_t;

typedef enum
{
    MPU6050_OK = 0,
    MPU6050_ERR_I2C,
    MPU6050_ERR_INIT,
} mpu6050_status_t;

mpu6050_status_t mpu6050_init(void);
mpu6050_status_t mpu6050_read_raw(mpu6050_raw_t *raw);
void mpu6050_calc_angle(mpu6050_raw_t *raw, mpu6050_angle_t *angle);

bool mpu6050_detect_fall(mpu6050_raw_t *raw);

bool mpu6050_detect_static(mpu6050_raw_t *raw);

#endif
