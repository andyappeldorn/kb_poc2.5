# POC2.5 Mainboard Key Mappings

Source: `2026-12-08-POC2p5_Mainboard_Key_Mappings.xlsx`, sheet `POC2P5_Keymaps`. Organized by AVR #, then Port, PTC Pin, and Key.

## Summary

| AVR # | Mapped Keys |
|---|---|
| [AVR1](#avr1) | 10 |
| [AVR2](#avr2) | 11 |
| [AVR3](#avr3) | 11 |
| [AVR4](#avr4) | 10 |
| [AVR5](#avr5) | 11 |
| [AVR6](#avr6) | 11 |
| [AVR7](#avr7) | 11 |
| [AVR8](#avr8) | 10 |
| **Total** | **85** |

## AVR Host I2C Connections

| SERCOM Index | Base Address | Offset Address |
|---|---|---|
| SERCOM2 (alt) | AVR1 | AVR2 |
| SERCOM4 (alt) | AVR3 | AVR4 |
| SERCOM1 | AVR5 | AVR6 |
| SERCOM0 | AVR7 | AVR8 |
- note: STEMMA is on SERCOM4 (alt) 
    - STEMMA_INT - PA00
    - STEMMA_GPIO - PA01

## AVR1

| Port | PTC Pin | Key |
|---|---|---|
| PA3 | XY3 | Down Arrow |
| PA4 | XY4 | Up Arrow |
| PA5 | XY5 | Right shift 1 |
| PA6 | XY6 | Right Shift 2 |
| PA7 | XY7 | Right Arrow |
| PC0 | XY48 | Enter |
| PC1 | XY49 | \| |
| PC2 | XY50 | Backspace |
| PD0 | XY51 | Delete |
| PD1 | XY16 | Insert |

## AVR2

| Port | PTC Pin | Key |
|---|---|---|
| PA3 | XY3 | /? |
| PA4 | XY4 | Left Arrow |
| PA5 | XY5 | P |
| PA6 | XY6 | 0 |
| PA7 | XY7 | F11 |
| PC0 | XY48 | " |
| PC1 | XY49 | [{ |
| PC2 | XY50 | -_ |
| PD0 | XY51 | F12 |
| PD1 | XY16 | += |
| PD2 | XY17 | ]} |

## AVR3

| Port | PTC Pin | Key |
|---|---|---|
| PA3 | XY3 | F8 |
| PA4 | XY4 | .> |
| PA5 | XY5 | Copilot |
| PA6 | XY6 | L |
| PA7 | XY7 | I |
| PC0 | XY48 | 8 |
| PC1 | XY49 | F9 |
| PC2 | XY50 | O |
| PD0 | XY51 | 7 |
| PD1 | XY16 | F10 |
| PD2 | XY17 | ;: |

## AVR4

| Port | PTC Pin | Key |
|---|---|---|
| PA3 | XY3 | N |
| PA4 | XY4 | H |
| PA5 | XY5 | Y |
| PA6 | XY6 | M |
| PA7 | XY7 | Right Alt |
| PC0 | XY48 | J |
| PC1 | XY49 | K |
| PC2 | XY50 | ,< |
| PD0 | XY51 | U |
| PD1 | XY16 | 7 |

## AVR5

| Port | PTC Pin | Key |
|---|---|---|
| PA3 | XY3 | `~ |
| PA4 | XY4 | Tab |
| PA5 | XY5 | Caps Lock |
| PA6 | XY6 | Left Cntrl |
| PA7 | XY7 | Left Shift 1 |
| PC0 | XY48 | Left Shift 2 |
| PC1 | XY49 | ESC |
| PC2 | XY50 | F1 |
| PD0 | XY51 | 1 |
| PD1 | XY16 | FN |
| PD2 | XY17 | F2 |

## AVR6

| Port | PTC Pin | Key |
|---|---|---|
| PA3 | XY3 | Q |
| PA4 | XY4 | 2 |
| PA5 | XY5 | F3 |
| PA6 | XY6 | A |
| PA7 | XY7 | W |
| PC0 | XY48 | Z |
| PC1 | XY49 | 3 |
| PC2 | XY50 | F4 |
| PD0 | XY51 | Win Key |
| PD1 | XY16 | S |
| PD2 | XY17 | E |

## AVR7

| Port | PTC Pin | Key |
|---|---|---|
| PA3 | XY3 | 4 |
| PA4 | XY4 | 5 |
| PA5 | XY5 | X |
| PA6 | XY6 | D |
| PA7 | XY7 | R |
| PC0 | XY48 | 5 |
| PC1 | XY49 | F6 |
| PC2 | XY50 | Left Alt |
| PD0 | XY51 | C |
| PD1 | XY16 | F |
| PD2 | XY17 | T |

## AVR8

| Port | PTC Pin | Key |
|---|---|---|
| PA3 | XY3 | 6 |
| PA4 | XY4 | F7 |
| PA5 | XY5 | V |
| PA6 | XY6 | G |
| PA7 | XY7 | B |
| PC0 | XY48 | SB1 |
| PC1 | XY49 | SB2 |
| PC2 | XY50 | SB3 |
| PD0 | XY51 | SB4 |
| PD1 | XY16 | SB5 |

## Notes

- Keys `5` (AVR7, PA4 and PC0 rows) and `7` (AVR4 PD1, AVR3 PD0) each appear twice in the source. Please verify these against the keyboard layout.
- FPC connector pins with no AVR assignment in the sheet (blank rows) are omitted: 1, 9, 17, 24, 32, 40, 50 (first connector) and 1, 9, 16, 23, 27, 29, 39, 50 (second connector).
- Each AVR uses PTC pins XY3-XY7, XY48-XY51, XY16, and XY17 (AVR1, AVR4 and AVR8 stop at XY16).

## Keyboard Key Map

![POC2.5 Keyboard Key Map](POC2p5_KeyboardKeyMap.png)
