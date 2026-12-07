/**
 * stm32f103x.h — STM32F103RC device header (minimal, project-specific)
 *
 * Only defines peripherals and registers used by the oledTest project.
 */
#ifndef STM32F103X_H
#define STM32F103X_H

#include <stdint.h>
#include "core_cm3.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================= Peripheral Base Addresses ========================= */
#define PERIPH_BASE         0x40000000UL
#define APB1_BASE           (PERIPH_BASE)
#define APB2_BASE           (PERIPH_BASE + 0x10000UL)
#define AHB_BASE            (PERIPH_BASE + 0x20000UL)

/* GPIO */
#define GPIOA_BASE          (APB2_BASE + 0x0800UL)
#define GPIOB_BASE          (APB2_BASE + 0x0C00UL)
#define GPIOC_BASE          (APB2_BASE + 0x1000UL)

/* AFIO */
#define AFIO_BASE           (APB2_BASE + 0x0000UL)

/* EXTI */
#define EXTI_BASE           (APB2_BASE + 0x0400UL)

/* TIM */
#define TIM2_BASE           (APB1_BASE + 0x0000UL)
#define TIM3_BASE           (APB1_BASE + 0x0400UL)
#define TIM5_BASE           (APB1_BASE + 0x0C00UL)

/* I2C */
#define I2C1_BASE           (APB1_BASE + 0x5400UL)

/* USART */
#define USART1_BASE         (APB2_BASE + 0x3800UL)

/* RCC */
#define RCC_BASE            (AHB_BASE + 0x1000UL)   /* 0x40021000 */

/* FLASH */
#define FLASH_R_BASE        (AHB_BASE + 0x2000UL)   /* 0x40022000 */

/* ========================= GPIO ========================= */
/*
 * F103 GPIO: CRL (pins 0-7), CRH (pins 8-15)
 * Each pin's 4-bit nibble: MODE[1:0] | CNF[1:0]
 *   MODE: 00=input, 01=out 10MHz, 10=out 2MHz, 11=out 50MHz
 *   CNF (output): 00=push-pull, 01=open-drain, 10=alt func pp, 11=alt func od
 *   CNF (input):  00=analog, 01=floating, 10=pull-up/down
 */
typedef struct {
    volatile uint32_t CRL;
    volatile uint32_t CRH;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t BRR;
    volatile uint32_t LCKR;
} GPIO_TypeDef;

#define GPIOA               ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB               ((GPIO_TypeDef *)GPIOB_BASE)
#define GPIOC               ((GPIO_TypeDef *)GPIOC_BASE)

/* GPIO CRL/CRH nibble macros: pin=0-7→CRL, pin=8-15→CRH */
#define GPIO_CR_MODE_INPUT          0x0UL      /* 00 */
#define GPIO_CR_MODE_OUT_10MHz      0x1UL      /* 01 */
#define GPIO_CR_MODE_OUT_2MHz       0x2UL      /* 10 */
#define GPIO_CR_MODE_OUT_50MHz      0x3UL      /* 11 */

#define GPIO_CR_CNF_ANA             0x0UL      /* 00 (input mode) */
#define GPIO_CR_CNF_FLOAT           0x1UL      /* 01 (input mode) */
#define GPIO_CR_CNF_PUPD            0x2UL      /* 10 (input mode) */
#define GPIO_CR_CNF_PP              0x0UL      /* 00 (output mode) */
#define GPIO_CR_CNF_OD              0x1UL      /* 01 (output mode) */
#define GPIO_CR_CNF_AF_PP           0x2UL      /* 10 (output mode) */
#define GPIO_CR_CNF_AF_OD           0x3UL      /* 11 (output mode) */

/* Shorthand: construct a CRL/CRH nibble value */
#define GPIO_CRL_PIN_CFG(mode, cnf) (((cnf) << 2) | (mode))

/* BSRR bit positions */
#define GPIO_BSRR_BR(x)  ((x) + 16)

/* ========================= AFIO ========================= */
typedef struct {
    volatile uint32_t EVCR;
    volatile uint32_t MAPR;
    volatile uint32_t EXTICR[4];      /* EXTI source selection */
    uint32_t RESERVED;
    volatile uint32_t MAPR2;
} AFIO_TypeDef;

#define AFIO                ((AFIO_TypeDef *)AFIO_BASE)

