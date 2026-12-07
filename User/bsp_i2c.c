#include "bsp_i2c.h"
#include "bsp_rcc.h"
#include "stm32f103x.h"

#define SCL_PIN  6
#define SDA_PIN  7
#define I2C_TIMEOUT  50000UL
#define BUSY_TIMEOUT 20000UL

void BSP_I2C1_Init(void)
{

    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    { volatile uint32_t _d = 10; while (--_d); }

    {
        uint32_t crl = GPIOB->CRL;
        /* PB6: bit offset = 6*4 = 24 */
        crl &= ~(0xFUL << 24);
        crl |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_OUT_50MHz, GPIO_CR_CNF_AF_OD) << 24);
        /* PB7: bit offset = 7*4 = 28 */
        crl &= ~(0xFUL << 28);
        crl |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_OUT_50MHz, GPIO_CR_CNF_AF_OD) << 28);
        GPIOB->CRL = crl;
    }

    RCC->APB1RSTR |= RCC_APB1RSTR_I2C1RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_I2C1RST;

    I2C1->CR2 &= ~I2C_CR2_FREQ_Msk;
    I2C1->CR2 |= (36 << I2C_CR2_FREQ_Pos);      /* APB1 = 36MHz */

    I2C1->CCR &= ~I2C_CCR_CCR_Msk;
    I2C1->CCR |= (30 << I2C_CCR_CCR_Pos);       /* 400kHz: CCR = 30 */
    I2C1->CCR |= I2C_CCR_FS;

    I2C1->TRISE = 12;                            /* 36MHz × 300ns + 1 */

    I2C1->CR1 |= I2C_CR1_PE;
}

int BSP_I2C_Write(uint8_t dev_addr, uint8_t *data, uint16_t len)
{
    uint32_t timeout;

    if (len == 0) return 0;

    timeout = BUSY_TIMEOUT;
    while (I2C1->SR2 & I2C_SR2_BUSY) {
        if (--timeout == 0) return -1;
    }

    I2C1->CR1 |= I2C_CR1_START;

    timeout = I2C_TIMEOUT;
    while (!(I2C1->SR1 & I2C_SR1_SB)) {
        if (--timeout == 0) { I2C1->CR1 |= I2C_CR1_STOP; return -1; }
    }

    I2C1->DR = (uint8_t)(dev_addr << 1);

    timeout = I2C_TIMEOUT;
    while (!(I2C1->SR1 & I2C_SR1_ADDR)) {
        if (--timeout == 0) { I2C1->CR1 |= I2C_CR1_STOP; return -1; }
    }

    (void)I2C1->SR2;  /* clear ADDR */

    while (len--) {
        timeout = I2C_TIMEOUT;
        while (!(I2C1->SR1 & I2C_SR1_TXE)) {
            if (--timeout == 0) { I2C1->CR1 |= I2C_CR1_STOP; return -1; }
        }
        I2C1->DR = *data++;
    }

    timeout = I2C_TIMEOUT;
    while (!(I2C1->SR1 & I2C_SR1_BTF)) {
        if (--timeout == 0) { I2C1->CR1 |= I2C_CR1_STOP; return -1; }
    }

    I2C1->CR1 |= I2C_CR1_STOP;
    return 0;
}
