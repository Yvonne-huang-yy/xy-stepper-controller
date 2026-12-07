#ifndef BSP_RCC_H
#define BSP_RCC_H

#include <stdint.h>

#define SYSCLK_FREQ_HZ   72000000UL

#define APB1_FREQ_HZ     36000000UL

#define APB2_FREQ_HZ     72000000UL

#define HSE_VALUE        8000000UL

void BSP_RCC_Config(void);

#endif /* BSP_RCC_H */
