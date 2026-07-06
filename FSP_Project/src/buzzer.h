#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>
#include <stdbool.h>

#define BUZZER_PIN          BSP_IO_PORT_01_PIN_12

void buzzer_init(void);
void buzzer_on(void);
void buzzer_off(void);
void buzzer_beep(uint16_t ms);
void buzzer_alarm(uint8_t times, uint16_t on_ms, uint16_t off_ms);

#endif
