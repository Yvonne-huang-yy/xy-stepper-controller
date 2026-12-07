/* X–Y controller application: NEC remote, stepper jog, encoder readout and OLED. */
#include "bsp_rcc.h"
#include "bsp_i2c.h"
#include "bsp_uart.h"
#include "ssd1306.h"
#include "font.h"
#include "mt68xx.h"
#include "ir_nec.h"
#include "stepper.h"
#include "core_cm3.h"

/* SysTick provides the 1 ms system tick. */
static volatile uint32_t system_ms = 0;

void SysTick_Handler(void)
{

    system_ms++;
}

static void delay_ms(uint32_t ms)
{
    uint32_t start = system_ms;
    while ((system_ms - start) < ms);
}

#define STALL_MIN_PULSES    20

#define STALL_THRESHOLD     3
#define STALL_RATIO_NUM     1
#define STALL_RATIO_DEN     5       /* = 20% */

/* Each STEP pulse corresponds to 128/25 counts on a 14-bit encoder. */
#define ENC_PER_PULSE_NUM   128
#define ENC_PER_PULSE_DEN   25

typedef struct {
    uint8_t     motor;
    uint8_t     enc;
    uint16_t    prev_raw;
    uint8_t     stall_count;
    uint8_t     stalled;
} stall_ctx_t;

static stall_ctx_t g_stall_x = {
    .motor = STEPPER_M2, .enc = MT68XX_ENC_X, .prev_raw = 0, .stall_count = 0, .stalled = 0
};
static stall_ctx_t g_stall_y = {
    .motor = STEPPER_M1, .enc = MT68XX_ENC_Y, .prev_raw = 0, .stall_count = 0, .stalled = 0
};

/* PA11 is pulled low and sampled at startup for factory-mode reporting. */
static uint8_t g_factory_mode = 0;

static void FactoryMode_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    (void)RCC->APB2ENR;

    GPIOA->CRH &= ~(0xFUL << 12);
    GPIOA->CRH |= (0x8UL << 12);           /* CNF=10, MODE=00 */
    GPIOA->BRR = (1UL << 11);

    if (GPIOA->IDR & (1UL << 11)) {
        g_factory_mode = 1;
        BSP_UART_Puts("Factory Mode\r\n");
    }
}

/* Continuous jog ramps from 1,500 Hz to 4,000 Hz over two seconds. */
static const uint16_t m_hold_freqs[] = {
    1500, 1700, 1900, 2100, 2300, 2500,
    2700, 2900, 3100, 3300, 3500, 3700, 4000
};
#define HOLD_FREQ_COUNT  (sizeof(m_hold_freqs) / sizeof(m_hold_freqs[0]))
#define HOLD_RAMP_MS     2000UL

typedef enum {
    HOLD_IDLE       = 0,
    HOLD_SOFTSTART  = 1,
    HOLD_RAMP       = 2,
    HOLD_MAX        = 3
} hold_phase_t;

static struct {
    uint8_t     last_cmd;
    uint32_t    press_start_ms;
    uint32_t    last_repeat_ms;
    hold_phase_t phase;
    uint8_t     freq_idx;
} m_hold[2] = {0};

static void print_hold_freq(uint8_t motor, uint16_t freq)
{
    char buf[20];
    char *p = buf;
    *p++ = 'M'; *p++ = '0' + motor + 1; *p++ = ' ';
    uint16_t f = freq;
    if (f >= 1000) *p++ = '0' + f / 1000 % 10;
    *p++ = '0' + f / 100 % 10;
    *p++ = '0' + f / 10 % 10;
    *p++ = '0' + f % 10;
    *p++ = 'H'; *p++ = 'z'; *p++ = '\r'; *p++ = '\n';
    *p = '\0';
    BSP_UART_Puts(buf);
}

static void hex2char(uint8_t v, char *out)
{

    const char hex[] = "0123456789ABCDEF";
    out[0] = hex[(v >> 4) & 0x0F];
    out[1] = hex[v & 0x0F];
}

