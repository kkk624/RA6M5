#include "w25qxx.h"
#include "soft_spi.h"
#include <string.h>

#define W25X_WRITE_ENABLE       0x06
#define W25X_WRITE_DISABLE      0x04
#define W25X_READ_STATUS_REG    0x05
#define W25X_READ_DATA          0x03
#define W25X_FAST_READ          0x0B
#define W25X_PAGE_PROGRAM       0x02
#define W25X_SECTOR_ERASE       0x20
#define W25X_BLOCK_ERASE_32K    0x52
#define W25X_BLOCK_ERASE_64K    0xD8
#define W25X_CHIP_ERASE         0xC7
#define W25X_POWER_DOWN         0xB9
#define W25X_RELEASE_PD         0xAB
#define W25X_JEDEC_ID           0x9F

#define RECORD_COUNT_ADDR       0x000000

static uint16_t record_count = 0;

w25q_status_t w25q_init(void)
{
    soft_spi_init();
    soft_spi_cs_high();

    uint32_t id = w25q_read_id();
    if (id == 0 || id == 0xFFFFFF)
    {
        return W25Q_ERR_ID;
    }

    uint8_t cnt_buf[2];
    w25q_read_data(RECORD_COUNT_ADDR, cnt_buf, 2);
    record_count = (uint16_t)(((uint16_t)cnt_buf[0] << 8) | cnt_buf[1]);
    if (record_count > HEALTH_RECORD_MAX)
    {
        record_count = 0;
    }

    return W25Q_OK;
}

uint32_t w25q_read_id(void)
{
    uint8_t tx[4] = {W25X_JEDEC_ID, 0xFF, 0xFF, 0xFF};
    uint8_t rx[4];
    soft_spi_cs_low();
    soft_spi_transfer(tx, rx, 4);
    soft_spi_cs_high();
    return ((uint32_t)rx[1] << 16) | ((uint32_t)rx[2] << 8) | rx[3];
}

void w25q_write_enable(void)
{
    soft_spi_cs_low();
    soft_spi_transfer_byte(W25X_WRITE_ENABLE);
    soft_spi_cs_high();
}

void w25q_write_disable(void)
{
    soft_spi_cs_low();
    soft_spi_transfer_byte(W25X_WRITE_DISABLE);
    soft_spi_cs_high();
}

void w25q_wait_busy(void)
{
    uint8_t status;
    do {
        soft_spi_cs_low();
        soft_spi_transfer_byte(W25X_READ_STATUS_REG);
        status = soft_spi_transfer_byte(0xFF);
        soft_spi_cs_high();
    } while (status & 0x01);
}

void w25q_sector_erase(uint32_t addr)
{
    w25q_write_enable();
    soft_spi_cs_low();
    soft_spi_transfer_byte(W25X_SECTOR_ERASE);
    soft_spi_transfer_byte((addr >> 16) & 0xFF);
    soft_spi_transfer_byte((addr >> 8) & 0xFF);
    soft_spi_transfer_byte(addr & 0xFF);
    soft_spi_cs_high();
    w25q_wait_busy();
}

void w25q_chip_erase(void)
{
    w25q_write_enable();
    soft_spi_cs_low();
    soft_spi_transfer_byte(W25X_CHIP_ERASE);
    soft_spi_cs_high();
    w25q_wait_busy();
}

void w25q_page_program(uint32_t addr, uint8_t *data, uint16_t len)
{
    if (len > W25Q_PAGE_SIZE) len = W25Q_PAGE_SIZE;
    w25q_write_enable();
    soft_spi_cs_low();
    soft_spi_transfer_byte(W25X_PAGE_PROGRAM);
    soft_spi_transfer_byte((addr >> 16) & 0xFF);
    soft_spi_transfer_byte((addr >> 8) & 0xFF);
    soft_spi_transfer_byte(addr & 0xFF);
    for (uint16_t i = 0; i < len; i++)
    {
        soft_spi_transfer_byte(data[i]);
    }
    soft_spi_cs_high();
    w25q_wait_busy();
}

void w25q_read_data(uint32_t addr, uint8_t *data, uint32_t len)
{
    soft_spi_cs_low();
    soft_spi_transfer_byte(W25X_READ_DATA);
    soft_spi_transfer_byte((addr >> 16) & 0xFF);
    soft_spi_transfer_byte((addr >> 8) & 0xFF);
    soft_spi_transfer_byte(addr & 0xFF);
    for (uint32_t i = 0; i < len; i++)
    {
        data[i] = soft_spi_transfer_byte(0xFF);
    }
    soft_spi_cs_high();
}

void w25q_save_record(health_record_t *record)
{
    if (record_count >= HEALTH_RECORD_MAX)
    {
        
        record_count = 0;
    }

    uint32_t addr = HEALTH_RECORD_ADDR + record_count * HEALTH_RECORD_SIZE;

    if ((addr % W25Q_SECTOR_SIZE) == 0)
    {
        w25q_sector_erase(addr);
    }

    w25q_page_program(addr, (uint8_t *)record, HEALTH_RECORD_SIZE);
    record_count++;

    uint8_t cnt_buf[2] = {(record_count >> 8) & 0xFF, record_count & 0xFF};
    w25q_page_program(RECORD_COUNT_ADDR, cnt_buf, 2);
}

bool w25q_read_record(uint16_t index, health_record_t *record)
{
    if (index >= record_count) return false;
    uint32_t addr = HEALTH_RECORD_ADDR + index * HEALTH_RECORD_SIZE;
    w25q_read_data(addr, (uint8_t *)record, HEALTH_RECORD_SIZE);
    return true;
}

uint16_t w25q_get_record_count(void)
{
    return record_count;
}

void w25q_clear_records(void)
{
    record_count = 0;
    uint8_t cnt_buf[2] = {0, 0};
    w25q_page_program(RECORD_COUNT_ADDR, cnt_buf, 2);
}
