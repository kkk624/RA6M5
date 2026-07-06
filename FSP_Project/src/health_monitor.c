#include "health_monitor.h"
#include "buzzer.h"
#include "ssd1306.h"
#include "w25qxx.h"
#include <string.h>
#include <stdio.h>

static health_data_t g_health_data;
static uint32_t g_last_save_tick = 0;
static uint32_t g_static_start_tick = 0;
static max30102_sample_t g_max30102_samples[100];
static uint8_t g_sample_index = 0;

static void health_monitor_check_alarm(void);
static void health_monitor_save_to_flash(uint32_t tick_ms);

void health_monitor_init(void)
{
    memset(&g_health_data, 0, sizeof(g_health_data));
    g_health_data.temperature = 36.5f;
    g_health_data.heart_rate = 75;
    g_health_data.spo2 = 98;
}

void health_monitor_process(uint32_t tick_ms)
{
    
    float temp = tmp117_read_temperature();
    if (temp > -100.0f)
    {
        g_health_data.temperature = temp;
    }

    max30102_sample_t sample;
    if (max30102_read_fifo(&sample) == MAX30102_OK)
    {
        g_max30102_samples[g_sample_index++] = sample;
        if (g_sample_index >= 100)
        {
            g_health_data.heart_rate = max30102_calc_heart_rate(g_max30102_samples, 100);
            g_health_data.spo2 = max30102_calc_spo2(g_max30102_samples, 100);
            g_sample_index = 0;
        }
    }

    mpu6050_raw_t mpu_raw;
    if (mpu6050_read_raw(&mpu_raw) == MPU6050_OK)
    {
        
        if (mpu6050_detect_fall(&mpu_raw))
        {
            g_health_data.fall_detected = true;
        }

        if (mpu6050_detect_static(&mpu_raw))
        {
            if (!g_health_data.static_detected)
            {
                g_static_start_tick = tick_ms;
            }
            g_health_data.static_detected = true;
            uint32_t elapsed = (tick_ms > g_static_start_tick) ?
                               (tick_ms - g_static_start_tick) : 0;
            g_health_data.static_time_sec = elapsed / 1000;
        }
        else
        {
            g_health_data.static_detected = false;
            g_health_data.static_time_sec = 0;
        }
    }

    if (tick_ms % 1000 == 0)
    {
        health_monitor_check_alarm();
        health_monitor_save_to_flash(tick_ms);
    }
}

health_data_t *health_monitor_get_data(void)
{
    return &g_health_data;
}

static void health_monitor_check_alarm(void)
{
    g_health_data.alarm_active = false;
    strcpy(g_health_data.alarm_msg, "OK");

    if (g_health_data.heart_rate > 0 &&
        (g_health_data.heart_rate < HR_LOW_THRESHOLD ||
         g_health_data.heart_rate > HR_HIGH_THRESHOLD))
    {
        g_health_data.alarm_active = true;
        strcpy(g_health_data.alarm_msg, "HR ALARM!");
        buzzer_alarm(3, 200, 100);
    }

    if (g_health_data.spo2 > 0 && g_health_data.spo2 < SPO2_LOW_THRESHOLD)
    {
        g_health_data.alarm_active = true;
        strcpy(g_health_data.alarm_msg, "SPO2 LOW!");
        buzzer_alarm(3, 200, 100);
    }

    if (g_health_data.temperature > TEMP_HIGH_THRESHOLD)
    {
        g_health_data.alarm_active = true;
        strcpy(g_health_data.alarm_msg, "FEVER!");
        buzzer_alarm(3, 200, 100);
    }
    else if (g_health_data.temperature < TEMP_LOW_THRESHOLD &&
             g_health_data.temperature > -100.0f)
    {
        g_health_data.alarm_active = true;
        strcpy(g_health_data.alarm_msg, "HYPOTHERMIA!");
        buzzer_alarm(3, 200, 100);
    }

    if (g_health_data.fall_detected)
    {
        g_health_data.alarm_active = true;
        strcpy(g_health_data.alarm_msg, "FALL DETECTED!");
        buzzer_alarm(5, 300, 200);
        g_health_data.fall_detected = false;
    }

    if (g_health_data.static_detected &&
        g_health_data.static_time_sec > STATIC_TIME_THRESHOLD)
    {
        g_health_data.alarm_active = true;
        strcpy(g_health_data.alarm_msg, "STATIC ALARM!");
        buzzer_alarm(2, 500, 500);
    }
}

static void health_monitor_save_to_flash(uint32_t tick_ms)
{
    if (tick_ms - g_last_save_tick >= 60000 || g_last_save_tick == 0)
    {
        health_record_t record;
        record.timestamp = tick_ms / 1000;
        record.temperature = g_health_data.temperature;
        record.heart_rate = g_health_data.heart_rate;
        record.spo2 = g_health_data.spo2;
        record.fall_flag = g_health_data.fall_detected ? 1 : 0;
        record.static_flag = g_health_data.static_detected ? 1 : 0;
        w25q_save_record(&record);
        g_last_save_tick = tick_ms;
    }
}