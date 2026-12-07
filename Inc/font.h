#ifndef FONT_H
#define FONT_H

#include <stdint.h>

void FONT_PutChar6x8(uint8_t x, uint8_t y, char ch);

void FONT_Print6x8(uint8_t x, uint8_t y, char *str);

void FONT_Print8x16(uint8_t x, uint8_t y, char *str);

#endif /* FONT_H */
