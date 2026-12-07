# Original Design Brief

Design an open-loop position controller for a two-axis lead-screw stage using an MSP430 and two STK672-040 stepper drivers. The system supply is 36 V DC. Each two-phase motor has a 1.8° full-step angle. At 0.02 mm of travel per full step, a 1 mm move requires 50 pulses. The specified pulse frequency is 500 Hz to 4 kHz.

| Button | Requested move |
| --- | --- |
| K1 | X +1 mm |
| K2 | X −1 mm |
| K3 | Y +1 mm |
| K4 | Y −1 mm |

K4 denotes Y− in the table because the brief repeats K3 for both Y directions. Holding a direction button commands continuous travel until release. The controller must display the step count and the resulting X or Y displacement during motion.

The bench prototype uses the STM32F103RCT6, DRV8825 modules and NEC remote controls. Its firmware counts microstep pulses and shows their equivalent displacement, encoder angles, speed and status. The archived DRV8825 setup records a 12 V bench supply.
