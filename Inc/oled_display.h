#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

#include <stdint.h>

typedef enum {
    OLED_STATUS_READY = 0,
    OLED_STATUS_RUNNING,
    OLED_STATUS_LIMIT,
    OLED_STATUS_STALL,
} OLED_Status_t;

void OLED_Display_Init(void);
void OLED_Display_SetPosition(int32_t x_pulse, int32_t y_pulse);
void OLED_Display_SetSpeed(uint16_t x_rpm, uint16_t y_rpm);
void OLED_Display_SetStatus(OLED_Status_t status);

void OLED_Update(void);

#endif
