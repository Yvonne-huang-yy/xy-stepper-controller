/* Timer-driven STEP outputs for two DRV8825 drivers. */
#include "stepper.h"
#include "stm32f103x.h"
#include "core_cm3.h"

#define M1_STEP_GPIO        GPIOA
#define M1_STEP_PIN         2
#define M1_DIR_GPIO         GPIOB
#define M1_DIR_PIN          14
#define M1_TIM              TIM2
#define M1_IRQn             TIM2_IRQn

#define M2_STEP_GPIO        GPIOA
#define M2_STEP_PIN         6
#define M2_DIR_GPIO         GPIOB
#define M2_DIR_PIN          5
#define M2_TIM              TIM3
#define M2_IRQn             TIM3_IRQn

/* The DRV8825 enable inputs are active low. */
#define M1_EN_GPIO          GPIOA
#define M1_EN_PIN           1
#define M2_EN_GPIO          GPIOB
#define M2_EN_PIN           0

static const uint16_t m_accel_freqs[STEPPER_ACCEL_STEPS] = {
    500, 600, 700, 800, 900, 1000, 1100, 1200, 1300, 1500
};

static volatile int32_t m_pulses[2] = {0, 0};

static struct {
    uint8_t  active;
    uint8_t  step;
    uint32_t step_pulses;
    uint32_t total_pulses;
} m_accel[2];

/* Signed position and dispatched-pulse counters. */
static int32_t          m_position[2]       = {0, 0};
static volatile uint32_t m_dispatched[2]     = {0, 0};
static uint8_t          m_current_dir[2]    = {STEPPER_DIR_FWD, STEPPER_DIR_FWD};
static uint16_t         m_current_freq[2]   = {0, 0};
static uint8_t          m_stalled[2]        = {0, 0};

/* Configure STEP as an alternate-function push-pull output. */
static void gpio_af_init(GPIO_TypeDef *port, uint8_t pin)
{
    volatile uint32_t *reg;
    uint32_t shift;

    if (pin < 8) {
        reg   = &port->CRL;
        shift = pin * 4;
    } else {
        reg   = &port->CRH;
        shift = (pin - 8) * 4;
    }

    /* AF push-pull output 50MHz: MODE=11, CNF=10 */
    *reg &= ~(0xFUL << shift);
    *reg |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_OUT_50MHz, GPIO_CR_CNF_AF_PP) << shift);
}

/* Configure DIR as a push-pull output. */
static void gpio_out_init(GPIO_TypeDef *port, uint8_t pin)
{
    volatile uint32_t *reg;
    uint32_t shift;

    if (pin < 8) {
        reg   = &port->CRL;
        shift = pin * 4;
    } else {
        reg   = &port->CRH;
        shift = (pin - 8) * 4;
    }

    /* Push-pull output 50MHz: MODE=11, CNF=00 */
    *reg &= ~(0xFUL << shift);
    *reg |= (GPIO_CRL_PIN_CFG(GPIO_CR_MODE_OUT_50MHz, GPIO_CR_CNF_PP) << shift);
}

static void en_set_active(uint8_t motor, uint8_t active)
{
    if (motor == STEPPER_M1) {
        if (active)
            M1_EN_GPIO->BSRR = (1UL << (M1_EN_PIN + 16));   /* EN=0 */
        else
            M1_EN_GPIO->BSRR = (1UL << M1_EN_PIN);          /* EN=1 */
    } else {
        if (active)
            M2_EN_GPIO->BSRR = (1UL << (M2_EN_PIN + 16));   /* EN=0 */
        else
            M2_EN_GPIO->BSRR = (1UL << M2_EN_PIN);          /* EN=1 */
    }
}

static void pwm_start(TIM_TypeDef *tim, uint16_t freq_hz, uint8_t motor)
{
    en_set_active(motor, 1);
    uint32_t arr = (1000000UL + (uint32_t)freq_hz / 2) / (uint32_t)freq_hz;

    m_current_freq[motor] = freq_hz;
    tim->ARR = arr;
    if (motor == STEPPER_M1) {
        tim->CCR3 = arr / 2;
    } else {
        tim->CCR1 = arr / 2;
    }

    tim->EGR |= TIM_EGR_UG;
    tim->SR  = 0;

    tim->DIER |= TIM_DIER_UIE;
    tim->CR1  |= (TIM_CR1_CEN | TIM_CR1_ARPE);
}

