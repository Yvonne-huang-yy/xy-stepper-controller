# MotorControl · X–Y Stepper Motor Controller

MotorControl drives a two-axis lead-screw platform with an STM32F103RCT6 and two DRV8825 stepper drivers. An NEC infrared remote commands 1 mm moves and continuous jogging. The OLED shows X and Y displacement, shaft angles, commanded speed and motor status.

## Motion demo

[![Animated preview of the X–Y motion demo](assets/motion-demo.gif)](assets/motion-demo.mp4)

[Watch the full demo with audio (MP4)](assets/motion-demo.mp4)

## Prototype

| Controller board | Powered prototype | Lead-screw model |
| --- | --- | --- |
| <img src="assets/controller-board.jpg" alt="Hand-wired controller with two DRV8825 modules" width="290"> | <img src="assets/powered-prototype.jpg" alt="Powered controller with OLED readout and infrared remote" width="290"> | <img src="assets/lead-screw-model.png" alt="CAD view of the lead-screw and carriage assembly" width="130"> |

## Controls

| Remote button | Axis | NEC command |
| --- | --- | --- |
| Left | X+ | `0x08` |
| Right | X− | `0x5A` |
| Up | Y+ | `0x18` |
| Down | Y− | `0x52` |

A tap commands 800 STEP pulses, equivalent to 1 mm at the configured scale. Holding a button for about one second starts continuous jogging. The command ramps from 1.5 kHz to 4 kHz over about two seconds. Continuous motion stops after the firmware goes more than 250 ms without a repeat frame.

The motors have a 1.8° full-step angle. At 1/16 microstepping and 4 mm lead, each STEP pulse corresponds to 0.00125 mm of nominal travel. The OLED calculates displacement from signed pulse counts and displays it to 0.1 mm. The MT6816CT encoders supply shaft angle readings. Position control is open loop.

## Build and flash

1. Open `Mot.uvprojx` in Keil µVision with Arm Compiler 6.24 and the `Keil::STM32F1xx_DFP@2.4.1` device pack installed.
2. Select `Target_1` and run **Rebuild**. The project writes `Objects/Mot.hex`.
3. Select your SWD probe in the target's **Debug** settings, then use **Flash → Download**. The board connections are listed in the [pinout](Doc/pinout.md).

The application is in `User/` with headers in `Inc/`. `MDK-ARM/` contains the startup file and scatter file used by the Keil target.

## Design notes

- [Original design brief](Doc/design-brief.md)
- [Firmware and motion timing](Doc/engineering-implementation.md)
- [Prototype wiring and pinout](Doc/pinout.md)
- [DRV8825 bench current setting](Doc/drv8825-current-setting.md)