static void FmtAxisPos(char *buf, int32_t pulses, char axis)
{
    uint8_t neg = 0;
    if (pulses < 0) { neg = 1; pulses = -pulses; }
    uint32_t up = (uint32_t)pulses;
    uint32_t mm = up / 800;
    uint32_t tenth = (up % 800) * 10 / 800;

    buf[0] = axis;
    buf[1] = neg ? '-' : '+';
    buf[2] = '0' + (mm / 1000) % 10;
    buf[3] = '0' + (mm / 100) % 10;
    buf[4] = '0' + (mm / 10) % 10;
    buf[5] = '0' + mm % 10;
    buf[6] = '.';
    buf[7] = '0' + tenth;
}

static void FmtPositionXY(char *buf, int32_t px, int32_t py)
{
    FmtAxisPos(buf, px, 'X');
    buf[8] = ' ';
    FmtAxisPos(buf + 9, py, 'Y');
    buf[17] = '\0';
}

static void FmtAngle(char *buf, uint16_t raw_x, uint16_t raw_y)
{
    uint16_t deg_x = (uint16_t)((uint32_t)raw_x * 360UL / 16384UL);
    uint16_t deg_y = (uint16_t)((uint32_t)raw_y * 360UL / 16384UL);

    buf[0]  = 'A'; buf[1]  = 'N'; buf[2]  = 'G'; buf[3]  = 'X'; buf[4]  = '=';
    buf[5]  = '0' + deg_x / 100 % 10;
    buf[6]  = '0' + deg_x / 10 % 10;
    buf[7]  = '0' + deg_x % 10;
    buf[8]  = ' ';
    buf[9]  = 'A'; buf[10] = 'N'; buf[11] = 'G'; buf[12] = 'Y'; buf[13] = '=';
    buf[14] = '0' + deg_y / 100 % 10;
    buf[15] = '0' + deg_y / 10 % 10;
    buf[16] = '0' + deg_y % 10;
    buf[17] = '\0';
}

static void fmt_freq_field(char *buf, uint16_t freq)
{
    if (freq > 0) {
        if (freq >= 1000)
            buf[0] = '0' + (freq / 1000) % 10;
        else
            buf[0] = ' ';
        buf[1] = '0' + (freq / 100) % 10;
        buf[2] = '0' + (freq / 10) % 10;
        buf[3] = '0' + freq % 10;
        buf[4] = 'H';
        buf[5] = 'z';
    } else {
        buf[0] = 'S'; buf[1] = 'T'; buf[2] = 'O'; buf[3] = 'P';
        buf[4] = ' '; buf[5] = ' ';
    }
}

static void FmtSpeed6x8(char *buf, uint16_t f1, uint16_t f2)
{
    buf[0]  = 'M'; buf[1]  = '1'; buf[2]  = ':';
    fmt_freq_field(&buf[3], f2);
    buf[9]  = ' ';
    buf[10] = 'M'; buf[11] = '2'; buf[12] = ':';
    fmt_freq_field(&buf[13], f1);
    buf[19] = '\0';
}

static void FmtRpm6x8(char *buf, uint16_t f1, uint16_t f2)
{
    buf[0] = 'X'; buf[1] = ':'; buf[2] = ' ';
    if (f1 > 0) {
        uint16_t rpm1 = (uint16_t)((uint32_t)f1 * 60UL / 3200UL);
        if (rpm1 >= 100) {
            buf[3] = '0' + (rpm1 / 100) % 10;
            buf[4] = '0' + (rpm1 / 10) % 10;
        } else if (rpm1 >= 10) {
            buf[3] = ' ';
            buf[4] = '0' + (rpm1 / 10) % 10;
        } else {
            buf[3] = ' ';
            buf[4] = ' ';
        }
        buf[5] = '0' + rpm1 % 10;
    } else {
        buf[3] = '-'; buf[4] = '-'; buf[5] = '-';
    }
    buf[6] = ' '; buf[7] = ' ';
    buf[8] = 'Y'; buf[9] = ':'; buf[10] = ' ';
    if (f2 > 0) {
        uint16_t rpm2 = (uint16_t)((uint32_t)f2 * 60UL / 3200UL);
        if (rpm2 >= 100) {
            buf[11] = '0' + (rpm2 / 100) % 10;
            buf[12] = '0' + (rpm2 / 10) % 10;
        } else if (rpm2 >= 10) {
            buf[11] = ' ';
            buf[12] = '0' + (rpm2 / 10) % 10;
        } else {
            buf[11] = ' ';
            buf[12] = ' ';
        }
        buf[13] = '0' + rpm2 % 10;
    } else {
        buf[11] = '-'; buf[12] = '-'; buf[13] = '-';
    }
    buf[14] = '\0';
}

