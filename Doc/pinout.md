# Prototype Pinout

Pin names are STM32 GPIO labels.

| Peripheral | Signal | GPIO | Function |
| --- | --- | --- | --- |
| X axis (M2) | STEP | PA6 | TIM3_CH1 |
| X axis (M2) | DIR | PB5 | GPIO output |
| X axis (M2) | EN | PB0 | Active-low GPIO output |
| Y axis (M1) | STEP | PA2 | TIM2_CH3 |
| Y axis (M1) | DIR | PB14 | GPIO output |
| Y axis (M1) | EN | PA1 | Active-low GPIO output |
| NEC receiver | OUT | PA0 | TIM5 TI1 input |
| SSD1306 | SCL | PB6 | I²C1 clock |
| SSD1306 | SDA | PB7 | I²C1 data |
| X encoder | SCK / MISO / MOSI / CS | PC0 / PC1 / PC2 / PC3 | Software SPI |
| Y encoder | SCK / MISO / MOSI / CS | PC5 / PC6 / PC7 / PC4 | Software SPI |
| Serial debug | TX / RX | PA9 / PA10 | USART1, 115200 baud, 8N1 |
| SWD | SWDIO / SWCLK | PA13 / PA14 | Debug probe |
| Boot diagnostic | Factory-mode input | PA11 | Internal pull-down |

Both TIM5 capture channels use TI1. The prototype also ties PA12 to PA0. The OLED uses 7-bit I²C address `0x3C`.

The DRV8825 modules are set to 1/16 microstepping with MODE2 high and MODE1 and MODE0 low. Direction is low for forward and high for reverse in firmware. The physical direction depends on motor phase wiring. Driver enable is high at idle.
