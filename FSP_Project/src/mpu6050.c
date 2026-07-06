#include "mpu6050.h"
#include "soft_i2c.h"
#include <math.h>

#define MPU6050_REG_PWR_MGMT_1  0x6B
#define MPU6050_REG_SMPLRT_DIV  0x19
#define MPU6050_REG_CONFIG      0x1A
#define MPU6050_REG_GYRO_CONFIG 0x1B
#define MPU6050_REG_ACCEL_CONFIG 0x1C
#define MPU6050_REG_INT_ENABLE  0x38
#define MPU6050_REG_ACCEL_XOUT_H 0x3B
#define MPU6050_REG_TEMP_OUT_H  0x41
#define MPU6050_REG_GYRO_XOUT_H 0x43
#define MPU6050_REG_WHO_AM_I    0x75

static float prev_accel_magnitude = 1.0f;
static uint32_t static_counter = 0;

mpu6050_status_t mpu6050_init(void)
{
    uint8_t who;
    if (!soft_i2c_read_reg(MPU6050_ADDR, MPU6050_REG_WHO_AM_I, &who))
    {
        return MPU6050_ERR_I2C;
    }
    if (who != 0x68 && who != 0x98)
    {
        return MPU6050_ERR_INIT;
    }

    soft_i2c_write_reg(MPU6050_ADDR, MPU6050_REG_PWR_MGMT_1, 0x00);
    R_BSP_SoftwareDelay(100, BSP_DELAY_UNITS_MILLISECONDS);

    soft_i2c_write_reg(MPU6050_ADDR, MPU6050_REG_SMPLRT_DIV, 0x09);

    soft_i2c_write_reg(MPU6050_ADDR, MPU6050_REG_CONFIG, 0x03);

    soft_i2c_write_reg(MPU6050_ADDR, MPU6050_REG_GYRO_CONFIG, 0x00);

    soft_i2c_write_reg(MPU6050_ADDR, MPU6050_REG_ACCEL_CONFIG, 0x00);

    return MPU6050_OK;
}

mpu6050_status_t mpu6050_read_raw(mpu6050_raw_t *raw)
{
    uint8_t data[14];
    if (!soft_i2c_read_regs(MPU6050_ADDR, MPU6050_REG_ACCEL_XOUT_H, data, 14))
    {
        return MPU6050_ERR_I2C;
    }

    raw->ax = (int16_t)((data[0] << 8) | data[1]);
    raw->ay = (int16_t)((data[2] << 8) | data[3]);
    raw->az = (int16_t)((data[4] << 8) | data[5]);
    
    raw->gx = (int16_t)((data[8] << 8) | data[9]);
    raw->gy = (int16_t)((data[10] << 8) | data[11]);
    raw->gz = (int16_t)((data[12] << 8) | data[13]);

    return MPU6050_OK;
}

void mpu6050_calc_angle(mpu6050_raw_t *raw, mpu6050_angle_t *angle)
{
    float ax = raw->ax / 16384.0f;
    float ay = raw->ay / 16384.0f;
    float az = raw->az / 16384.0f;

    angle->roll  = atan2f(ay, az) * 57.29578f;
    angle->pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * 57.29578f;
}

bool mpu6050_detect_fall(mpu6050_raw_t *raw)
{
    float ax = raw->ax / 16384.0f;
    float ay = raw->ay / 16384.0f;
    float az = raw->az / 16384.0f;

    float magnitude = sqrtf(ax * ax + ay * ay + az * az);

    float delta = magnitude - prev_accel_magnitude;
    prev_accel_magnitude = magnitude;

    if (fabsf(delta) > 1.5f)
    {
        return true;
    }

    return false;
}

bool mpu6050_detect_static(mpu6050_raw_t *raw)
{
    float ax = raw->ax / 16384.0f;
    float ay = raw->ay / 16384.0f;
    float az = raw->az / 16384.0f;

    float magnitude = sqrtf(ax * ax + ay * ay + az * az);

    if (fabsf(magnitude - 1.0f) < 0.15f)
    {
        static_counter++;
    }
    else
    {
        static_counter = 0;
    }

    if (static_counter > 3000)
    {
        return true;
    }

    return false;
}
