#include "oled_mfg.h"
#include "oledfont_mfg.h"
#include "bsp_i2c.h"

#define OLED_CMD  0
#define OLED_DATA 1

static void mfg_delay_ms(uint32_t ms)
{
    for (uint32_t i = 0; i < ms; i++) {
        volatile uint32_t count = 72000;
        while (--count);
    }
}

static void Write_IIC_Command(unsigned char IIC_Command)
{
    uint8_t buf[2] = {0x00, IIC_Command};
    BSP_I2C_Write(SSD1306_I2C_ADDR, buf, 2);
}

static void Write_IIC_Data(unsigned char IIC_Data)
{
    uint8_t buf[2] = {0x40, IIC_Data};
    BSP_I2C_Write(SSD1306_I2C_ADDR, buf, 2);
}

static void OLED_WR_Byte(unsigned dat, unsigned cmd)
{
    if (cmd)
        Write_IIC_Data(dat);
    else
        Write_IIC_Command(dat);
}

void fill_picture(unsigned char fill_Data)
{
    unsigned char m, n;
    for (m = 0; m < 8; m++) {
        OLED_WR_Byte(0xb0 + m, 0);      // page0~page7
        OLED_WR_Byte(0x00, 0);          // low column start address
        OLED_WR_Byte(0x10, 0);          // high column start address
        for (n = 0; n < 128; n++) {
            OLED_WR_Byte(fill_Data, 1);
        }
    }
}

void OLED_MFG_Set_Pos(uint8_t x, uint8_t y)
{
    OLED_WR_Byte(0xb0 + y, OLED_CMD);
    OLED_WR_Byte(((x & 0xf0) >> 4) | 0x10, OLED_CMD);
    OLED_WR_Byte((x & 0x0f), OLED_CMD);
}

void OLED_MFG_Display_On(void)
{
    OLED_WR_Byte(0x8D, OLED_CMD);   // charge pump
    OLED_WR_Byte(0x14, OLED_CMD);   // on
    OLED_WR_Byte(0xAF, OLED_CMD);   // display on
}

void OLED_MFG_Display_Off(void)
{
    OLED_WR_Byte(0x8D, OLED_CMD);   // charge pump
    OLED_WR_Byte(0x10, OLED_CMD);   // off
    OLED_WR_Byte(0xAE, OLED_CMD);   // display off
}

void OLED_MFG_Clear(void)
{
    uint8_t i, n;
    for (i = 0; i < 8; i++) {
        OLED_WR_Byte(0xb0 + i, OLED_CMD);   // set page address
        OLED_WR_Byte(0x00, OLED_CMD);       // low column address
        OLED_WR_Byte(0x10, OLED_CMD);       // high column address
        for (n = 0; n < 128; n++) {
            OLED_WR_Byte(0, OLED_DATA);
        }
    }
}

void OLED_MFG_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t Char_Size)
{
    unsigned char c = 0, i = 0;
    c = chr - ' ';  // offset from space

    if (x > OLED_MFG_WIDTH - 1) { x = 0; y += 2; }

    if (Char_Size == 16) {
        OLED_MFG_Set_Pos(x, y);
        for (i = 0; i < 8; i++)
            OLED_WR_Byte(F8X16[c * 16 + i], OLED_DATA);
        OLED_MFG_Set_Pos(x, y + 1);
        for (i = 0; i < 8; i++)
            OLED_WR_Byte(F8X16[c * 16 + i + 8], OLED_DATA);
    } else {
        OLED_MFG_Set_Pos(x, y);
        for (i = 0; i < 6; i++)
            OLED_WR_Byte(F6x8[c][i], OLED_DATA);
    }
}

static uint32_t oled_pow(uint8_t m, uint8_t n)
{
    uint32_t result = 1;
    while (n--) result *= m;
    return result;
}

