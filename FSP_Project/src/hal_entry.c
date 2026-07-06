#include "hal_data.h"
#include "soft_i2c.h"
#include "soft_spi.h"
#include "max30102.h"
#include "tmp117.h"
#include "mpu6050.h"
#include "ssd1306.h"
#include "w25qxx.h"
#include "buzzer.h"
#include "health_monitor.h"
#include <string.h>
#include <stdio.h>

#define UART_RX_BUF_SIZE    128
static volatile uint8_t  g_uart_rx_buf[UART_RX_BUF_SIZE];
static volatile uint32_t g_uart_rx_head = 0;
static volatile uint32_t g_uart_rx_tail = 0;

void uart9_callback(uart_callback_args_t *p_args)
{
    if (UART_EVENT_RX_CHAR == p_args->event)
    {
        uint32_t next = (g_uart_rx_head + 1) % UART_RX_BUF_SIZE;
        if (next != g_uart_rx_tail)
        {
            g_uart_rx_buf[g_uart_rx_head] = (uint8_t)p_args->data;
            g_uart_rx_head = next;
        }
    }
    (void)p_args;
}

static void uart_process_rx(void)
{
    uint32_t tail = g_uart_rx_tail;
    if (g_uart_rx_head == tail) return;

    uint8_t echo_buf[UART_RX_BUF_SIZE];
    uint32_t len = 0;

    while (g_uart_rx_head != tail && len < sizeof(echo_buf))
    {
        echo_buf[len++] = g_uart_rx_buf[tail];
        tail = (tail + 1) % UART_RX_BUF_SIZE;
    }
    g_uart_rx_tail = tail;

    if (len > 0)
    {
        g_uart9.p_api->write(g_uart9.p_ctrl, echo_buf, len);
    }
}

static void oled_show_status(void)
{
    health_data_t *data = health_monitor_get_data();

    ssd1306_clear();

    ssd1306_draw_string(30, 0, "HEALTH MONITOR");
    ssd1306_draw_hline(0, 8, 128);

    ssd1306_draw_string(0, 12, "TEMP:");
    ssd1306_draw_float(36, 12, data->temperature, 1);
    ssd1306_draw_string(78, 12, "C");

    ssd1306_draw_string(0, 22, "HR:");
    if (data->heart_rate > 0)
    {
        ssd1306_draw_num(24, 22, data->heart_rate);
        ssd1306_draw_string(42, 22, "BPM");
    }
    else
    {
        ssd1306_draw_string(24, 22, "--");
    }

    ssd1306_draw_string(70, 22, "SPO2:");
    if (data->spo2 > 0)
    {
        ssd1306_draw_num(106, 22, data->spo2);
        ssd1306_draw_string(120, 22, "%");
    }
    else
    {
        ssd1306_draw_string(106, 22, "--");
    }

    ssd1306_draw_string(0, 34, "FALL:");
    ssd1306_draw_string(36, 34, data->fall_detected ? "YES" : "NO");

    ssd1306_draw_string(70, 34, "STAT:");
    if (data->static_detected)
    {
        ssd1306_draw_num(106, 34, (int)data->static_time_sec);
        ssd1306_draw_string(120, 34, "S");
    }
    else
    {
        ssd1306_draw_string(106, 34, "NO");
    }

    ssd1306_draw_hline(0, 46, 128);
    if (data->alarm_active)
    {
        ssd1306_fill_rect(0, 48, 128, 16);
        ssd1306_draw_string(10, 52, data->alarm_msg);
    }
    else
    {
        ssd1306_draw_string(0, 52, "STATUS: NORMAL");
    }

    ssd1306_refresh();
}

static void uart_send_data(void)
{
    health_data_t *data = health_monitor_get_data();
    char buf[128];

    snprintf(buf, sizeof(buf),
        "T:%.1f HR:%d SPO2:%d F:%d S:%u A:%s\r\n",
        data->temperature,
        data->heart_rate,
        data->spo2,
        data->fall_detected ? 1 : 0,
        data->static_time_sec,
        data->alarm_msg);

    g_uart9.p_api->write(g_uart9.p_ctrl, (uint8_t *)buf, strlen(buf));
}

void hal_entry(void)
{
    fsp_err_t err;

    err = g_uart9.p_api->open(g_uart9.p_ctrl, g_uart9.p_cfg);
    if (FSP_SUCCESS != err)
    {
        while (1);
    }

    err = g_uart9.p_api->callbackSet(g_uart9.p_ctrl, uart9_callback, NULL, NULL);
    if (FSP_SUCCESS != err)
    {
        while (1);
    }

    g_uart9.p_api->write(g_uart9.p_ctrl,
        (uint8_t *)"Health Monitor Starting...\r\n", 28);

    soft_i2c_init();

    if (ssd1306_init() != SSD1306_OK)
    {
        g_uart9.p_api->write(g_uart9.p_ctrl,
            (uint8_t *)"OLED Init Failed\r\n", 18);
    }
    else
    {
        ssd1306_clear();
        ssd1306_draw_string(20, 28, "SYSTEM INIT...");
        ssd1306_refresh();
    }

    buzzer_init();
    buzzer_beep(100);

    if (max30102_init() != MAX30102_OK)
    {
        g_uart9.p_api->write(g_uart9.p_ctrl,
            (uint8_t *)"MAX30102 Init Failed\r\n", 22);
    }

    if (tmp117_init() != TMP117_OK)
    {
        g_uart9.p_api->write(g_uart9.p_ctrl,
            (uint8_t *)"TMP117 Init Failed\r\n", 20);
    }

    if (mpu6050_init() != MPU6050_OK)
    {
        g_uart9.p_api->write(g_uart9.p_ctrl,
            (uint8_t *)"MPU6050 Init Failed\r\n", 21);
    }

    if (w25q_init() != W25Q_OK)
    {
        g_uart9.p_api->write(g_uart9.p_ctrl,
            (uint8_t *)"W25Q Init Failed\r\n", 18);
    }

    health_monitor_init();

    g_uart9.p_api->write(g_uart9.p_ctrl,
        (uint8_t *)"System Ready\r\n", 14);

    ssd1306_clear();
    ssd1306_draw_string(30, 28, "SYSTEM READY");
    ssd1306_refresh();
    R_BSP_SoftwareDelay(1000, BSP_DELAY_UNITS_MILLISECONDS);

    uint32_t tick = 0;

    while (1)
    {
        R_BSP_SoftwareDelay(100, BSP_DELAY_UNITS_MILLISECONDS);
        tick += 100;

        uart_process_rx();

        health_monitor_process(tick);

        if (tick >= 1000)
        {
            tick = 0;
            oled_show_status();
            uart_send_data();
        }
    }
}