static void pwm_stop(TIM_TypeDef *tim, uint8_t motor)
{
    tim->DIER &= ~TIM_DIER_UIE;
    tim->CR1  &= ~TIM_CR1_CEN;
    en_set_active(motor, 0);
}

static void pwm_set_freq(TIM_TypeDef *tim, uint8_t motor, uint16_t freq_hz)
{
    uint32_t arr = (1000000UL + (uint32_t)freq_hz / 2) / (uint32_t)freq_hz;
    m_current_freq[motor] = freq_hz;
    tim->ARR = arr;
    if (motor == STEPPER_M1) {
        tim->CCR3 = arr / 2;
    } else {
        tim->CCR1 = arr / 2;
    }
}

void STEPPER_Init(void)
{

    RCC->APB2ENR |= (RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN);
    RCC->APB1ENR |= (RCC_APB1ENR_TIM2EN | RCC_APB1ENR_TIM3EN);
    (void)RCC->APB1ENR;

    /* Use the default TIM3_CH1 route on PA6. No remap is needed. */

    gpio_af_init(M1_STEP_GPIO, M1_STEP_PIN);   /* PA2 = TIM2_CH3 */
    gpio_af_init(M2_STEP_GPIO, M2_STEP_PIN);   /* PB4 = TIM3_CH1 */

    gpio_out_init(M1_DIR_GPIO, M1_DIR_PIN);     /* PB14 = M1 DIR */
    gpio_out_init(M2_DIR_GPIO, M2_DIR_PIN);     /* PB5  = M2 DIR */

    M1_DIR_GPIO->BSRR = (1UL << (M1_DIR_PIN + 16));
    M2_DIR_GPIO->BSRR = (1UL << (M2_DIR_PIN + 16));

    gpio_out_init(M1_EN_GPIO, M1_EN_PIN);       /* PA1 = M1 EN */
    gpio_out_init(M2_EN_GPIO, M2_EN_PIN);       /* PB0 = M2 EN */
    M1_EN_GPIO->BSRR = (1UL << M1_EN_PIN);      /* EN=1 */
    M2_EN_GPIO->BSRR = (1UL << M2_EN_PIN);

    /* 4. TIM2: PSC=71, CH3 PWM */
    TIM2->PSC   = 72UL - 1UL;
    TIM2->ARR   = 0xFFFF;
    TIM2->CCR3  = 0;
    TIM2->CCMR2 = (TIM_CCMR2_OC3M_PWM1 | TIM_CCMR2_OC3PE);
    TIM2->CCER  |= TIM_CCER_CC3E;
    TIM2->CR1   = TIM_CR1_ARPE;

    /* 5. TIM3: PSC=71, CH1 PWM */
    TIM3->PSC   = 72UL - 1UL;
    TIM3->ARR   = 0xFFFF;
    TIM3->CCR1  = 0;
    TIM3->CCMR1 = (TIM_CCMR1_OC1M_PWM1 | TIM_CCMR1_OC1PE);
    TIM3->CCER  |= TIM_CCER_CC1E;
    TIM3->CR1   = TIM_CR1_ARPE;

    NVIC->IP[TIM2_IRQn] = (2UL << 4);
    NVIC->IP[TIM3_IRQn] = (2UL << 4);
    NVIC->ISER[0] |= (1UL << TIM2_IRQn);
    NVIC->ISER[0] |= (1UL << TIM3_IRQn);
}

void STEPPER_Move(uint8_t motor, uint8_t dir, uint32_t pulses, uint16_t freq_hz)
{
    if (motor > STEPPER_M2) return;
    if (freq_hz < STEPPER_FREQ_MIN) freq_hz = STEPPER_FREQ_MIN;
    if (freq_hz > STEPPER_FREQ_MAX) freq_hz = STEPPER_FREQ_MAX;

    TIM_TypeDef *tim = (motor == STEPPER_M1) ? M1_TIM : M2_TIM;
    GPIO_TypeDef *dir_port = (motor == STEPPER_M1) ? M1_DIR_GPIO : M2_DIR_GPIO;
    uint8_t dir_pin = (motor == STEPPER_M1) ? M1_DIR_PIN : M2_DIR_PIN;

    m_accel[motor].active = 0;

    if (m_pulses[motor] != 0) {
        pwm_stop(tim, motor);
        m_pulses[motor] = 0;
    }

    if (dir == STEPPER_DIR_REV) {
        dir_port->BSRR = (1UL << dir_pin);
        m_current_dir[motor] = STEPPER_DIR_REV;
    } else {
        dir_port->BSRR = (1UL << (dir_pin + 16));
        m_current_dir[motor] = STEPPER_DIR_FWD;
    }

    m_dispatched[motor] = 0;
    m_pulses[motor] = (int32_t)pulses;
    pwm_start(tim, freq_hz, motor);
}