/* A direction command starts a 1 mm move. Repeat frames extend it into a continuous jog. */
static void ir_callback(uint16_t addr, uint16_t cmd, uint8_t repeat)
{
    char buf[20];

    buf[0] = 'I'; buf[1] = 'R'; buf[2] = ':'; buf[3] = ' ';
    buf[4] = 'c'; buf[5] = 'm'; buf[6] = 'd'; buf[7] = '='; buf[8] = '0';
    buf[9] = 'x'; buf[10] = '\0';
    BSP_UART_Puts(buf);
    hex2char((uint8_t)cmd, buf);
    buf[2] = '\0';
    BSP_UART_Puts(buf);
    if (repeat) BSP_UART_Puts(" repeat");
    BSP_UART_Puts("\r\n");

    uint8_t motion_motor;
    uint8_t motion_dir;

    switch (cmd) {
        case 0x18: motion_motor = STEPPER_M1; motion_dir = STEPPER_DIR_FWD; break;
        case 0x52: motion_motor = STEPPER_M1; motion_dir = STEPPER_DIR_REV; break;
        case 0x08: motion_motor = STEPPER_M2; motion_dir = STEPPER_DIR_FWD; break;
        case 0x5A: motion_motor = STEPPER_M2; motion_dir = STEPPER_DIR_REV; break;
        default:   return;
    }

    if (STEPPER_IsStalled(motion_motor)) {
        BSP_UART_Puts("Stalled!\r\n");
        return;
    }

    uint32_t now = system_ms;

    if (!repeat) {

        STEPPER_ClearStall(motion_motor);
        m_hold[motion_motor].last_cmd       = cmd;
        m_hold[motion_motor].press_start_ms = now;
        m_hold[motion_motor].last_repeat_ms = now;
        m_hold[motion_motor].phase          = HOLD_SOFTSTART;
        m_hold[motion_motor].freq_idx       = 0;
        STEPPER_MoveAccel(motion_motor, motion_dir, STEPPER_PULSES_PER_MM);
        BSP_UART_Puts("SoftStart\r\n");

    } else if (cmd == m_hold[motion_motor].last_cmd) {

        m_hold[motion_motor].last_repeat_ms = now;
        uint32_t elapsed = now - m_hold[motion_motor].press_start_ms;

        if (elapsed < 1000UL) {

            return;
        }

        if (m_hold[motion_motor].phase == HOLD_SOFTSTART) {

            m_hold[motion_motor].phase    = HOLD_RAMP;
            m_hold[motion_motor].freq_idx = 0;
            STEPPER_MoveContinuous(motion_motor, motion_dir, m_hold_freqs[0]);
            print_hold_freq(motion_motor, m_hold_freqs[0]);

        } else if (m_hold[motion_motor].phase == HOLD_RAMP) {

            uint32_t hold_elapsed = elapsed - 1000UL;
            uint8_t  idx = (uint8_t)(hold_elapsed * HOLD_FREQ_COUNT / HOLD_RAMP_MS);
            if (idx >= HOLD_FREQ_COUNT) idx = HOLD_FREQ_COUNT - 1;

            if (idx != m_hold[motion_motor].freq_idx) {
                m_hold[motion_motor].freq_idx = idx;
                uint16_t freq = m_hold_freqs[idx];
                STEPPER_SetFrequency(motion_motor, freq);
                print_hold_freq(motion_motor, freq);

                if (freq >= 4000) {
                    m_hold[motion_motor].phase = HOLD_MAX;
                }
            }
        }

    }
    /* A new direction is handled by its full NEC frame. */
}

