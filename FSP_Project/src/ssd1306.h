#ifndef SSD1306_H
#define SSD1306_H

#include <stdint.h>
#include <stdbool.h>

#define SSD1306_ADDR        0x3C
#define SSD1306_WIDTH       128
#define SSD1306_HEIGHT      64

typedef enum
{
    SSD1306_OK = 0,
    SSD1306_ERR_I2C,
} ssd1306_status_t;

ssd1306_status_t ssd1306_init(void);
void ssd1306_clear(void);
void ssd1306_refresh(void);
void ssd1306_draw_pixel(uint8_t x, uint8_t y, uint8_t color);
void ssd1306_draw_char(uint8_t x, uint8_t y, char c);
void ssd1306_draw_string(uint8_t x, uint8_t y, const char *str);
void ssd1306_draw_num(uint8_t x, uint8_t y, int num);
void ssd1306_draw_float(uint8_t x, uint8_t y, float num, uint8_t decimals);
void ssd1306_draw_hline(uint8_t x, uint8_t y, uint8_t len);
void ssd1306_draw_vline(uint8_t x, uint8_t y, uint8_t len);
void ssd1306_draw_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void ssd1306_fill_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void ssd1306_draw_bitmap(uint8_t x, uint8_t y, const uint8_t *bitmap, uint8_t w, uint8_t h);

#endif