void STEPPER_MoveContinuous(uint8_t motor, uint8_t dir, uint16_t freq_hz)
{
    if (motor > STEPPER_M2) return;
    if (freq_hz < STEPPER_FREQ_MIN) freq_hz = STEPPER_FREQ_MIN;
    if (freq_hz > STEPPER_FREQ_MAX) freq_hz = STEPPER_FREQ_MAX;

    TIM_TypeDef *tim = (motor == STEPPER_M1) ? M1_TIM : M2_TIM;
    GPIO_TypeDef *dir_port = (motor == STEPPER_M1) ? M1_DIR_GPIO : M2_DIR_GPIO;
    uint8_t dir_pin = (motor == STEPPER_M1) ? M1_DIR_PIN : M2_DIR_PIN;

    m_accel[motor].active = 0;

    if (m_pulses[motor] != 0) {
        pwm_stop(tim, motor);
        m_pulses[motor] = 0;
    }

    if (dir == STEPPER_DIR_REV) {
        dir_port->BSRR = (1UL << dir_pin);
        m_current_dir[motor] = STEPPER_DIR_REV;
    } else {
        dir_port->BSRR = (1UL << (dir_pin + 16));
        m_current_dir[motor] = STEPPER_DIR_FWD;
    }

    m_dispatched[motor] = 0;
    m_pulses[motor] = STEPPER_MODE_CONTINUOUS;
    pwm_start(tim, freq_hz, motor);
}

void STEPPER_SetFrequency(uint8_t motor, uint16_t freq_hz)
{
    if (motor > STEPPER_M2) return;
    if (freq_hz < STEPPER_FREQ_MIN) freq_hz = STEPPER_FREQ_MIN;
    if (freq_hz > STEPPER_FREQ_MAX) freq_hz = STEPPER_FREQ_MAX;

    TIM_TypeDef *tim = (motor == STEPPER_M1) ? M1_TIM : M2_TIM;

    if (m_pulses[motor] != 0) {
        pwm_set_freq(tim, motor, freq_hz);
    }
}

void STEPPER_MoveAccel(uint8_t motor, uint8_t dir, uint32_t pulses)
{
    if (motor > STEPPER_M2) return;
    if (pulses == 0) return;

    TIM_TypeDef *tim = (motor == STEPPER_M1) ? M1_TIM : M2_TIM;
    GPIO_TypeDef *dir_port = (motor == STEPPER_M1) ? M1_DIR_GPIO : M2_DIR_GPIO;
    uint8_t dir_pin = (motor == STEPPER_M1) ? M1_DIR_PIN : M2_DIR_PIN;

    if (m_pulses[motor] > 0) {
        pwm_stop(tim, motor);
    }

    if (dir == STEPPER_DIR_REV) {
        dir_port->BSRR = (1UL << dir_pin);
        m_current_dir[motor] = STEPPER_DIR_REV;
    } else {
        dir_port->BSRR = (1UL << (dir_pin + 16));
        m_current_dir[motor] = STEPPER_DIR_FWD;
    }

    m_dispatched[motor] = 0;

    m_accel[motor].active       = 1;
    m_accel[motor].step         = 0;
    m_accel[motor].step_pulses  = pulses / STEPPER_ACCEL_STEPS;
    m_accel[motor].total_pulses = pulses;

    m_pulses[motor] = (int32_t)pulses;
    pwm_start(tim, m_accel_freqs[0], motor);
}