void OLED_MFG_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size2)
{
    uint8_t t, temp;
    uint8_t enshow = 0;
    for (t = 0; t < len; t++) {
        temp = (num / oled_pow(10, len - t - 1)) % 10;
        if (enshow == 0 && t < (len - 1)) {
            if (temp == 0) {
                OLED_MFG_ShowChar(x + (size2 / 2) * t, y, ' ', size2);
                continue;
            } else enshow = 1;
        }
        OLED_MFG_ShowChar(x + (size2 / 2) * t, y, temp + '0', size2);
    }
}

void OLED_MFG_ShowString(uint8_t x, uint8_t y, const uint8_t *p, uint8_t Char_Size)
{
    while (*p != '\0') {
        OLED_MFG_ShowChar(x, y, *p, Char_Size);
        x += 8;
        if (x > 120) { x = 0; y += 2; }
        p++;
    }
}

/* Draw a 16-by-16 glyph. */
void OLED_MFG_ShowCHinese(uint8_t x, uint8_t y, uint8_t no)
{
    uint8_t t;
    OLED_MFG_Set_Pos(x, y);
    for (t = 0; t < 16; t++) {
        OLED_WR_Byte(Hzk[2 * no][t], OLED_DATA);
    }
    OLED_MFG_Set_Pos(x, y + 1);
    for (t = 0; t < 16; t++) {
        OLED_WR_Byte(Hzk[2 * no + 1][t], OLED_DATA);
    }
}

void OLED_MFG_DrawBMP(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, const uint8_t *BMP)
{
    unsigned int j = 0;
    uint8_t x, y;

    if (y1 % 8 == 0)
        y = y1 / 8;
    else
        y = y1 / 8 + 1;

    for (y = y0; y < y1; y++) {
        OLED_MFG_Set_Pos(x0, y);
        for (x = x0; x < x1; x++) {
            OLED_WR_Byte(BMP[j++], OLED_DATA);
        }
    }
}

void OLED_MFG_Init(void)
{
    /* Allow VDD to settle. */
    mfg_delay_ms(200);

    OLED_WR_Byte(0xAE, OLED_CMD);  //--display off
    OLED_WR_Byte(0x00, OLED_CMD);  //---set low column address
    OLED_WR_Byte(0x10, OLED_CMD);  //---set high column address
    OLED_WR_Byte(0x40, OLED_CMD);  //--set start line address
    OLED_WR_Byte(0xB0, OLED_CMD);  //--set page address
    OLED_WR_Byte(0x81, OLED_CMD);  // contract control
    OLED_WR_Byte(0xFF, OLED_CMD);
    OLED_WR_Byte(0xA1, OLED_CMD);
    OLED_WR_Byte(0xA6, OLED_CMD);  //--normal / reverse
    OLED_WR_Byte(0xA8, OLED_CMD);  //--set multiplex ratio(1 to 64)
    OLED_WR_Byte(0x3F, OLED_CMD);  //--1/32 duty
    OLED_WR_Byte(0xC8, OLED_CMD);  // Com scan direction (COM63→COM0)
    OLED_WR_Byte(0xD3, OLED_CMD);  //-set display offset
    OLED_WR_Byte(0x00, OLED_CMD);  //

    OLED_WR_Byte(0xD5, OLED_CMD);  // set osc division
    OLED_WR_Byte(0x80, OLED_CMD);  //

    OLED_WR_Byte(0xD8, OLED_CMD);  // set area color mode off
    OLED_WR_Byte(0x05, OLED_CMD);  //

    OLED_WR_Byte(0xD9, OLED_CMD);  // Set Pre-Charge Period
    OLED_WR_Byte(0xF1, OLED_CMD);  //

    OLED_WR_Byte(0xDA, OLED_CMD);  // set com pin configuration
    OLED_WR_Byte(0x12, OLED_CMD);  //

    OLED_WR_Byte(0xDB, OLED_CMD);  // set Vcomh
    OLED_WR_Byte(0x30, OLED_CMD);  //

    OLED_WR_Byte(0x8D, OLED_CMD);  // set charge pump enable
    OLED_WR_Byte(0x14, OLED_CMD);  //

    OLED_WR_Byte(0xAF, OLED_CMD);  //--turn on oled panel
}