/* ========================= EXTI ========================= */
typedef struct {
    volatile uint32_t IMR;
    volatile uint32_t EMR;
    volatile uint32_t RTSR;
    volatile uint32_t FTSR;
    volatile uint32_t SWIER;
    volatile uint32_t PR;
} EXTI_TypeDef;

#define EXTI                ((EXTI_TypeDef *)EXTI_BASE)

/* ========================= TIM ========================= */
typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SMCR;
    volatile uint32_t DIER;
    volatile uint32_t SR;
    volatile uint32_t EGR;
    volatile uint32_t CCMR1;
    volatile uint32_t CCMR2;
    volatile uint32_t CCER;
    volatile uint32_t CNT;
    volatile uint32_t PSC;
    volatile uint32_t ARR;
    volatile uint32_t RESERVED0;
    volatile uint32_t CCR1;
    volatile uint32_t CCR2;
    volatile uint32_t CCR3;
    volatile uint32_t CCR4;
    volatile uint32_t RESERVED1;
    volatile uint32_t DCR;
    volatile uint32_t DMAR;
} TIM_TypeDef;

#define TIM2                ((TIM_TypeDef *)TIM2_BASE)
#define TIM3                ((TIM_TypeDef *)TIM3_BASE)
#define TIM5                ((TIM_TypeDef *)TIM5_BASE)

/* TIM CR1 */
#define TIM_CR1_CEN         (1UL << 0)
#define TIM_CR1_UDIS        (1UL << 1)
#define TIM_CR1_URS         (1UL << 2)
#define TIM_CR1_OPM         (1UL << 3)
#define TIM_CR1_DIR         (1UL << 4)
#define TIM_CR1_CMS_Msk     (3UL << 5)
#define TIM_CR1_ARPE        (1UL << 7)

/* TIM CR2 */
#define TIM_CR2_CCDS        (1UL << 3)
#define TIM_CR2_MMS_Msk     (7UL << 4)

/* TIM DIER */
#define TIM_DIER_UIE        (1UL << 0)
#define TIM_DIER_CC1IE      (1UL << 1)
#define TIM_DIER_CC2IE      (1UL << 2)
#define TIM_DIER_CC3IE      (1UL << 3)
#define TIM_DIER_CC4IE      (1UL << 4)
#define TIM_DIER_TIE        (1UL << 6)

/* TIM SR */
#define TIM_SR_UIF          (1UL << 0)
#define TIM_SR_CC1IF        (1UL << 1)
#define TIM_SR_CC2IF        (1UL << 2)
#define TIM_SR_CC3IF        (1UL << 3)
#define TIM_SR_CC4IF        (1UL << 4)
#define TIM_SR_TIF          (1UL << 6)
#define TIM_SR_CC1OF        (1UL << 9)
#define TIM_SR_CC2OF        (1UL << 10)
#define TIM_SR_CC3OF        (1UL << 11)
#define TIM_SR_CC4OF        (1UL << 12)

/* TIM EGR */
#define TIM_EGR_UG          (1UL << 0)

/* TIM CCMR1 (output mode) */
#define TIM_CCMR1_CC1S_Msk (3UL << 0)
#define TIM_CCMR1_OC1M_Msk (7UL << 4)
#define TIM_CCMR1_OC1M_PWM1 (6UL << 4)
#define TIM_CCMR1_OC1PE    (1UL << 3)
#define TIM_CCMR1_OC1FE    (1UL << 2)

/* TIM CCMR2 (output mode) */
#define TIM_CCMR2_CC3S_Msk (3UL << 0)
#define TIM_CCMR2_OC3M_Msk (7UL << 4)
#define TIM_CCMR2_OC3M_PWM1 (6UL << 4)
#define TIM_CCMR2_OC3PE    (1UL << 3)
#define TIM_CCMR2_OC3FE    (1UL << 2)

/* TIM CCER */
#define TIM_CCER_CC1E      (1UL << 0)
#define TIM_CCER_CC1P      (1UL << 1)
#define TIM_CCER_CC2E      (1UL << 4)
#define TIM_CCER_CC2P      (1UL << 5)
#define TIM_CCER_CC3E      (1UL << 8)
#define TIM_CCER_CC3P      (1UL << 9)
#define TIM_CCER_CC4E      (1UL << 12)
#define TIM_CCER_CC4P      (1UL << 13)

