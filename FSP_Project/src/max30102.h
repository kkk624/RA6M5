#ifndef MAX30102_H
#define MAX30102_H

#include <stdint.h>
#include <stdbool.h>

#define MAX30102_ADDR       0x57

typedef enum
{
    MAX30102_OK = 0,
    MAX30102_ERR_I2C,
    MAX30102_ERR_INIT,
} max30102_status_t;

typedef struct
{
    uint32_t ir;
    uint32_t red;
} max30102_sample_t;

max30102_status_t max30102_init(void);
max30102_status_t max30102_read_fifo(max30102_sample_t *sample);
void max30102_shutdown(void);

uint8_t max30102_calc_heart_rate(max30102_sample_t *samples, uint8_t count);

uint8_t max30102_calc_spo2(max30102_sample_t *samples, uint8_t count);

#endif
