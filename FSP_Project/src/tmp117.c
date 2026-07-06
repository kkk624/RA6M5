#include "tmp117.h"
#include "soft_i2c.h"

#define TMP117_REG_TEMP     0x00
#define TMP117_REG_CONFIG   0x01
#define TMP117_REG_HIGH_LIM 0x02
#define TMP117_REG_LOW_LIM  0x03
#define TMP117_REG_EEPROM   0x04
#define TMP117_REG_EEPROM1  0x05
#define TMP117_REG_EEPROM2  0x06
#define TMP117_REG_EEPROM3  0x07
#define TMP117_REG_TEMP_OFF 0x08
#define TMP117_REG_ID       0x0F

tmp117_status_t tmp117_init(void)
{
    uint8_t id[2];
    if (!soft_i2c_read_regs(TMP117_ADDR, TMP117_REG_ID, id, 2))
    {
        return TMP117_ERR_I2C;
    }
    
    uint16_t dev_id = (uint16_t)(((uint16_t)id[0] << 8) | id[1]);
    if (dev_id != 0x0117)
    {
        
    }

    uint8_t cfg[2] = {0x02, 0x20};
    soft_i2c_write_regs(TMP117_ADDR, TMP117_REG_CONFIG, cfg, 2);

    R_BSP_SoftwareDelay(16, BSP_DELAY_UNITS_MILLISECONDS);

    return TMP117_OK;
}

float tmp117_read_temperature(void)
{
    uint8_t temp[2];
    if (!soft_i2c_read_regs(TMP117_ADDR, TMP117_REG_TEMP, temp, 2))
    {
        return -999.0f;
    }

    int16_t raw = (int16_t)(((int16_t)temp[0] << 8) | temp[1]);
    
    float temperature = raw * 0.0078125f;
    return temperature;
}