void STEPPER_AddPulses(uint8_t motor, uint32_t add_pulses, uint16_t freq_hz)
{
    if (motor > STEPPER_M2) return;
    if (add_pulses == 0) return;
    if (freq_hz > STEPPER_FREQ_MAX) freq_hz = STEPPER_FREQ_MAX;
    if (freq_hz < STEPPER_FREQ_MIN) freq_hz = STEPPER_FREQ_MIN;

    TIM_TypeDef *tim = (motor == STEPPER_M1) ? M1_TIM : M2_TIM;

    m_accel[motor].active = 0;
    if (m_pulses[motor] <= 0) return;

    pwm_set_freq(tim, motor, freq_hz);
    m_pulses[motor] += (int32_t)add_pulses;
}

void STEPPER_Stop(uint8_t motor)
{
    if (motor > STEPPER_M2) return;
    m_pulses[motor] = 0;
    m_current_freq[motor] = 0;
    if (motor == STEPPER_M1) {
        pwm_stop(M1_TIM, motor);
    } else {
        pwm_stop(M2_TIM, motor);
    }
}

uint8_t STEPPER_IsBusy(uint8_t motor)
{
    if (motor > STEPPER_M2) return 0;
    return (m_pulses[motor] > 0) ? 1 : 0;
}

/* Signed position and dispatched-pulse counters. */
int32_t STEPPER_GetPosition(uint8_t motor)
{
    if (motor > STEPPER_M2) return 0;
    return m_position[motor];
}

void STEPPER_ResetPosition(uint8_t motor)
{
    if (motor > STEPPER_M2) return;
    m_position[motor] = 0;
}

uint16_t STEPPER_GetFrequency(uint8_t motor)
{
    if (motor > STEPPER_M2) return 0;
    return m_current_freq[motor];
}

uint32_t STEPPER_GetAndClearDispatched(uint8_t motor)
{
    if (motor > STEPPER_M2) return 0;
    uint32_t d = m_dispatched[motor];
    m_dispatched[motor] = 0;
    return d;
}

uint8_t STEPPER_IsStalled(uint8_t motor)
{
    if (motor > STEPPER_M2) return 0;
    return m_stalled[motor];
}

void STEPPER_SetStall(uint8_t motor)
{
    if (motor > STEPPER_M2) return;
    m_stalled[motor] = 1;
}

void STEPPER_ClearStall(uint8_t motor)
{
    if (motor > STEPPER_M2) return;
    m_stalled[motor] = 0;
}

void STEPPER_StopAll(void)
{
    pwm_stop(M1_TIM, STEPPER_M1);
    pwm_stop(M2_TIM, STEPPER_M2);
    m_pulses[STEPPER_M1] = 0;
    m_pulses[STEPPER_M2] = 0;
    m_accel[STEPPER_M1].active = 0;
    m_accel[STEPPER_M2].active = 0;
    m_current_freq[STEPPER_M1] = 0;
    m_current_freq[STEPPER_M2] = 0;
}

static void stepper_isr_handler(TIM_TypeDef *tim, uint8_t motor)
{

    if (tim->SR & TIM_SR_UIF) {
        tim->SR = 0;

        if (m_pulses[motor] > 0) {
            m_pulses[motor]--;

            m_dispatched[motor]++;
            if (m_current_dir[motor] == STEPPER_DIR_FWD) {
                m_position[motor]++;
            } else {
                m_position[motor]--;
            }

            if (m_accel[motor].active && m_accel[motor].step < STEPPER_ACCEL_STEPS) {
                uint32_t done = m_accel[motor].total_pulses - (uint32_t)m_pulses[motor];
                uint32_t threshold = m_accel[motor].step_pulses * (m_accel[motor].step + 1);
                if (done >= threshold) {
                    uint16_t freq = m_accel_freqs[m_accel[motor].step];
                    pwm_set_freq(tim, motor, freq);
                    m_accel[motor].step++;
                }
            }

            if (m_pulses[motor] == 0) {
                m_accel[motor].active = 0;
                m_current_freq[motor] = 0;
                pwm_stop(tim, motor);
            }

        } else if (m_pulses[motor] == STEPPER_MODE_CONTINUOUS) {

            m_dispatched[motor]++;
            if (m_current_dir[motor] == STEPPER_DIR_FWD) {
                m_position[motor]++;
            } else {
                m_position[motor]--;
            }
        }
    }
}

void TIM2_IRQHandler(void)
{

    stepper_isr_handler(M1_TIM, STEPPER_M1);
}

void TIM3_IRQHandler(void)
{

    stepper_isr_handler(M2_TIM, STEPPER_M2);
}
