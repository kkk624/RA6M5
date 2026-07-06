#ifndef SOFT_I2C_H
#define SOFT_I2C_H

#include "hal_data.h"
#include <stdint.h>
#include <stdbool.h>

#define SOFT_I2C_SDA_PIN    BSP_IO_PORT_04_PIN_09
#define SOFT_I2C_SCL_PIN    BSP_IO_PORT_04_PIN_08

void soft_i2c_init(void);
void soft_i2c_start(void);
void soft_i2c_stop(void);
bool soft_i2c_write_byte(uint8_t data);
uint8_t soft_i2c_read_byte(bool ack);
bool soft_i2c_write_reg(uint8_t dev_addr, uint8_t reg_addr, uint8_t data);
bool soft_i2c_read_reg(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data);
bool soft_i2c_read_regs(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len);
bool soft_i2c_write_regs(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len);

#endif
