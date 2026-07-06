#ifndef TMP117_H
#define TMP117_H

#include <stdint.h>
#include <stdbool.h>

#define TMP117_ADDR         0x48

typedef enum
{
    TMP117_OK = 0,
    TMP117_ERR_I2C,
    TMP117_ERR_INIT,
} tmp117_status_t;

tmp117_status_t tmp117_init(void);
float tmp117_read_temperature(void);

#endif
