#include "bsp_uart.h"
#include "stm32f103x.h"

void BSP_USART1_Init(void)
{

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;

    { volatile uint32_t _d = 10; while (--_d); }

    {
        uint32_t crh = GPIOA->CRH;
        /* PA9: bit offset = (9-8)*4 = 4 */
        crh &= ~(0xFUL << 4);
        crh |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_OUT_50MHz, GPIO_CR_CNF_AF_PP) << 4);
        GPIOA->CRH = crh;
    }

    {
        uint32_t crh = GPIOA->CRH;
        /* PA10: bit offset = (10-8)*4 = 8 */
        crh &= ~(0xFUL << 8);
        crh |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_INPUT, GPIO_CR_CNF_FLOAT) << 8);
        GPIOA->CRH = crh;
    }

    /* 4. USART1: 115200 baud, 8N1, TX+RX */
    USART1->BRR = 625;                     /* 115200 @ 72MHz */
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE;
    USART1->CR1 |= USART_CR1_UE;
}

void BSP_UART_PutChar(char c)
{
    while (!(USART1->SR & USART_SR_TXE));
    USART1->DR = (uint32_t)(uint8_t)c;
}

void BSP_UART_Puts(const char *str)
{
    while (*str) {
        BSP_UART_PutChar(*str++);
    }
}
