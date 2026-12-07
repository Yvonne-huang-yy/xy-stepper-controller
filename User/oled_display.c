#include "oled_display.h"
#include "oled_mfg.h"

#define PULSE_PER_MM   50

static int32_t  pos_x_pulse = 0;
static int32_t  pos_y_pulse = 0;
static uint16_t speed_x_rpm = 0;
static uint16_t speed_y_rpm = 0;
static OLED_Status_t sys_status = OLED_STATUS_READY;

static uint8_t fmt_unsigned(char *buf, uint32_t val)
{
    char tmp[12];
    uint8_t ti = 0;
    do { tmp[ti++] = '0' + (val % 10); val /= 10; } while (val > 0);

    uint8_t len = 0;
    while (ti > 0) buf[len++] = tmp[--ti];
    return len;
}

static void draw_position_line(uint8_t page, char axis, int32_t pulse)
{
    char str[17];
    int32_t mm_int  = pulse / PULSE_PER_MM;
    int32_t mm_frac = (pulse % PULSE_PER_MM) * 100 / PULSE_PER_MM;
    if (mm_frac < 0) mm_frac = -mm_frac;

    int idx = 0;
    str[idx++] = axis;
    str[idx++] = ':';
    str[idx++] = ' ';

    if (pulse >= 0) {
        str[idx++] = '+';
    } else {
        str[idx++] = '-';
        mm_int = -mm_int;
    }

    idx += fmt_unsigned(&str[idx], (uint32_t)mm_int);
    str[idx++] = '.';
    str[idx++] = '0' + (uint8_t)(mm_frac / 10);
    str[idx++] = '0' + (uint8_t)(mm_frac % 10);
    str[idx++] = ' ';
    str[idx++] = 'm';
    str[idx++] = 'm';
    str[idx] = '\0';

    OLED_MFG_ShowString(0, page, (const uint8_t *)str, 16);
}

static void draw_speed(uint8_t page)
{
    char str[22];
    uint8_t i = 0;

    str[i++] = 'X';
    str[i++] = ':';
    if (speed_x_rpm >= 1000) str[i++] = '0' + (speed_x_rpm / 1000);
    if (speed_x_rpm >= 100)  str[i++] = '0' + ((speed_x_rpm / 100) % 10);
    if (speed_x_rpm >= 10)   str[i++] = '0' + ((speed_x_rpm / 10) % 10);
    str[i++] = '0' + (speed_x_rpm % 10);

    str[i++] = ' ';
    str[i++] = 'Y';
    str[i++] = ':';
    if (speed_y_rpm >= 1000) str[i++] = '0' + (speed_y_rpm / 1000);
    if (speed_y_rpm >= 100)  str[i++] = '0' + ((speed_y_rpm / 100) % 10);
    if (speed_y_rpm >= 10)   str[i++] = '0' + ((speed_y_rpm / 10) % 10);
    str[i++] = '0' + (speed_y_rpm % 10);

    str[i++] = ' ';
    str[i++] = 'r';
    str[i++] = 'p';
    str[i++] = 'm';
    str[i] = '\0';

    uint8_t x = 0;
    const uint8_t *p = (const uint8_t *)str;
    while (*p) {
        OLED_MFG_ShowChar(x, page, *p, 6);
        x += 6;
        p++;
    }
}

static void draw_status(uint8_t page)
{
    const char *text = "ERR";
    switch (sys_status) {
        case OLED_STATUS_READY:   text = "RDY"; break;
        case OLED_STATUS_RUNNING: text = "RUN"; break;
        case OLED_STATUS_LIMIT:   text = "LIM"; break;
        case OLED_STATUS_STALL:   text = "STL"; break;
    }

    OLED_MFG_ShowString(0, page, (const uint8_t *)"ZT:", 6);
    OLED_MFG_ShowString(24, page, (const uint8_t *)text, 6);
}

void OLED_Display_Init(void)
{
    OLED_MFG_Init();
    OLED_Display_SetPosition(0, 0);
    OLED_Display_SetSpeed(0, 0);
    OLED_Display_SetStatus(OLED_STATUS_READY);
    OLED_Update();
}

void OLED_Display_SetPosition(int32_t x_pulse, int32_t y_pulse)
{
    pos_x_pulse = x_pulse;
    pos_y_pulse = y_pulse;
}

void OLED_Display_SetSpeed(uint16_t x_rpm, uint16_t y_rpm)
{
    speed_x_rpm = x_rpm;
    speed_y_rpm = y_rpm;
}

void OLED_Display_SetStatus(OLED_Status_t status)
{
    sys_status = status;
}

void OLED_Update(void)
{

    OLED_MFG_Clear();

    draw_position_line(0, 'X', pos_x_pulse);

    draw_position_line(2, 'Y', pos_y_pulse);

    draw_speed(4);

    draw_status(5);

}
