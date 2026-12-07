#include "bsp_rcc.h"
#include "stm32f103x.h"

#define RCC_TIMEOUT   0x100000UL

void BSP_RCC_Config(void)
{
    uint32_t timeout;

    RCC->CR |= RCC_CR_HSE_ON;

    timeout = RCC_TIMEOUT;
    while (!(RCC->CR & RCC_CR_HSE_RDY)) {
        if (--timeout == 0) break;
    }

    FLASH->ACR = FLASH_ACR_LATENCY_2 | FLASH_ACR_PRFTBE;

    RCC->CFGR &= ~RCC_CFGR_HPRE_Msk;
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1;      /* AHB = SYSCLK / 1 */

    RCC->CFGR &= ~RCC_CFGR_PPRE1_Msk;
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;     /* APB1 = AHB / 2 = 36MHz */

    RCC->CFGR &= ~RCC_CFGR_PPRE2_Msk;
    RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;     /* APB2 = AHB / 1 = 72MHz */

    /* HSE 8MHz × 9 = 72MHz */
    RCC->CFGR &= ~RCC_CFGR_PLLSRC;
    RCC->CFGR |= RCC_CFGR_PLLSRC;         /* PLLSRC = HSE */
    RCC->CFGR &= ~RCC_CFGR_PLLXTPRE;
    RCC->CFGR &= ~RCC_CFGR_PLLMUL_Msk;
    RCC->CFGR |= RCC_CFGR_PLLMUL9;        /* ×9 */

    RCC->CR |= RCC_CR_PLL_ON;

    timeout = RCC_TIMEOUT;
    while (!(RCC->CR & RCC_CR_PLL_RDY)) {
        if (--timeout == 0) break;
    }

    RCC->CFGR &= ~RCC_CFGR_SW_Msk;
    RCC->CFGR |= RCC_CFGR_SW_PLL;

    timeout = RCC_TIMEOUT;
    while ((RCC->CFGR & RCC_CFGR_SWS_Msk) != RCC_CFGR_SWS_PLL) {
        if (--timeout == 0) break;
    }

    RCC->CR &= ~RCC_CR_HSI_ON;
}