/* ========================= I2C ========================= */
typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t OAR1;
    volatile uint32_t OAR2;
    volatile uint32_t DR;
    volatile uint32_t SR1;
    volatile uint32_t SR2;
    volatile uint32_t CCR;
    volatile uint32_t TRISE;
} I2C_TypeDef;

#define I2C1                ((I2C_TypeDef *)I2C1_BASE)

#define I2C_CR1_PE          (1UL << 0)
#define I2C_CR1_START       (1UL << 8)
#define I2C_CR1_STOP        (1UL << 9)
#define I2C_CR1_ACK         (1UL << 10)

#define I2C_CR2_FREQ_Msk    (0x3FUL << 0)
#define I2C_CR2_FREQ_Pos    0
#define I2C_CR2_ITBUFEN     (1UL << 10)

#define I2C_SR1_SB          (1UL << 0)
#define I2C_SR1_ADDR        (1UL << 1)
#define I2C_SR1_BTF         (1UL << 2)
#define I2C_SR1_TXE         (1UL << 7)

#define I2C_SR2_BUSY        (1UL << 1)

#define I2C_CCR_CCR_Msk     (0xFFFUL << 0)
#define I2C_CCR_CCR_Pos     0
#define I2C_CCR_FS          (1UL << 15)

/* ========================= USART ========================= */
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
    volatile uint32_t GTPR;
} USART_TypeDef;

#define USART1              ((USART_TypeDef *)USART1_BASE)

#define USART_SR_TXE        (1UL << 7)
#define USART_SR_RXNE       (1UL << 5)
#define USART_SR_TC         (1UL << 6)

#define USART_CR1_SBK       (1UL << 0)
#define USART_CR1_RE        (1UL << 2)
#define USART_CR1_TE        (1UL << 3)
#define USART_CR1_IDLEIE    (1UL << 4)
#define USART_CR1_RXNEIE    (1UL << 5)
#define USART_CR1_TCIE      (1UL << 6)
#define USART_CR1_TXEIE     (1UL << 7)
#define USART_CR1_PEIE      (1UL << 8)
#define USART_CR1_PS        (1UL << 9)
#define USART_CR1_PCE       (1UL << 10)
#define USART_CR1_WAKE      (1UL << 11)
#define USART_CR1_M         (1UL << 12)
#define USART_CR1_UE        (1UL << 13)
#define USART_CR1_OVER8     (1UL << 15)

/* ========================= RCC ========================= */
typedef struct {
    volatile uint32_t CR;           /* 0x00 */
    volatile uint32_t CFGR;         /* 0x04 */
    volatile uint32_t CIR;          /* 0x08 */
    volatile uint32_t APB2RSTR;     /* 0x0C */
    volatile uint32_t APB1RSTR;     /* 0x10 */
    volatile uint32_t AHBENR;       /* 0x14 (F1: AHBENR, not AHB1ENR!) */
    volatile uint32_t APB2ENR;      /* 0x18 */
    volatile uint32_t APB1ENR;      /* 0x1C */
    volatile uint32_t BDCR;         /* 0x20 */
    volatile uint32_t CSR;          /* 0x24 */
} RCC_TypeDef;

#define RCC                 ((RCC_TypeDef *)RCC_BASE)

/* RCC CR bits */
#define RCC_CR_HSI_ON       (1UL << 0)
#define RCC_CR_HSI_RDY      (1UL << 1)
#define RCC_CR_HSE_ON       (1UL << 16)
#define RCC_CR_HSE_RDY      (1UL << 17)
#define RCC_CR_PLL_ON       (1UL << 24)
#define RCC_CR_PLL_RDY      (1UL << 25)

/* RCC CFGR bits */
#define RCC_CFGR_SW_Msk     (3UL << 0)
#define RCC_CFGR_SW_Pos     0
#define RCC_CFGR_SW_HSI     (0UL << 0)
#define RCC_CFGR_SW_HSE     (1UL << 0)
#define RCC_CFGR_SW_PLL     (2UL << 0)

#define RCC_CFGR_SWS_Msk    (3UL << 2)
#define RCC_CFGR_SWS_Pos    2
#define RCC_CFGR_SWS_HSI    (0UL << 2)
#define RCC_CFGR_SWS_HSE    (1UL << 2)
#define RCC_CFGR_SWS_PLL    (2UL << 2)

#define RCC_CFGR_HPRE_Msk   (0xFUL << 4)
#define RCC_CFGR_HPRE_Pos   4
#define RCC_CFGR_HPRE_DIV1  (0UL << 4)
#define RCC_CFGR_HPRE_DIV2  (8UL << 4)

