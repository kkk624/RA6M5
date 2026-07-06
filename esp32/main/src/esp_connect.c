#include "esp_connect.h"
#include "huawei_iot.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "esp_log.h"

static const char *TAG = "UART1_RA6M5";

#define RX_BUF_SIZE     256
static uint8_t s_rx_buf[RX_BUF_SIZE];
static uint16_t s_rx_len = 0;

static health_data_t s_health_data = {
    .temperature = 0.0f,
    .heart_rate  = 0,
    .spo2        = 0,
    .fall_detected = 0,
    .static_time = 0,
    .alarm_msg   = {0}
};

static uint32_t s_last_parse_tick = 0;

static bool parse_health_data(const char *line, health_data_t *out)
{
    if (line == NULL || strlen(line) < 10) {
        return false;
    }

    const char *p;

    p = strstr(line, "T:");
    if (p) {
        out->temperature = strtof(p + 2, NULL);
    }

    p = strstr(line, "HR:");
    if (p) {
        out->heart_rate = (int)strtol(p + 3, NULL, 10);
    }

    p = strstr(line, "SPO2:");
    if (p) {
        out->spo2 = (int)strtol(p + 5, NULL, 10);
    }

    p = strstr(line, "F:");
    if (p) {
        out->fall_detected = (int)strtol(p + 2, NULL, 10);
    }

    p = strstr(line, " S:");
    if (p) {
        out->static_time = (int)strtol(p + 3, NULL, 10);
    }

    p = strstr(line, "A:");
    if (p) {

        const char *end = p + 2;
        while (*end && *end != '\r' && *end != '\n' && (end - p - 2) < 31) {
            end++;
        }
        size_t msg_len = end - p - 2;
        if (msg_len > 0) {
            memcpy(out->alarm_msg, p + 2, msg_len);
            out->alarm_msg[msg_len] = '\0';
        }
    }

    return true;
}

static void uart_rx_task(void *pvParameters)
{
    uint8_t temp_buf[128];

    while (1) {
        int len = uart_read_bytes(ESP_UART_PORT, temp_buf, sizeof(temp_buf) - 1,
                                  pdMS_TO_TICKS(100));
        if (len > 0) {
            temp_buf[len] = '\0';

            if (s_rx_len + len < RX_BUF_SIZE - 1) {
                memcpy(&s_rx_buf[s_rx_len], temp_buf, len);
                s_rx_len += len;
                s_rx_buf[s_rx_len] = '\0';
            } else {

                s_rx_len = 0;
                s_rx_buf[0] = '\0';
            }

            ESP_LOGI(TAG, "[RX] recv %d bytes", len);

            char *line_end;
            while ((line_end = strstr((char *)s_rx_buf, "\r\n")) != NULL) {
                *line_end = '\0';  

                ESP_LOGI(TAG, "[RA6M5] %s", s_rx_buf);

                if (parse_health_data((char *)s_rx_buf, &s_health_data)) {
                    s_last_parse_tick = xTaskGetTickCount();
                    ESP_LOGI(TAG, "Parsed: T=%.1f HR=%d SPO2=%d F=%d S=%d A=%s",
                             s_health_data.temperature,
                             s_health_data.heart_rate,
                             s_health_data.spo2,
                             s_health_data.fall_detected,
                             s_health_data.static_time,
                             s_health_data.alarm_msg);
                }

                size_t processed = line_end - (char *)s_rx_buf + 2;
                size_t remaining = s_rx_len - processed;
                if (remaining > 0) {
                    memmove(s_rx_buf, &s_rx_buf[processed], remaining);
                    s_rx_len = remaining;
                } else {
                    s_rx_len = 0;
                }
                s_rx_buf[s_rx_len] = '\0';
            }

            if (s_rx_len > 200) {
                size_t keep = 100;
                memmove(s_rx_buf, &s_rx_buf[s_rx_len - keep], keep);
                s_rx_len = keep;
                s_rx_buf[s_rx_len] = '\0';
            }
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

static void cloud_upload_task(void *pvParameters)
{

    ESP_LOGI(TAG, "Cloud upload task started, waiting for network...");

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(5000));  

        if (!huawei_iot_is_connected()) {
            ESP_LOGW(TAG, "Huawei Cloud not connected, skip upload");
            continue;
        }

        uint32_t now = xTaskGetTickCount();
        if ((now - s_last_parse_tick) > pdMS_TO_TICKS(30000)) {
            ESP_LOGW(TAG, "No fresh data from RA6M5, skip upload");
            continue;
        }

        if (huawei_iot_report_health(&s_health_data)) {
            ESP_LOGI(TAG, "Health data uploaded to Huawei Cloud");
        } else {
            ESP_LOGE(TAG, "Failed to upload health data");
        }
    }
}

void esp_connect_init(void)
{
    ESP_LOGI(TAG, "=== UART1 init, TX=GPIO%d RX=GPIO%d, baud=%d ===",
             ESP_UART_TX_PIN, ESP_UART_RX_PIN, ESP_UART_BAUD_RATE);

    uart_config_t uart_config = {
        .baud_rate = ESP_UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(uart_param_config(ESP_UART_PORT, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(ESP_UART_PORT, ESP_UART_TX_PIN, ESP_UART_RX_PIN,
                                  UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_driver_install(ESP_UART_PORT, 2048, 2048, 0, NULL, 0));

    xTaskCreate(uart_rx_task, "uart_rx_task", 4096, NULL, 5, NULL);

    ESP_LOGI(TAG, "=== UART1 init done ===");
}

void esp_connect_cloud_init(void)
{
    ESP_LOGI(TAG, "Initializing Huawei Cloud IoT...");

    huawei_iot_init();

    xTaskCreate(cloud_upload_task, "cloud_upload", 8192, NULL, 4, NULL);

    ESP_LOGI(TAG, "Huawei Cloud IoT init done");
}

void esp_connect_send_data(const char *data, int len)
{
    int sent = uart_write_bytes(ESP_UART_PORT, data, len);
    ESP_LOGI(TAG, "[TX] sent %d bytes", sent);
}
