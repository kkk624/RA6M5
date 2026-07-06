#ifndef HEALTH_MONITOR_H
#define HEALTH_MONITOR_H

#include <stdint.h>
#include <stdbool.h>
#include "max30102.h"
#include "tmp117.h"
#include "mpu6050.h"
#include "w25qxx.h"

#define HR_LOW_THRESHOLD        50
#define HR_HIGH_THRESHOLD       120
#define SPO2_LOW_THRESHOLD      90
#define TEMP_HIGH_THRESHOLD     37.5f
#define TEMP_LOW_THRESHOLD      35.0f
#define STATIC_TIME_THRESHOLD   300     

typedef struct
{
    float temperature;
    uint8_t heart_rate;
    uint8_t spo2;
    bool fall_detected;
    bool static_detected;
    uint32_t static_time_sec;
    bool alarm_active;
    char alarm_msg[32];
} health_data_t;

void health_monitor_init(void);
void health_monitor_process(uint32_t tick_ms);
health_data_t *health_monitor_get_data(void);

#endif
