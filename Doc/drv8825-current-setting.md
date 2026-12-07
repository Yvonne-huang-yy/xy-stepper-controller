# DRV8825 Bench Current Setting

The bench setup used 12 V DC, two-phase motors with 30 Ω phase resistance, and DRV8825 modules in 1/16 microstep mode. The recorded peak current target was 0.32 A per phase.

For the DRV8825, `I_TRIP = VREF / (5 × R_SENSE)`. An R100 sense resistor is 0.10 Ω, which gives a VREF of 0.16 V at the recorded target. Read the resistor marking on the module before applying this value. [DRV8825 datasheet](https://www.ti.com/lit/ds/symlink/drv8825.pdf)

| Sense resistor | VREF at 0.32 A |
| --- | --- |
| 0.10 Ω | 0.160 V |
| 0.15 Ω | 0.240 V |
| 0.22 Ω | 0.352 V |
| 0.25 Ω | 0.400 V |
| 0.33 Ω | 0.528 V |

Measure VREF against module ground. Switch off motor power before changing the motor wiring.
