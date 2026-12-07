#ifndef __MT68XX_H
#define __MT68XX_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "stm32f103x.h"

#define MT68XX_ENC_X    0
#define MT68XX_ENC_Y    1

#define MT68XX_SPI1_SCK_PIN     0
#define MT68XX_SPI1_MISO_PIN    1
#define MT68XX_SPI1_MOSI_PIN    2
#define MT68XX_SPI1_CS_PIN      3

#define MT68XX_SPI2_SCK_PIN     5
#define MT68XX_SPI2_MISO_PIN    6
#define MT68XX_SPI2_MOSI_PIN    7
#define MT68XX_SPI2_CS_PIN      4

#define mt68xx_cs_low(enc)  GPIOC->BSRR = (1UL << (((enc)==MT68XX_ENC_X?MT68XX_SPI1_CS_PIN:MT68XX_SPI2_CS_PIN) + 16))
#define mt68xx_cs_high(enc) GPIOC->BSRR = (1UL << ((enc)==MT68XX_ENC_X?MT68XX_SPI1_CS_PIN:MT68XX_SPI2_CS_PIN))

#define MT68XX_REG_ANGLE_H   0x03
#define MT68XX_REG_ANGLE_L   0x04

void MT68XX_SPI1_Init(void);
void MT68XX_SPI2_Init(void);

uint16_t MT68XX_ReadAngle(uint8_t enc, uint8_t *pAlarm);
uint8_t MT68XX_ReadReg8(uint8_t enc, uint8_t reg);

float MT68XX_RawToDegree(uint16_t raw);

uint16_t MT68XX_RawToDegreeX100(uint16_t raw);

#ifdef __cplusplus
}
#endif

#endif
