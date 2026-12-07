#ifndef BSP_I2C_H
#define BSP_I2C_H

#include <stdint.h>

#define SSD1306_I2C_ADDR  0x3C

void BSP_I2C1_Init(void);

int BSP_I2C_Write(uint8_t dev_addr, uint8_t *data, uint16_t len);

#endif /* BSP_I2C_H */
