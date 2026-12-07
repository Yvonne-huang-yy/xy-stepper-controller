#include "ssd1306.h"
#include "bsp_i2c.h"
#include <string.h>

static uint8_t buffer[SSD1306_BUFFER_SIZE];

#define SSD1306_CTRL_CMD  0x00  /* Co=0, D/C#=0 */
#define SSD1306_CTRL_DATA 0x40  /* Co=0, D/C#=1 */

#define SSD1306_CMD_DISPLAY_OFF     0xAE
#define SSD1306_CMD_DISPLAY_ON      0xAF
#define SSD1306_CMD_SET_CONTRAST    0x81
#define SSD1306_CMD_CHARGEPUMP      0x8D
#define SSD1306_CMD_MEM_ADDR_MODE   0x20
#define SSD1306_CMD_SET_START_LINE  0x40
#define SSD1306_CMD_SEG_REMAP       0xA1
#define SSD1306_CMD_COM_SCAN_DEC    0xC8
#define SSD1306_CMD_SET_MUX_RATIO   0xA8
#define SSD1306_CMD_DISPLAY_OFFSET  0xD3
#define SSD1306_CMD_SET_COM_PINS    0xDA
#define SSD1306_CMD_SET_CLOCK_DIV   0xD5
#define SSD1306_CMD_SET_PRECHARGE   0xD9
#define SSD1306_CMD_SET_VCOMDETECT  0xDB
#define SSD1306_CMD_DISPLAY_RAM     0xA4
#define SSD1306_CMD_NORMAL_DISPLAY  0xA6
#define SSD1306_CMD_DEACT_SCROLL    0x2E
#define SSD1306_CMD_COLUMN_ADDR     0x21
#define SSD1306_CMD_PAGE_ADDR       0x22

void SSD1306_WriteCommand(uint8_t cmd)
{
    uint8_t buf[2] = {SSD1306_CTRL_CMD, cmd};
    BSP_I2C_Write(SSD1306_I2C_ADDR, buf, 2);
}

void SSD1306_WriteData(uint8_t data)
{
    uint8_t buf[2] = {SSD1306_CTRL_DATA, data};
    BSP_I2C_Write(SSD1306_I2C_ADDR, buf, 2);
}

void SSD1306_WriteDataBuf(uint8_t *data, uint16_t len)
{

    (void)data;
    (void)len;
}

void SSD1306_Init(void)
{
    /* Allow VDD to settle. */
    volatile uint32_t delay = 100000;
    while (--delay);

    SSD1306_WriteCommand(SSD1306_CMD_DISPLAY_OFF);
    SSD1306_WriteCommand(SSD1306_CMD_SET_CLOCK_DIV);
    SSD1306_WriteCommand(0x80);
    SSD1306_WriteCommand(SSD1306_CMD_SET_MUX_RATIO);
    SSD1306_WriteCommand(0x3F);                          /* MUX = 64 */
    SSD1306_WriteCommand(SSD1306_CMD_DISPLAY_OFFSET);
    SSD1306_WriteCommand(0x00);
    SSD1306_WriteCommand(SSD1306_CMD_SET_START_LINE);
    SSD1306_WriteCommand(SSD1306_CMD_CHARGEPUMP);
    SSD1306_WriteCommand(0x14);
    SSD1306_WriteCommand(SSD1306_CMD_MEM_ADDR_MODE);
    SSD1306_WriteCommand(0x00);
    SSD1306_WriteCommand(SSD1306_CMD_SEG_REMAP);
    SSD1306_WriteCommand(SSD1306_CMD_COM_SCAN_DEC);
    SSD1306_WriteCommand(SSD1306_CMD_SET_COM_PINS);
    SSD1306_WriteCommand(0x12);
    SSD1306_WriteCommand(SSD1306_CMD_SET_CONTRAST);
    SSD1306_WriteCommand(0xFF);
    SSD1306_WriteCommand(SSD1306_CMD_SET_PRECHARGE);
    SSD1306_WriteCommand(0xF1);
    SSD1306_WriteCommand(0xD8);
    SSD1306_WriteCommand(0x05);
    SSD1306_WriteCommand(SSD1306_CMD_SET_VCOMDETECT);
    SSD1306_WriteCommand(0x30);
    SSD1306_WriteCommand(SSD1306_CMD_DISPLAY_RAM);
    SSD1306_WriteCommand(SSD1306_CMD_NORMAL_DISPLAY);
    SSD1306_WriteCommand(SSD1306_CMD_DEACT_SCROLL);

    SSD1306_Clear();
    SSD1306_UpdateScreen();
    SSD1306_WriteCommand(SSD1306_CMD_DISPLAY_ON);
}

/* Send only the affected columns and pages. */
void SSD1306_UpdateRegion(uint8_t x_start, uint8_t x_end,
                          uint8_t page_start, uint8_t page_end)
{
    uint8_t i, len;
    uint8_t buf[130];

    if (x_start > x_end || page_start > page_end) return;
    if (x_end >= SSD1306_WIDTH)  x_end = SSD1306_WIDTH - 1;
    if (page_end >= SSD1306_PAGES) page_end = SSD1306_PAGES - 1;

    SSD1306_WriteCommand(SSD1306_CMD_COLUMN_ADDR);
    SSD1306_WriteCommand(x_start);
    SSD1306_WriteCommand(x_end);

    SSD1306_WriteCommand(SSD1306_CMD_PAGE_ADDR);
    SSD1306_WriteCommand(page_start);
    SSD1306_WriteCommand(page_end);

    len = x_end - x_start + 1;
    for (i = page_start; i <= page_end; i++) {
        buf[0] = SSD1306_CTRL_DATA;
        memcpy(&buf[1], &buffer[i * SSD1306_WIDTH + x_start], len);
        BSP_I2C_Write(SSD1306_I2C_ADDR, buf, len + 1);
    }
}

/* SSD1306 horizontal addressing. */
void SSD1306_UpdateScreen(void)
{
    uint8_t i;

    SSD1306_WriteCommand(SSD1306_CMD_COLUMN_ADDR);
    SSD1306_WriteCommand(0);
    SSD1306_WriteCommand(127);

    SSD1306_WriteCommand(SSD1306_CMD_PAGE_ADDR);
    SSD1306_WriteCommand(0);
    SSD1306_WriteCommand(7);

    for (i = 0; i < SSD1306_PAGES; i++) {
        uint8_t buf[129];
        buf[0] = SSD1306_CTRL_DATA;
        memcpy(&buf[1], &buffer[i * SSD1306_WIDTH], SSD1306_WIDTH);
        BSP_I2C_Write(SSD1306_I2C_ADDR, buf, 129);
    }
}

void SSD1306_Clear(void)
{
    memset(buffer, 0x00, SSD1306_BUFFER_SIZE);
}

void SSD1306_Fill(uint8_t color)
{
    memset(buffer, color ? 0xFF : 0x00, SSD1306_BUFFER_SIZE);
}

void SSD1306_DrawPixel(uint8_t x, uint8_t y, uint8_t color)
{
    if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT) return;

    if (color == SSD1306_COLOR_WHITE) {
        buffer[x + (y / 8) * SSD1306_WIDTH] |= (1 << (y % 8));
    } else {
        buffer[x + (y / 8) * SSD1306_WIDTH] &= ~(1 << (y % 8));
    }
}

uint8_t *SSD1306_GetBuffer(void)
{
    return buffer;
}
