/**
 * CMSIS Cortex-M3 Core Peripheral Access Layer
 *
 * Minimal header providing only the registers and intrinsics
 * used by the current project.
 */
#ifndef CORE_CM3_H
#define CORE_CM3_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ── Memory mapping ── */
#define SCS_BASE            (0xE000E000UL)
#define SysTick_BASE        (SCS_BASE + 0x0010UL)
#define NVIC_BASE           (SCS_BASE + 0x0100UL)
#define SCB_BASE            (SCS_BASE + 0x0D00UL)

/* ── Interrupt intrinsics ── */
#define __DMB()             __asm__ volatile ("dmb" ::: "memory")
#define __DSB()             __asm__ volatile ("dsb" ::: "memory")
#define __ISB()             __asm__ volatile ("isb" ::: "memory")
#define __enable_irq()      __asm__ volatile ("cpsie i" ::: "memory")
#define __disable_irq()     __asm__ volatile ("cpsid i" ::: "memory")

/* ── NVIC ── */
typedef struct {
    volatile uint32_t ISER[8];
    uint32_t RESERVED0[24];
    volatile uint32_t ICER[8];
    uint32_t RESERVED1[24];
    volatile uint32_t ISPR[8];
    uint32_t RESERVED2[24];
    volatile uint32_t ICPR[8];
    uint32_t RESERVED3[24];
    volatile uint32_t IABR[8];
    uint32_t RESERVED4[56];
    volatile uint8_t  IP[240];
    uint32_t RESERVED5[644];
    volatile uint32_t STIR;
} NVIC_Type;

#define NVIC                ((NVIC_Type *)NVIC_BASE)

/* ── SCB (System Control Block) ── */
typedef struct {
    volatile uint32_t CPUID;
    volatile uint32_t ICSR;
    volatile uint32_t VTOR;
    volatile uint32_t AIRCR;
    volatile uint32_t SCR;
    volatile uint32_t CCR;
    volatile uint8_t  SHP[12];
    volatile uint32_t SHCSR;
    volatile uint32_t CFSR;
    volatile uint32_t HFSR;
    volatile uint32_t DFSR;
    volatile uint32_t MMFAR;
    volatile uint32_t BFAR;
    volatile uint32_t AFSR;
} SCB_Type;

#define SCB                 ((SCB_Type *)SCB_BASE)

/* SCB registers */
#define SCB_AIRCR_VECTKEY   (0x5FAUL << 16)
#define SCB_AIRCR_PRIGROUP_Msk  (7UL << 8)
#define SCB_AIRCR_SYSRESETREQ  (1UL << 2)

/* ── SysTick ── */
typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t LOAD;
    volatile uint32_t VAL;
    volatile uint32_t CALIB;
} SysTick_Type;

#define SysTick             ((SysTick_Type *)SysTick_BASE)

/* SysTick CTRL bits */
#define SysTick_CTRL_ENABLE_Msk     (1UL << 0)
#define SysTick_CTRL_TICKINT_Msk    (1UL << 1)
#define SysTick_CTRL_CLKSOURCE_Msk  (1UL << 2)
#define SysTick_CTRL_COUNTFLAG_Msk  (1UL << 16)

/* ── ITM ── */
extern volatile int32_t ITM_RxBuffer;

#define ITM_RXBUFFER_EMPTY  0x5AA55AA5UL

#ifdef __cplusplus
}
#endif

#endif /* CORE_CM3_H */
