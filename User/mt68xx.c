#include "mt68xx.h"
#include "stm32f103x.h"
#include "bsp_rcc.h"

static void delay_us(uint32_t us)
{
    volatile uint32_t count = us * 7UL;
    while (count--);
}

static void SW_SPI_Transfer_X(const uint8_t *tx, uint8_t *rx, uint16_t len);
static void SW_SPI_Transfer_Y(const uint8_t *tx, uint8_t *rx, uint16_t len);

static inline uint8_t spi_xfer(uint8_t tx_byte)
{
    uint8_t rx_byte;
    SW_SPI_Transfer_X(&tx_byte, &rx_byte, 1);
    return rx_byte;
}

static inline uint8_t spi_xfer2(uint8_t tx_byte)
{
    uint8_t rx_byte;
    SW_SPI_Transfer_Y(&tx_byte, &rx_byte, 1);
    return rx_byte;
}

static void SW_SPI_Transfer_X(const uint8_t *tx, uint8_t *rx, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++) {
        uint8_t txb = tx[i];
        uint8_t rxb = 0;

        for (int bit = 7; bit >= 0; bit--) {
            if (txb & (1 << bit))
                GPIOC->BSRR = (1UL << 2);          /* PC2 = 1 */
            else
                GPIOC->BSRR = (1UL << (2 + 16));   /* PC2 = 0 */

            GPIOC->BSRR = (1UL << (0 + 16));       /* PC0 = 0 (SCK↓) */
            { volatile uint32_t _d = 15; while (--_d); }

            if (GPIOC->IDR & (1UL << 1))
                rxb |= (uint8_t)(1 << bit);

            GPIOC->BSRR = (1UL << 0);              /* PC0 = 1 (SCK↑) */
            { volatile uint32_t _d = 15; while (--_d); }
        }

        if (rx)
            rx[i] = rxb;
    }
}

static void SW_SPI_Transfer_Y(const uint8_t *tx, uint8_t *rx, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++) {
        uint8_t txb = tx[i];
        uint8_t rxb = 0;

        for (int bit = 7; bit >= 0; bit--) {
            if (txb & (1 << bit))
                GPIOC->BSRR = (1UL << MT68XX_SPI2_MOSI_PIN);          /* PC7 = 1 */
            else
                GPIOC->BSRR = (1UL << (MT68XX_SPI2_MOSI_PIN + 16));   /* PC7 = 0 */

            GPIOC->BSRR = (1UL << (MT68XX_SPI2_SCK_PIN + 16));       /* PC5 = 0 (SCK↓) */
            { volatile uint32_t _d = 15; while (--_d); }

            if (GPIOC->IDR & (1UL << MT68XX_SPI2_MISO_PIN))
                rxb |= (uint8_t)(1 << bit);

            GPIOC->BSRR = (1UL << MT68XX_SPI2_SCK_PIN);              /* PC5 = 1 (SCK↑) */
            { volatile uint32_t _d = 15; while (--_d); }
        }

        if (rx)
            rx[i] = rxb;
    }
}

void MT68XX_SPI1_Init(void)
{

    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    { volatile uint32_t _d = 10; while (--_d); }

    GPIOC->CRL &= ~(0xFUL << 0);
    GPIOC->CRL |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_OUT_50MHz, GPIO_CR_CNF_PP) << 0);
    GPIOC->BSRR = (1UL << 0);

    GPIOC->CRL &= ~(0xFUL << 4);
    GPIOC->CRL |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_INPUT, GPIO_CR_CNF_FLOAT) << 4);

    GPIOC->CRL &= ~(0xFUL << 8);
    GPIOC->CRL |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_OUT_50MHz, GPIO_CR_CNF_PP) << 8);
    GPIOC->BSRR = (1UL << 2);

    GPIOC->CRL &= ~(0xFUL << 12);
    GPIOC->CRL |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_OUT_50MHz, GPIO_CR_CNF_PP) << 12);
    GPIOC->BSRR = (1UL << 3);

    GPIOC->CRL &= ~(0xFUL << 16);
    GPIOC->CRL |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_OUT_50MHz, GPIO_CR_CNF_PP) << 16);
    GPIOC->BSRR = (1UL << 4);
}

void MT68XX_SPI2_Init(void)
{

    GPIOC->CRL &= ~(0xFUL << 20);
    GPIOC->CRL |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_OUT_50MHz, GPIO_CR_CNF_PP) << 20);
    GPIOC->BSRR = (1UL << 5);

    GPIOC->CRL &= ~(0xFUL << 24);
    GPIOC->CRL |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_INPUT, GPIO_CR_CNF_FLOAT) << 24);

    GPIOC->CRL &= ~(0xFUL << 28);
    GPIOC->CRL |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_OUT_50MHz, GPIO_CR_CNF_PP) << 28);
    GPIOC->BSRR = (1UL << 7);
}

uint16_t MT68XX_ReadAngle(uint8_t enc, uint8_t *pAlarm)
{
    uint8_t data1, data2;
    uint8_t (*xfer)(uint8_t);

    if (enc > MT68XX_ENC_Y) return 0;

    xfer = (enc == MT68XX_ENC_X) ? spi_xfer : spi_xfer2;

    mt68xx_cs_low(enc);

    delay_us(2);

    (void)xfer(0x83);
    data1 = xfer(0xFF);
    mt68xx_cs_high(enc);

    delay_us(1);

    mt68xx_cs_low(enc);
    delay_us(2);

    (void)xfer(0x84);
    data2 = xfer(0xFF);
    mt68xx_cs_high(enc);

    delay_us(5);

    if (pAlarm)
        *pAlarm = (data2 >> 1) & 1;

    return (uint16_t)((uint16_t)data1 << 6) | (uint16_t)(data2 >> 2);
}

uint8_t MT68XX_ReadReg8(uint8_t enc, uint8_t reg)
{
    uint8_t val;
    uint8_t (*xfer)(uint8_t);

    if (enc > MT68XX_ENC_Y) return 0;

    xfer = (enc == MT68XX_ENC_X) ? spi_xfer : spi_xfer2;

    mt68xx_cs_low(enc);
    (void)xfer((uint8_t)(0x80 | reg));
    val = xfer(0xFF);
    mt68xx_cs_high(enc);

    return val;
}

float MT68XX_RawToDegree(uint16_t raw)
{
    return (float)raw * 360.0f / 16384.0f;
}

uint16_t MT68XX_RawToDegreeX100(uint16_t raw)
{
    return (uint16_t)(((uint32_t)raw * 2250UL) >> 10);
}
