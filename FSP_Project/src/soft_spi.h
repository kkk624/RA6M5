#ifndef SOFT_SPI_H
#define SOFT_SPI_H

#include "hal_data.h"
#include <stdint.h>
#include <stdbool.h>

#define SOFT_SPI_SCK_PIN    BSP_IO_PORT_05_PIN_02
#define SOFT_SPI_MISO_PIN   BSP_IO_PORT_05_PIN_03
#define SOFT_SPI_MOSI_PIN   BSP_IO_PORT_05_PIN_04
#define SOFT_SPI_CS_PIN     BSP_IO_PORT_05_PIN_05

void soft_spi_init(void);
void soft_spi_cs_low(void);
void soft_spi_cs_high(void);
uint8_t soft_spi_transfer_byte(uint8_t data);
void soft_spi_transfer(uint8_t *tx, uint8_t *rx, uint32_t len);

#endif
