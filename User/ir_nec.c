#include "ir_nec.h"
#include "stm32f103x.h"
#include <stddef.h>

#define TIM5_IRQn               50

#define NEC_TOL_PCT             30

#define NEC_LEADER_LOW          9000
#define NEC_BIT_LOW             563

#define NEC_LEADER_HIGH         4500
#define NEC_REPEAT_HIGH         2250
#define NEC_BIT0_HIGH           563
#define NEC_BIT1_HIGH           1688

typedef enum {
    IR_NEC_STATE_IDLE,
    IR_NEC_STATE_LEADER,
    IR_NEC_STATE_BITS,
} ir_nec_state_t;

static volatile ir_nec_state_t  ir_nec_state = IR_NEC_STATE_IDLE;
static volatile uint32_t        ir_nec_last_tick = 0;
static volatile uint16_t        ir_nec_addr = 0;
static volatile uint16_t        ir_nec_cmd = 0;
static volatile uint8_t         ir_nec_repeat = 0;
static volatile uint8_t         ir_nec_frame_ready = 0;
static uint32_t ir_nec_bit_count;
static uint32_t ir_nec_code;
static ir_nec_callback_t ir_nec_callback = NULL;

static uint32_t ir_nec_leader_tick = 0;

static inline uint8_t pulse_in_range(uint32_t pulse, uint32_t expected, uint32_t pct)
{
    uint32_t lo = expected - (expected * pct / 100);
    uint32_t hi = expected + (expected * pct / 100);
    return (pulse >= lo && pulse <= hi);
}

static void ir_nec_decode(uint32_t pulse)
{
    switch (ir_nec_state) {
    case IR_NEC_STATE_IDLE:
        if (pulse_in_range(pulse, NEC_LEADER_LOW, NEC_TOL_PCT)) {
            ir_nec_state = IR_NEC_STATE_LEADER;
            ir_nec_leader_tick = TIM5->CNT;
        }
        break;

    case IR_NEC_STATE_LEADER:
        if (pulse_in_range(pulse, NEC_LEADER_HIGH, NEC_TOL_PCT)) {
            ir_nec_state = IR_NEC_STATE_BITS;
            ir_nec_bit_count = 0;
            ir_nec_code = 0;
        } else if (pulse_in_range(pulse, NEC_REPEAT_HIGH, NEC_TOL_PCT)) {
            ir_nec_repeat = 1;
            ir_nec_frame_ready = 1;
            ir_nec_state = IR_NEC_STATE_IDLE;
        } else {

            uint32_t elapsed = TIM5->CNT - ir_nec_leader_tick;
            if (pulse_in_range(elapsed, NEC_LEADER_HIGH, NEC_TOL_PCT)) {
                ir_nec_state = IR_NEC_STATE_BITS;
                ir_nec_bit_count = 0;
                ir_nec_code = 0;
            } else if (pulse_in_range(elapsed, NEC_REPEAT_HIGH, NEC_TOL_PCT)) {
                ir_nec_repeat = 1;
                ir_nec_frame_ready = 1;
                ir_nec_state = IR_NEC_STATE_IDLE;
            } else if (elapsed > (NEC_LEADER_HIGH + NEC_LEADER_HIGH * NEC_TOL_PCT / 100)) {

                ir_nec_state = IR_NEC_STATE_IDLE;
            }

        }
        break;

    case IR_NEC_STATE_BITS:
        if (ir_nec_bit_count & 1) {
            if (pulse_in_range(pulse, NEC_BIT0_HIGH, NEC_TOL_PCT)) {
                /* Bit = 0 */
            } else if (pulse_in_range(pulse, NEC_BIT1_HIGH, NEC_TOL_PCT)) {
                ir_nec_code |= (1UL << (ir_nec_bit_count >> 1));
            } else {
                ir_nec_state = IR_NEC_STATE_IDLE;
                break;
            }
            ir_nec_bit_count++;

            if (ir_nec_bit_count >= 64) {
                uint16_t addr_raw  = (uint16_t)(ir_nec_code & 0xFF);
                uint16_t addr_inv  = (uint16_t)((ir_nec_code >> 8) & 0xFF);
                uint16_t cmd_raw   = (uint16_t)((ir_nec_code >> 16) & 0xFF);
                uint16_t cmd_inv   = (uint16_t)((ir_nec_code >> 24) & 0xFF);

                if ((addr_raw + addr_inv == 0xFF) && (cmd_raw + cmd_inv == 0xFF)) {
                    ir_nec_addr = addr_raw;
                    ir_nec_cmd  = cmd_raw;
                    ir_nec_repeat = 0;
                    ir_nec_frame_ready = 1;
                }
                ir_nec_state = IR_NEC_STATE_IDLE;
            }
        } else {
            if (pulse_in_range(pulse, NEC_BIT_LOW, NEC_TOL_PCT)) {
                ir_nec_bit_count++;
            } else {
                ir_nec_state = IR_NEC_STATE_IDLE;
            }
        }
        break;
    }
}

