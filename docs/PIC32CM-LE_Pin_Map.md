# PIC32CM-LE Bridge Pin Map

**Device:** PIC32CM2532LE00048 (U18)

## I2C Buses (AVR Client Connections)

| AVR Pair | SERCOM | DRV_I2C_INDEX | SDA Pin | SCL Pin | Net Name | PMUX |
|----------|--------|---------------|---------|---------|----------|------|
| AVR 1, 2 | SERCOM4 | 3 | PA12 (pin 21) | PA13 (pin 22) | AVR_1_2_SDA / AVR_1_2_SCL | 0x33 (func D) |
| AVR 3, 4 | SERCOM2 | 2 | PA08 (pin 13) | PA09 (pin 14) | AVR_3_4_SDA_STEMMA / AVR_3_4_SCL_STEMMA | 0x33 (func D) |
| AVR 5, 6 | SERCOM1 | 1 | PA16 (pin 25) | PA17 (pin 26) | AVR_5_6_SDA / AVR_5_6_SCL | 0x22 (func C) |
| AVR 7, 8 | SERCOM0 | 0 | PA22 (pin 31) | PA23 (pin 32) | AVR_7_8_SDA / AVR_7_8_SCL | 0x22 (func C) |

- Each bus has two AVR-LA clients: base address 0x50, offset address 0x51
- Internal pull-ups enabled on all I2C pins via `F_I2C_EnablePullUps()` in tasks.c (no external pull-ups on board)
- PINCFG = PMUXEN (0x01) + PULLEN (0x04) = 0x05 at runtime

## AVR Enable Pins (Active High, Output, Latch High)

| AVR | Pin | Custom Name | PINCFG |
|-----|-----|-------------|--------|
| AVR 1 | PA10 (pin 15) | GPIO_AVR1_EN | Output |
| AVR 2 | PA05 (pin 10) | GPIO_AVR2_EN | Output |
| AVR 3 | PA04 (pin 9)  | GPIO_AVR3_EN | Output |
| AVR 4 | PB08 (pin 7)  | GPIO_AVR4_EN | Output |
| AVR 5 | PA14 (pin 23) | GPIO_AVR5_EN | Output |
| AVR 6 | PA18 (pin 27) | GPIO_AVR6_EN | Output |
| AVR 7 | PA20 (pin 29) | GPIO_AVR7_EN | Output |
| AVR 8 | PB22 (pin 37) | GPIO_AVR8_EN | Output |

All EN pins initialized high (AVRs enabled at boot).

## AVR Interrupt Pins (Active Low, Input with Pull-Up)

| AVR | Pin | Custom Name | PINCFG |
|-----|-----|-------------|--------|
| AVR 1 | PA11 (pin 16) | GPIO_AVR1_INT | Input, pull-up (0x06) |
| AVR 2 | PA07 (pin 12) | GPIO_AVR2_INT | Input, pull-up (0x06) |
| AVR 3 | PA06 (pin 11) | GPIO_AVR3_INT | Input, pull-up (0x06) |
| AVR 4 | PB09 (pin 8)  | GPIO_AVR4_INT | Input, pull-up (0x06) |
| AVR 5 | PA15 (pin 24) | GPIO_AVR5_INT | Input, pull-up (0x06) |
| AVR 6 | PA19 (pin 28) | GPIO_AVR6_INT | Input, pull-up (0x06) |
| AVR 7 | PA21 (pin 30) | GPIO_AVR7_INT | Input, pull-up (0x06) |
| AVR 8 | PB03 (pin 48) | GPIO_AVR8_INT | Input/Output, low (0x00, no pull-up) |

> **Note:** AVR8_INT (PB03) is configured differently — no pull-up, configured as In/Out with low latch. This may need attention if AVR8 is not populated (pin could float low, triggering false INT reads).

## USB

| Function | Pin | Net Name | Config |
|----------|-----|----------|--------|
| USB D-   | PA24 (pin 33) | USB_DM | Peripheral (USB) |
| USB D+   | PA25 (pin 34) | USB_DP | Peripheral (USB) |
| VBUS Sense | PA02 (pin 3) | USB_VBUS_SENSE | Input, pull-up |

## Other

| Function | Pin | Net Name | Direction | Config |
|----------|-----|----------|-----------|--------|
| MCU Sync | PA03 (pin 4) | GPIO_CAP_MCU_SYNC | Output, high | — |
| STEMMA INT | PA00 (pin 1) | GPIO_STEMMA_INT | Input | PMUX func A |
| STEMMA GPIO | PA01 (pin 2) | GPIO_STEMMA_GPIO | Input | PMUX func A |
| KB LED PWM | PB02 (pin 47) | PWM_KB_LED | TC2_WO0 | Peripheral |

## Debug

| Function | Pin | Net Name |
|----------|-----|----------|
| SWCLK | PA30 (pin 45) | SWCLK |
| SWDIO | PA31 (pin 46) | SWDIO |
| RESET | pin 40 | DEBUG_RESET (30K + 10K pull-up network) |

## Power

| Rail | Pins | Decoupling |
|------|------|------------|
| VDD (3.3V) | pin 18, pin 36 (VDD_2), pin 44 (VDD_3) | CA4, CA5, CA6 (1uF each) |
| AVDD | pin 6 | CA7 (10uF), CA8 (10uF), CA9 (1uF), CA10 (1uF) via ferrite L2 |
| VDDPLL | pin 20 | CA11 (0.1uF), CA12 (1uF) |
| VDDCORE | pin 41 (output via inductor L1 10uH) | CA13 (1uF), CA14 (0.1uF) |
| VDDOUT | pin 43 | — |
| VSS | pin 35 | — |
| AVSS | pin 19 | — |
| AVSSPLL | pin 17 | — |
| VSSCORE | pin 42 | — |
