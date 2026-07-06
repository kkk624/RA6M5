#include "buzzer.h"
#include "hal_data.h"

void buzzer_init(void)
{
    
    g_ioport.p_api->pinWrite(g_ioport.p_ctrl, BUZZER_PIN, BSP_IO_LEVEL_LOW);
}

void buzzer_on(void)
{
    g_ioport.p_api->pinWrite(g_ioport.p_ctrl, BUZZER_PIN, BSP_IO_LEVEL_HIGH);
}

void buzzer_off(void)
{
    g_ioport.p_api->pinWrite(g_ioport.p_ctrl, BUZZER_PIN, BSP_IO_LEVEL_LOW);
}

void buzzer_beep(uint16_t ms)
{
    buzzer_on();
    R_BSP_SoftwareDelay(ms, BSP_DELAY_UNITS_MILLISECONDS);
    buzzer_off();
}

void buzzer_alarm(uint8_t times, uint16_t on_ms, uint16_t off_ms)
{
    for (uint8_t i = 0; i < times; i++)
    {
        buzzer_on();
        R_BSP_SoftwareDelay(on_ms, BSP_DELAY_UNITS_MILLISECONDS);
        buzzer_off();
        if (i < times - 1)
        {
            R_BSP_SoftwareDelay(off_ms, BSP_DELAY_UNITS_MILLISECONDS);
        }
    }
}