int main(void)
{

    BSP_RCC_Config();                /* SYSCLK = 72MHz           */

    FactoryMode_Init();

    SysTick->LOAD = 72000UL - 1UL;
    SysTick->VAL  = 0UL;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
                    SysTick_CTRL_TICKINT_Msk   |
                    SysTick_CTRL_ENABLE_Msk;

    BSP_I2C1_Init();                 /* I2C1 = 400kHz (OLED)    */
    SSD1306_Init();
    delay_ms(10);

    MT68XX_SPI1_Init();
    MT68XX_SPI2_Init();
    BSP_USART1_Init();               /* USART1 = 115200         */

    IR_NEC_Init(ir_callback);
    STEPPER_Init();
    delay_ms(10);

    SSD1306_Clear();
    FONT_Print6x8(0, 0, "X+0000.0 Y+0000.0");
    FONT_Print6x8(0, 1, "ANGX=000 ANGY=000");
    FONT_Print6x8(0, 2, "M1:STOP  M2:STOP");
    FONT_Print6x8(0, 3, "X:--- Y:---");         /* Page 3: RPM */
    FONT_Print8x16(0, 2, "Status Running");
    SSD1306_UpdateScreen();

    BSP_UART_Puts("Stepper + Encoder + OLED Ready\r\n");

    uint8_t prev_alarm_all    = 0;
    uint8_t prev_stalled_all  = 0;
    uint8_t alarm_x, alarm_y;

    while (1) {
        IR_NEC_Poll();

        uint16_t raw_x = MT68XX_ReadAngle(MT68XX_ENC_X, &alarm_x);
        /* Stagger the encoder reads to reduce coupling through the supply. */
        { volatile uint32_t _d = 700UL; while (--_d); }
        uint16_t raw_y = MT68XX_ReadAngle(MT68XX_ENC_Y, &alarm_y);
        char buf[24];

        /* The stall check below is disabled in this build. */
        /*
        #define STALL_CHECK(ctx)  do { ... } while (0)
        STALL_CHECK(g_stall_x);
        STALL_CHECK(g_stall_y);
        #undef STALL_CHECK
        */

        /* Stop continuous motion when NEC repeat frames are absent for over 250 ms. */
        for (uint8_t _i = 0; _i < 2; _i++) {
            if (m_hold[_i].phase >= HOLD_RAMP &&
                (system_ms - m_hold[_i].last_repeat_ms > 250UL)) {
                STEPPER_Stop(_i);
                m_hold[_i].phase = HOLD_IDLE;
                BSP_UART_Puts("Release\r\n");
            }
        }

        {
            int32_t px = STEPPER_GetPosition(STEPPER_M2);
            int32_t py = STEPPER_GetPosition(STEPPER_M1);
            uint16_t f1 = STEPPER_GetFrequency(STEPPER_M1);
            uint16_t f2 = STEPPER_GetFrequency(STEPPER_M2);

            FmtPositionXY(buf, px, py);
            FONT_Print6x8(0, 0, buf);
            SSD1306_UpdateRegion(0, 127, 0, 0);

            FmtAngle(buf, raw_x, raw_y);
            FONT_Print6x8(0, 1, buf);
            SSD1306_UpdateRegion(0, 127, 1, 1);

            /* Page 2: Motor speed */
            FmtSpeed6x8(buf, f1, f2);
            FONT_Print6x8(0, 2, buf);
            SSD1306_UpdateRegion(0, 127, 2, 2);

            FmtRpm6x8(buf, f2, f1);    /* buf: X=f2(M2), Y=f1(M1) */
            FONT_Print6x8(0, 3, buf);
            SSD1306_UpdateRegion(0, 127, 3, 3);

            uint8_t stalled_all = g_stall_x.stalled | g_stall_y.stalled;
            uint8_t alarm_all   = alarm_x | alarm_y;
            if (alarm_all != prev_alarm_all || stalled_all != prev_stalled_all) {
                prev_alarm_all   = alarm_all;
                prev_stalled_all = stalled_all;
                if (alarm_all) {
                    FONT_Print8x16(0, 2, "Status NO MAG");
                } else if (stalled_all) {
                    FONT_Print8x16(0, 2, "Status STALL! ");
                } else {
                    FONT_Print8x16(0, 2, "Status Running");
                }
                SSD1306_UpdateRegion(0, 127, 4, 5);
            }
        }

        delay_ms(50);
    }
}
