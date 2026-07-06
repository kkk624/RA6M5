#ifndef ESP_CONNECT_H
#define ESP_CONNECT_H

#define ESP_UART_PORT       UART_NUM_1   
#define ESP_UART_TX_PIN     43
#define ESP_UART_RX_PIN     44
#define ESP_UART_BAUD_RATE  115200

void esp_connect_init(void);
void esp_connect_send_data(const char *data, int len);

void esp_connect_cloud_init(void);

#endif
