#include "max30102.h"
#include "soft_i2c.h"

#define REG_INTR_STATUS_1   0x00
#define REG_INTR_STATUS_2   0x01
#define REG_INTR_ENABLE_1   0x02
#define REG_INTR_ENABLE_2   0x03
#define REG_FIFO_WR_PTR     0x04
#define REG_OVF_COUNTER     0x05
#define REG_FIFO_RD_PTR     0x06
#define REG_FIFO_DATA       0x07
#define REG_FIFO_CONFIG     0x08
#define REG_MODE_CONFIG     0x09
#define REG_SPO2_CONFIG     0x0A
#define REG_LED1_PA         0x0C
#define REG_LED2_PA         0x0D
#define REG_MULTI_LED       0x11
#define REG_TEMP_INTR       0x1F
#define REG_TEMP_FRAC       0x20
#define REG_TEMP_CONFIG     0x21
#define REG_REV_ID          0xFE
#define REG_PART_ID         0xFF

max30102_status_t max30102_init(void)
{
    uint8_t id = 0;
    if (!soft_i2c_read_reg(MAX30102_ADDR, REG_PART_ID, &id))
    {
        return MAX30102_ERR_I2C;
    }
    if (id != 0x15)
    {
        return MAX30102_ERR_INIT;
    }

    soft_i2c_write_reg(MAX30102_ADDR, REG_MODE_CONFIG, 0x40);
    R_BSP_SoftwareDelay(100, BSP_DELAY_UNITS_MILLISECONDS);

    soft_i2c_write_reg(MAX30102_ADDR, REG_FIFO_CONFIG, 0x50);

    soft_i2c_write_reg(MAX30102_ADDR, REG_SPO2_CONFIG, 0x63);

    soft_i2c_write_reg(MAX30102_ADDR, REG_LED1_PA, 0x1F);
    soft_i2c_write_reg(MAX30102_ADDR, REG_LED2_PA, 0x1F);

    soft_i2c_write_reg(MAX30102_ADDR, REG_INTR_ENABLE_1, 0x40);
    soft_i2c_write_reg(MAX30102_ADDR, REG_INTR_ENABLE_2, 0x00);

    soft_i2c_write_reg(MAX30102_ADDR, REG_MODE_CONFIG, 0x03);

    soft_i2c_write_reg(MAX30102_ADDR, REG_FIFO_WR_PTR, 0x00);
    soft_i2c_write_reg(MAX30102_ADDR, REG_OVF_COUNTER, 0x00);
    soft_i2c_write_reg(MAX30102_ADDR, REG_FIFO_RD_PTR, 0x00);

    return MAX30102_OK;
}

max30102_status_t max30102_read_fifo(max30102_sample_t *sample)
{
    uint8_t data[6];
    if (!soft_i2c_read_regs(MAX30102_ADDR, REG_FIFO_DATA, data, 6))
    {
        return MAX30102_ERR_I2C;
    }
    sample->ir  = ((uint32_t)data[0] << 16) | ((uint32_t)data[1] << 8) | data[2];
    sample->red = ((uint32_t)data[3] << 16) | ((uint32_t)data[4] << 8) | data[5];
    sample->ir  &= 0x3FFFF;
    sample->red &= 0x3FFFF;
    return MAX30102_OK;
}

void max30102_shutdown(void)
{
    soft_i2c_write_reg(MAX30102_ADDR, REG_MODE_CONFIG, 0x80);
}

uint8_t max30102_calc_heart_rate(max30102_sample_t *samples, uint8_t count)
{
    if (count < 10) return 0;

    uint32_t peak_interval_sum = 0;
    uint8_t peak_count = 0;
    uint8_t last_peak_idx = 0;
    uint32_t threshold = 50000;

    for (uint8_t i = 2; i < count - 2; i++)
    {
        if (samples[i].ir > threshold &&
            samples[i].ir > samples[i-1].ir &&
            samples[i].ir > samples[i-2].ir &&
            samples[i].ir > samples[i+1].ir &&
            samples[i].ir > samples[i+2].ir)
        {
            if (last_peak_idx > 0)
            {
                peak_interval_sum += (i - last_peak_idx);
                peak_count++;
            }
            last_peak_idx = i;
        }
    }

    if (peak_count < 2) return 0;

    uint32_t avg_interval = peak_interval_sum / peak_count;
    if (avg_interval == 0) return 0;
    uint16_t hr = (100 * 60) / avg_interval;
    if (hr < 40 || hr > 200) return 0;
    return (uint8_t)hr;
}

uint8_t max30102_calc_spo2(max30102_sample_t *samples, uint8_t count)
{
    if (count < 10) return 0;

    uint32_t ir_max = 0, ir_min = 0xFFFFFFFF;
    uint32_t red_max = 0, red_min = 0xFFFFFFFF;
    uint32_t ir_sum = 0, red_sum = 0;

    for (uint8_t i = 0; i < count; i++)
    {
        if (samples[i].ir > ir_max) ir_max = samples[i].ir;
        if (samples[i].ir < ir_min) ir_min = samples[i].ir;
        if (samples[i].red > red_max) red_max = samples[i].red;
        if (samples[i].red < red_min) red_min = samples[i].red;
        ir_sum += samples[i].ir;
        red_sum += samples[i].red;
    }

    uint32_t ir_dc = ir_sum / count;
    uint32_t red_dc = red_sum / count;
    uint32_t ir_ac = (ir_max > ir_min) ? (ir_max - ir_min) : 0;
    uint32_t red_ac = (red_max > red_min) ? (red_max - red_min) : 0;

    if (ir_dc == 0 || red_dc == 0) return 0;

    float ratio = ((float)red_ac / (float)red_dc) / ((float)ir_ac / (float)ir_dc);
    float spo2 = 110.0f - 25.0f * ratio;

    if (spo2 > 100.0f) spo2 = 100.0f;
    if (spo2 < 70.0f) spo2 = 70.0f;

    return (uint8_t)spo2;
}
