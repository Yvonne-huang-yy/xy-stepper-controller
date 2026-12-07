/**
 * @file    system_stm32f10x.c
 * @brief   Minimal SystemInit for STM32F103 — called from startup before main
 *
 * Sets the vector table offset register (VTOR) to FLASH base.
 * All other initializations (RCC, I2C, etc.) are done in main().
 */
#include "stm32f103x.h"

/** System clock frequency (set by BSP_RCC_Config) */
uint32_t SystemCoreClock = 8000000; /* default HSI value, updated by BSP_RCC_Config */

void SystemInit(void)
{
    /* Set vector table offset to FLASH base */
    SCB->VTOR = (uint32_t)0x08000000;
}