#define RCC_CFGR_PPRE1_Msk  (7UL << 8)
#define RCC_CFGR_PPRE1_Pos  8
#define RCC_CFGR_PPRE1_DIV1 (0UL << 8)
#define RCC_CFGR_PPRE1_DIV2 (4UL << 8)

#define RCC_CFGR_PPRE2_Msk  (7UL << 11)
#define RCC_CFGR_PPRE2_Pos  11
#define RCC_CFGR_PPRE2_DIV1 (0UL << 11)
#define RCC_CFGR_PPRE2_DIV2 (4UL << 11)

/* RCC CFGR PLL bits (F103: PLL config in CFGR, not PLLCFGR) */
#define RCC_CFGR_PLLSRC     (1UL << 16)
#define RCC_CFGR_PLLXTPRE   (1UL << 17)
#define RCC_CFGR_PLLMUL_Msk (0xFUL << 18)
#define RCC_CFGR_PLLMUL_Pos 18
#define RCC_CFGR_PLLMUL2   (0UL << 18)
#define RCC_CFGR_PLLMUL3   (1UL << 18)
#define RCC_CFGR_PLLMUL4   (2UL << 18)
#define RCC_CFGR_PLLMUL5   (3UL << 18)
#define RCC_CFGR_PLLMUL6   (4UL << 18)
#define RCC_CFGR_PLLMUL7   (5UL << 18)
#define RCC_CFGR_PLLMUL8   (6UL << 18)
#define RCC_CFGR_PLLMUL9   (7UL << 18)
#define RCC_CFGR_PLLMUL10  (8UL << 18)
#define RCC_CFGR_PLLMUL11  (9UL << 18)
#define RCC_CFGR_PLLMUL12  (10UL << 18)
#define RCC_CFGR_PLLMUL13  (11UL << 18)
#define RCC_CFGR_PLLMUL14  (12UL << 18)
#define RCC_CFGR_PLLMUL15  (13UL << 18)
#define RCC_CFGR_PLLMUL16  (14UL << 18)

/* Clock enable bits */
/* F103: GPIOx clocks are on APB2, not AHB1! */
#define RCC_APB2ENR_AFIOEN     (1UL << 0)
#define RCC_APB2ENR_IOPAEN     (1UL << 2)
#define RCC_APB2ENR_IOPBEN     (1UL << 3)
#define RCC_APB2ENR_IOPCEN     (1UL << 4)
#define RCC_APB2ENR_USART1EN   (1UL << 14)

#define RCC_APB1ENR_TIM2EN     (1UL << 0)
#define RCC_APB1ENR_TIM3EN     (1UL << 1)
#define RCC_APB1ENR_TIM5EN     (1UL << 3)    /* RM0008: APB1ENR bit 3 = TIM5EN (non-connectivity) */
#define RCC_APB1ENR_I2C1EN     (1UL << 21)

/* Reset bits */
#define RCC_APB1RSTR_I2C1RST   (1UL << 21)

/* ========================= FLASH ========================= */
typedef struct {
    volatile uint32_t ACR;
    volatile uint32_t KEYR;
    volatile uint32_t OPTKEYR;
    volatile uint32_t SR;
    volatile uint32_t CR;
    volatile uint32_t AR;
    uint32_t RESERVED;
    volatile uint32_t OBR;
    volatile uint32_t WRPR;
} FLASH_TypeDef;

#define FLASH               ((FLASH_TypeDef *)FLASH_R_BASE)

/* FLASH ACR */
#define FLASH_ACR_LATENCY_Msk   (3UL << 0)
#define FLASH_ACR_LATENCY_0     (0UL << 0)    /* 0 wait, 0-24MHz */
#define FLASH_ACR_LATENCY_1     (1UL << 0)    /* 1 wait, 24-48MHz */
#define FLASH_ACR_LATENCY_2     (2UL << 0)    /* 2 wait, 48-72MHz */
#define FLASH_ACR_PRFTBE        (1UL << 4)    /* Prefetch buffer enable */

/* ========================= NVIC Interrupt Numbers ========================= */
/* Core-M3 fixed, same numbering as F407 for these peripherals */
#define TIM2_IRQn           28
#define TIM3_IRQn           29
#define EXTI0_IRQn          6

#ifdef __cplusplus
}
#endif

#endif /* STM32F103X_H */
