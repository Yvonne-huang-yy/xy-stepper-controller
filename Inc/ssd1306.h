/* SSD1306 horizontal addressing. */
#ifndef SSD1306_H
#define SSD1306_H

#include <stdint.h>

#define SSD1306_WIDTH     128
#define SSD1306_HEIGHT    64
#define SSD1306_PAGES     8
#define SSD1306_BUFFER_SIZE (SSD1306_WIDTH * SSD1306_PAGES) /* 1024 */

#define SSD1306_COLOR_BLACK 0
#define SSD1306_COLOR_WHITE 1

void SSD1306_Init(void);

void SSD1306_WriteCommand(uint8_t cmd);

void SSD1306_WriteData(uint8_t data);

void SSD1306_WriteDataBuf(uint8_t *data, uint16_t len);

void SSD1306_UpdateScreen(void);

/* SSD1306 horizontal addressing. */
void SSD1306_UpdateRegion(uint8_t x_start, uint8_t x_end,
                          uint8_t page_start, uint8_t page_end);

void SSD1306_Clear(void);

void SSD1306_Fill(uint8_t color);

void SSD1306_DrawPixel(uint8_t x, uint8_t y, uint8_t color);

uint8_t *SSD1306_GetBuffer(void);

#endif /* SSD1306_H */
