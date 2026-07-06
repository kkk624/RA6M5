#include "ssd1306.h"
#include "soft_i2c.h"
#include "oled_font.h"
#include <string.h>

#define SSD1306_CMD_SET_CONTRAST    0x81
#define SSD1306_CMD_DISPLAY_ON      0xAF
#define SSD1306_CMD_DISPLAY_OFF     0xAE
#define SSD1306_CMD_SET_ADDR_MODE   0x20
#define SSD1306_CMD_SET_COL_ADDR    0x21
#define SSD1306_CMD_SET_PAGE_ADDR   0x22
#define SSD1306_CMD_SET_START_LINE  0x40
#define SSD1306_CMD_SET_SEGMENT_REMAP 0xA1
#define SSD1306_CMD_SET_MUX_RATIO   0xA8
#define SSD1306_CMD_SET_COM_SCAN_DIR 0xC8
#define SSD1306_CMD_SET_DISPLAY_OFFSET 0xD3
#define SSD1306_CMD_SET_COM_PINS    0xDA
#define SSD1306_CMD_SET_CLK_DIV     0xD5
#define SSD1306_CMD_SET_PRECHARGE   0xD9
#define SSD1306_CMD_SET_VCOMH       0xDB
#define SSD1306_CMD_SET_CHARGE_PUMP 0x8D
#define SSD1306_CMD_ENTIRE_DISPLAY_ON 0xA4

static uint8_t ssd1306_buffer[SSD1306_WIDTH * SSD1306_HEIGHT / 8];

static void ssd1306_write_cmd(uint8_t cmd)
{
    soft_i2c_write_regs(SSD1306_ADDR, 0x00, &cmd, 1);
}

ssd1306_status_t ssd1306_init(void)
{
    
    ssd1306_write_cmd(SSD1306_CMD_DISPLAY_OFF);
    ssd1306_write_cmd(SSD1306_CMD_SET_MUX_RATIO);
    ssd1306_write_cmd(0x3F);
    ssd1306_write_cmd(SSD1306_CMD_SET_DISPLAY_OFFSET);
    ssd1306_write_cmd(0x00);
    ssd1306_write_cmd(SSD1306_CMD_SET_START_LINE | 0x00);
    ssd1306_write_cmd(SSD1306_CMD_SET_SEGMENT_REMAP);
    ssd1306_write_cmd(SSD1306_CMD_SET_COM_SCAN_DIR);
    ssd1306_write_cmd(SSD1306_CMD_SET_COM_PINS);
    ssd1306_write_cmd(0x12);
    ssd1306_write_cmd(SSD1306_CMD_SET_CONTRAST);
    ssd1306_write_cmd(0x7F);
    ssd1306_write_cmd(SSD1306_CMD_ENTIRE_DISPLAY_ON);
    ssd1306_write_cmd(SSD1306_CMD_SET_CLK_DIV);
    ssd1306_write_cmd(0x80);
    ssd1306_write_cmd(SSD1306_CMD_SET_PRECHARGE);
    ssd1306_write_cmd(0xF1);
    ssd1306_write_cmd(SSD1306_CMD_SET_VCOMH);
    ssd1306_write_cmd(0x30);
    ssd1306_write_cmd(SSD1306_CMD_SET_CHARGE_PUMP);
    ssd1306_write_cmd(0x14);
    ssd1306_write_cmd(SSD1306_CMD_SET_ADDR_MODE);
    ssd1306_write_cmd(0x00);
    ssd1306_write_cmd(SSD1306_CMD_DISPLAY_ON);

    ssd1306_clear();
    ssd1306_refresh();
    return SSD1306_OK;
}

void ssd1306_clear(void)
{
    memset(ssd1306_buffer, 0x00, sizeof(ssd1306_buffer));
}

void ssd1306_refresh(void)
{
    ssd1306_write_cmd(SSD1306_CMD_SET_COL_ADDR);
    ssd1306_write_cmd(0x00);
    ssd1306_write_cmd(0x7F);
    ssd1306_write_cmd(SSD1306_CMD_SET_PAGE_ADDR);
    ssd1306_write_cmd(0x00);
    ssd1306_write_cmd(0x07);

    for (uint8_t i = 0; i < 8; i++)
    {
        soft_i2c_write_regs(SSD1306_ADDR, 0x40,
            &ssd1306_buffer[SSD1306_WIDTH * i], SSD1306_WIDTH);
    }
}

