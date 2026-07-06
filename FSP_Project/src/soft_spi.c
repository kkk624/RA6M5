#include "soft_spi.h"
#include "hal_data.h"

static void soft_spi_delay_us(uint32_t us)
{
    volatile uint32_t count = us * 20;
    while (count--) { __NOP(); }
}

void soft_spi_init(void)
{
    
    g_ioport.p_api->pinCfg(g_ioport.p_ctrl, SOFT_SPI_CS_PIN,
        IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_DRIVE_MID);
    g_ioport.p_api->pinWrite(g_ioport.p_ctrl, SOFT_SPI_CS_PIN, BSP_IO_LEVEL_HIGH);

    g_ioport.p_api->pinCfg(g_ioport.p_ctrl, SOFT_SPI_SCK_PIN,
        IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_DRIVE_MID);
    g_ioport.p_api->pinWrite(g_ioport.p_ctrl, SOFT_SPI_SCK_PIN, BSP_IO_LEVEL_LOW);

    g_ioport.p_api->pinCfg(g_ioport.p_ctrl, SOFT_SPI_MOSI_PIN,
        IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_DRIVE_MID);
    g_ioport.p_api->pinWrite(g_ioport.p_ctrl, SOFT_SPI_MOSI_PIN, BSP_IO_LEVEL_LOW);

    g_ioport.p_api->pinCfg(g_ioport.p_ctrl, SOFT_SPI_MISO_PIN,
        IOPORT_CFG_PORT_DIRECTION_INPUT);
}

void soft_spi_cs_low(void)
{
    g_ioport.p_api->pinWrite(g_ioport.p_ctrl, SOFT_SPI_CS_PIN, BSP_IO_LEVEL_LOW);
    soft_spi_delay_us(1);
}

void soft_spi_cs_high(void)
{
    g_ioport.p_api->pinWrite(g_ioport.p_ctrl, SOFT_SPI_CS_PIN, BSP_IO_LEVEL_HIGH);
    soft_spi_delay_us(1);
}

uint8_t soft_spi_transfer_byte(uint8_t data)
{
    uint8_t rx = 0;
    for (int i = 7; i >= 0; i--)
    {
        
        g_ioport.p_api->pinWrite(g_ioport.p_ctrl, SOFT_SPI_MOSI_PIN,
            (data & (1 << i)) ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW);
        soft_spi_delay_us(1);

        g_ioport.p_api->pinWrite(g_ioport.p_ctrl, SOFT_SPI_SCK_PIN, BSP_IO_LEVEL_HIGH);
        soft_spi_delay_us(1);

        bsp_io_level_t level;
        g_ioport.p_api->pinRead(g_ioport.p_ctrl, SOFT_SPI_MISO_PIN, &level);
        if (level == BSP_IO_LEVEL_HIGH)
        {
            rx |= (1 << i);
        }

        g_ioport.p_api->pinWrite(g_ioport.p_ctrl, SOFT_SPI_SCK_PIN, BSP_IO_LEVEL_LOW);
        soft_spi_delay_us(1);
    }
    return rx;
}

void soft_spi_transfer(uint8_t *tx, uint8_t *rx, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
    {
        uint8_t tx_byte = tx ? tx[i] : 0xFF;
        uint8_t rx_byte = soft_spi_transfer_byte(tx_byte);
        if (rx)
        {
            rx[i] = rx_byte;
        }
    }
}
