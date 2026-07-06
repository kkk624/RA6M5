#ifndef W25QXX_H
#define W25QXX_H

#include <stdint.h>
#include <stdbool.h>

#define W25Q_PAGE_SIZE      256
#define W25Q_SECTOR_SIZE    4096
#define W25Q_CHIP_SIZE      (8 * 1024 * 1024)   

typedef enum
{
    W25Q_OK = 0,
    W25Q_ERR_SPI,
    W25Q_ERR_ID,
} w25q_status_t;

w25q_status_t w25q_init(void);
uint32_t w25q_read_id(void);

void w25q_sector_erase(uint32_t addr);
void w25q_chip_erase(void);
void w25q_page_program(uint32_t addr, uint8_t *data, uint16_t len);
void w25q_read_data(uint32_t addr, uint8_t *data, uint32_t len);

void w25q_write_enable(void);
void w25q_write_disable(void);
void w25q_wait_busy(void);

typedef struct
{
    uint32_t timestamp;     
    float temperature;      
    uint8_t heart_rate;     
    uint8_t spo2;           
    uint8_t fall_flag;      
    uint8_t static_flag;    
} health_record_t;

#define HEALTH_RECORD_SIZE  sizeof(health_record_t)
#define HEALTH_RECORD_ADDR  0x001000    
#define HEALTH_RECORD_MAX   1000        

void w25q_save_record(health_record_t *record);
bool w25q_read_record(uint16_t index, health_record_t *record);
uint16_t w25q_get_record_count(void);
void w25q_clear_records(void);

#endif