static inline void ir_process_edge(uint32_t capture)
{
    uint32_t pulse = (capture - ir_nec_last_tick) & 0xFFFFU;
    ir_nec_last_tick = capture;

    ir_nec_decode(pulse);
}

/* Both captures use PA0. Process the falling edge before the rising edge. */
void TIM5_IRQHandler(void)
{

    uint32_t sr        = TIM5->SR;
    uint32_t ccr1_snap = TIM5->CCR1;
    uint32_t ccr2_snap = TIM5->CCR2;

    if (sr & TIM_SR_CC2IF) {
        TIM5->SR = (uint16_t)(~(uint16_t)TIM_SR_CC2IF);
        ir_process_edge(ccr2_snap);
    }

    if (sr & TIM_SR_CC1IF) {
        TIM5->SR = (uint16_t)(~(uint16_t)TIM_SR_CC1IF);
        ir_process_edge(ccr1_snap);
    }
}

void IR_NEC_Init(ir_nec_callback_t callback)
{

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    (void)RCC->APB2ENR;

    /* Route the NEC receiver to PA0. The prototype also ties PA12 to PA0. */
    GPIOA->CRL &= ~(0xFUL << 0);
    GPIOA->CRL |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_INPUT, GPIO_CR_CNF_FLOAT) << 0);

    RCC->APB1ENR |= RCC_APB1ENR_TIM5EN;
    (void)RCC->APB1ENR;

    TIM5->PSC = 72UL - 1UL;
    TIM5->ARR = 0xFFFFFFFFUL;
    TIM5->CNT = 0;
    TIM5->EGR |= TIM_EGR_UG;
    TIM5->SR  = 0;

    /* TIM5 CH1 and CH2 capture opposite edges from the same TI1 input on PA0. */
    TIM5->CCMR1 = (1UL << 0) |          /* CC1S = 01 */
                  (2UL << 8);           /* CC2S = 10 */

    TIM5->CCER  = TIM_CCER_CC1E |
                  TIM_CCER_CC2E |
                  TIM_CCER_CC2P;

    TIM5->SR  = 0;
    TIM5->DIER = TIM_DIER_CC1IE |
                 TIM_DIER_CC2IE;

    TIM5->CR1 |= TIM_CR1_CEN;

    /* -- 3. NVIC: TIM5_IRQn (IRQ 50, ISER[1] bit 18) -- */
    NVIC->IP[TIM5_IRQn] = (1UL << 4);
    NVIC->ISER[1] = (1UL << (TIM5_IRQn - 32));

    ir_nec_last_tick = TIM5->CNT;
    ir_nec_state = IR_NEC_STATE_IDLE;
    ir_nec_frame_ready = 0;
    ir_nec_callback = callback;
}

void IR_NEC_Poll(void)
{
    if (ir_nec_frame_ready) {
        TIM5->DIER &= ~(TIM_DIER_CC1IE | TIM_DIER_CC2IE);
        __DMB();

        uint16_t addr   = ir_nec_addr;
        uint16_t cmd    = ir_nec_cmd;
        uint8_t  repeat = ir_nec_repeat;
        ir_nec_frame_ready = 0;

        __DMB();
        TIM5->DIER |= (TIM_DIER_CC1IE | TIM_DIER_CC2IE);

        if (ir_nec_callback) {
            ir_nec_callback(addr, cmd, repeat);
        }
    }
}

void IR_NEC_Deinit(void)
{
    TIM5->DIER &= ~(TIM_DIER_CC1IE | TIM_DIER_CC2IE);
    TIM5->CCER &= ~(TIM_CCER_CC1E | TIM_CCER_CC2E);
    NVIC->ICER[1] = (1UL << (TIM5_IRQn - 32));
    TIM5->CR1 &= ~TIM_CR1_CEN;
    ir_nec_state = IR_NEC_STATE_IDLE;
    ir_nec_frame_ready = 0;
    ir_nec_callback = NULL;
}