void ssd1306_draw_pixel(uint8_t x, uint8_t y, uint8_t color)
{
    if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) return;
    if (color)
    {
        ssd1306_buffer[x + (y / 8) * SSD1306_WIDTH] |= (1 << (y % 8));
    }
    else
    {
        ssd1306_buffer[x + (y / 8) * SSD1306_WIDTH] &= ~(1 << (y % 8));
    }
}

void ssd1306_draw_char(uint8_t x, uint8_t y, char c)
{
    if (x + 6 > SSD1306_WIDTH || y + 8 > SSD1306_HEIGHT) return;
    if (c < 32 || c > 90) c = 32;

    uint8_t idx = (c - 32) * 6;
    for (uint8_t i = 0; i < 6; i++)
    {
        uint8_t line = oled_font6x8[idx + i];
        for (uint8_t j = 0; j < 8; j++)
        {
            if (line & (1 << j))
            {
                ssd1306_draw_pixel(x + i, y + j, 1);
            }
        }
    }
}

void ssd1306_draw_string(uint8_t x, uint8_t y, const char *str)
{
    while (*str)
    {
        ssd1306_draw_char(x, y, *str++);
        x += 6;
        if (x + 6 > SSD1306_WIDTH)
        {
            x = 0;
            y += 8;
        }
    }
}

void ssd1306_draw_num(uint8_t x, uint8_t y, int num)
{
    char buf[12];
    int i = 0;
    if (num < 0)
    {
        ssd1306_draw_char(x, y, '-');
        x += 6;
        num = -num;
    }
    if (num == 0)
    {
        ssd1306_draw_char(x, y, '0');
        return;
    }
    while (num > 0)
    {
        buf[i++] = (char)('0' + (num % 10));
        num /= 10;
    }
    while (i > 0)
    {
        ssd1306_draw_char(x, y, buf[--i]);
        x += 6;
    }
}

void ssd1306_draw_float(uint8_t x, uint8_t y, float num, uint8_t decimals)
{
    if (num < 0)
    {
        ssd1306_draw_char(x, y, '-');
        x += 6;
        num = -num;
    }
    int integer = (int)num;
    ssd1306_draw_num(x, y, integer);
    x += (integer == 0 ? 6 : 0);
    while (integer > 0) { x += 6; integer /= 10; }

    ssd1306_draw_char(x, y, '.');
    x += 6;

    float frac = num - (float)(int)num;
    for (uint8_t i = 0; i < decimals; i++)
    {
        frac *= 10;
        ssd1306_draw_char(x, y, (char)('0' + ((int)frac % 10)));
        x += 6;
    }
}

void ssd1306_draw_hline(uint8_t x, uint8_t y, uint8_t len)
{
    for (uint8_t i = 0; i < len && (x + i) < SSD1306_WIDTH; i++)
    {
        ssd1306_draw_pixel(x + i, y, 1);
    }
}

void ssd1306_draw_vline(uint8_t x, uint8_t y, uint8_t len)
{
    for (uint8_t i = 0; i < len && (y + i) < SSD1306_HEIGHT; i++)
    {
        ssd1306_draw_pixel(x, y + i, 1);
    }
}

void ssd1306_draw_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    ssd1306_draw_hline(x, y, w);
    ssd1306_draw_hline(x, y + h - 1, w);
    ssd1306_draw_vline(x, y, h);
    ssd1306_draw_vline(x + w - 1, y, h);
}

void ssd1306_fill_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    for (uint8_t j = 0; j < h && (y + j) < SSD1306_HEIGHT; j++)
    {
        for (uint8_t i = 0; i < w && (x + i) < SSD1306_WIDTH; i++)
        {
            ssd1306_draw_pixel(x + i, y + j, 1);
        }
    }
}

void ssd1306_draw_bitmap(uint8_t x, uint8_t y, const uint8_t *bitmap, uint8_t w, uint8_t h)
{
    for (uint8_t j = 0; j < h && (y + j) < SSD1306_HEIGHT; j++)
    {
        for (uint8_t i = 0; i < w && (x + i) < SSD1306_WIDTH; i++)
        {
            uint8_t byte = bitmap[(j / 8) * w + i];
            if (byte & (1 << (j % 8)))
            {
                ssd1306_draw_pixel(x + i, y + j, 1);
            }
        }
    }
}
