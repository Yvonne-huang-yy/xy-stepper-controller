# Firmware and Motion Timing

The board runs at 72 MHz using an 8 MHz external crystal and the PLL. SysTick keeps a 1 ms timebase. TIM2 and TIM3 run at 1 MHz after prescaling and generate STEP pulses. Their update handlers track signed position and end finite moves when the requested pulse count is exhausted.

| Module | Responsibility |
| --- | --- |
| `User/main.c` | Remote command mapping, jog stages, release timeout and display loop |
| `User/stepper.c` | STEP PWM, DIR and EN control, start ramp and pulse counters |
| `User/ir_nec.c` | Both-edge capture on TIM5, NEC frame decoding and repeat handling |
| `User/mt68xx.c` | MT6816CT angle reads over two independent software SPI buses |
| `User/ssd1306.c`, `User/font.c` | 128 × 64 framebuffer, region updates and ASCII text rendering |
| `User/bsp_*.c` | Clock, I²C and serial setup |

## Motion profile

1. A complete direction frame starts an 800-pulse move. The timer ISR steps through ten setpoints from 500 Hz to 1,500 Hz.
2. Repeat frames received after the first second start continuous travel. The application steps through thirteen setpoints from 1,500 Hz to 4,000 Hz.
3. After the ramp, the motor runs at the last setpoint until the repeat timeout. The main loop checks the timeout, so stop timing also depends on the loop period.

## Position and readout

```text
STEP pulses/revolution = 200 × 16 = 3,200
STEP pulses/mm         = 3,200 / 4 = 800
Displacement (mm)      = signed pulse count / 800
Commanded RPM          = STEP frequency × 60 / 3,200
```

The display loop waits 50 ms after each pass. The signed position is relative to startup. Encoder angles are single-turn readings shown separately on the OLED. The application currently leaves the encoder-based stall check disabled.
