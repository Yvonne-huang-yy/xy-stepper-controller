#ifndef OLED_MFG_H
#define OLED_MFG_H

#include <stdint.h>

#define OLED_MFG_WIDTH     128
#define OLED_MFG_HEIGHT    64

void OLED_MFG_Init(void);
void OLED_MFG_Clear(void);
void OLED_MFG_Display_On(void);
void OLED_MFG_Display_Off(void);
void OLED_MFG_Set_Pos(uint8_t x, uint8_t y);
void OLED_MFG_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size);
void OLED_MFG_ShowString(uint8_t x, uint8_t y, const uint8_t *p, uint8_t size);
void OLED_MFG_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size);
void OLED_MFG_ShowCHinese(uint8_t x, uint8_t y, uint8_t no);
void OLED_MFG_DrawBMP(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, const uint8_t *BMP);

#endif /* OLED_MFG_H */
