#include "soft_i2c.h"
#include "hal_data.h"

static void soft_i2c_delay_us(uint32_t us)
{
    volatile uint32_t count;
    
    count = us * 20;
    while (count--)
    {
        __NOP();
    }
}

static void sda_output(void)
{
    g_ioport.p_api->pinCfg(g_ioport.p_ctrl, SOFT_I2C_SDA_PIN,
        IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_DRIVE_MID);
}

static void sda_input(void)
{
    g_ioport.p_api->pinCfg(g_ioport.p_ctrl, SOFT_I2C_SDA_PIN,
        IOPORT_CFG_PORT_DIRECTION_INPUT);
}

static void sda_write(uint8_t level)
{
    g_ioport.p_api->pinWrite(g_ioport.p_ctrl, SOFT_I2C_SDA_PIN,
        level ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW);
}

static uint8_t sda_read(void)
{
    bsp_io_level_t level;
    g_ioport.p_api->pinRead(g_ioport.p_ctrl, SOFT_I2C_SDA_PIN, &level);
    return (level == BSP_IO_LEVEL_HIGH) ? 1 : 0;
}

static void scl_write(uint8_t level)
{
    g_ioport.p_api->pinWrite(g_ioport.p_ctrl, SOFT_I2C_SCL_PIN,
        level ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW);
}

void soft_i2c_init(void)
{
    
    g_ioport.p_api->pinCfg(g_ioport.p_ctrl, SOFT_I2C_SCL_PIN,
        IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_DRIVE_MID);
    
    sda_output();
    
    scl_write(1);
    sda_write(1);
    soft_i2c_delay_us(10);
}

void soft_i2c_start(void)
{
    sda_output();
    sda_write(1);
    scl_write(1);
    soft_i2c_delay_us(5);
    sda_write(0);
    soft_i2c_delay_us(5);
    scl_write(0);
    soft_i2c_delay_us(5);
}

void soft_i2c_stop(void)
{
    sda_output();
    sda_write(0);
    soft_i2c_delay_us(5);
    scl_write(1);
    soft_i2c_delay_us(5);
    sda_write(1);
    soft_i2c_delay_us(5);
}

bool soft_i2c_write_byte(uint8_t data)
{
    sda_output();
    for (int i = 7; i >= 0; i--)
    {
        sda_write((data >> i) & 0x01);
        soft_i2c_delay_us(2);
        scl_write(1);
        soft_i2c_delay_us(5);
        scl_write(0);
        soft_i2c_delay_us(5);
    }
    
    sda_write(1);
    sda_input();
    soft_i2c_delay_us(2);
    scl_write(1);
    soft_i2c_delay_us(5);
    uint8_t ack = sda_read();
    scl_write(0);
    soft_i2c_delay_us(5);
    sda_output();
    return (ack == 0);
}

uint8_t soft_i2c_read_byte(bool ack)
{
    uint8_t data = 0;
    sda_input();
    for (int i = 7; i >= 0; i--)
    {
        scl_write(1);
        soft_i2c_delay_us(5);
        data |= (sda_read() << i);
        scl_write(0);
        soft_i2c_delay_us(5);
    }
    sda_output();
    sda_write(ack ? 0 : 1);
    soft_i2c_delay_us(2);
    scl_write(1);
    soft_i2c_delay_us(5);
    scl_write(0);
    soft_i2c_delay_us(5);
    sda_write(1);
    return data;
}

bool soft_i2c_write_reg(uint8_t dev_addr, uint8_t reg_addr, uint8_t data)
{
    soft_i2c_start();
    if (!soft_i2c_write_byte((uint8_t)(dev_addr << 1))) { soft_i2c_stop(); return false; }
    if (!soft_i2c_write_byte(reg_addr))                { soft_i2c_stop(); return false; }
    if (!soft_i2c_write_byte(data))                    { soft_i2c_stop(); return false; }
    soft_i2c_stop();
    return true;
}

bool soft_i2c_read_reg(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data)
{
    soft_i2c_start();
    if (!soft_i2c_write_byte((uint8_t)(dev_addr << 1)))       { soft_i2c_stop(); return false; }
    if (!soft_i2c_write_byte(reg_addr))                       { soft_i2c_stop(); return false; }
    soft_i2c_start();
    if (!soft_i2c_write_byte((uint8_t)((dev_addr << 1) | 1))) { soft_i2c_stop(); return false; }
    *data = soft_i2c_read_byte(false);
    soft_i2c_stop();
    return true;
}

bool soft_i2c_read_regs(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len)
{
    soft_i2c_start();
    if (!soft_i2c_write_byte((uint8_t)(dev_addr << 1)))       { soft_i2c_stop(); return false; }
    if (!soft_i2c_write_byte(reg_addr))                       { soft_i2c_stop(); return false; }
    soft_i2c_start();
    if (!soft_i2c_write_byte((uint8_t)((dev_addr << 1) | 1))) { soft_i2c_stop(); return false; }
    for (uint16_t i = 0; i < len; i++)
    {
        data[i] = soft_i2c_read_byte(i < (len - 1));
    }
    soft_i2c_stop();
    return true;
}

bool soft_i2c_write_regs(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len)
{
    soft_i2c_start();
    if (!soft_i2c_write_byte((uint8_t)(dev_addr << 1))) { soft_i2c_stop(); return false; }
    if (!soft_i2c_write_byte(reg_addr))                { soft_i2c_stop(); return false; }
    for (uint16_t i = 0; i < len; i++)
    {
        if (!soft_i2c_write_byte(data[i])) { soft_i2c_stop(); return false; }
    }
    soft_i2c_stop();
    return true;
}
