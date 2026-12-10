# IMPORTANT: Boolean board Pmod pins

Board: RealDigital Boolean, FPGA `xc7s50csga324-1`. Recorded 2026-12-05.

## PmodB (verified)

Verified by grounding each header pin and watching the matching LED.

| Header pin | FPGA pin | Header pin | FPGA pin |
|:---:|:---:|:---:|:---:|
| 1 | B15 | 7 | B16 |
| 2 | A15 | 8 | A16 |
| 3 | B17 | 9 | C17 |
| 4 | A17 | 10 | B18 |
| 5 | GND | 11 | GND |
| 6 | 3V3 | 12 | 3V3 |

**Warning:** pins 3, 4 and 7, 8 differ from the pin diagram as we first read it.

### PmodB as laid out on the header

Column order: VCC, GND, then signals counting down to the 1st.

| Row | VCC | GND | 4th | 3rd | 2nd | 1st |
|---|:---:|:---:|:---:|:---:|:---:|:---:|
| **Top** (header pin) | 6 | 5 | 4 | 3 | 2 | 1 |
| **Top** (FPGA pin) | 3V3 | GND | **A17** | **B17** | **A15** | **B15** |
| **Bottom** (header pin) | 12 | 11 | 10 | 9 | 8 | 7 |
| **Bottom** (FPGA pin) | 3V3 | GND | **B18** | **C17** | **A16** | **B16** |

## Pmod AD1 on PmodB

Use one row only.

| Signal | AD1 pin | Bottom row | Top row |
|---|:---:|---|---|
| CS | 1 | header 7 = B16 | header 1 = B15 |
| D0 | 2 | header 8 = A16 | header 2 = A15 |
| SCK | 4 | header 10 = B18 | header 4 = A17 |

Bottom row (current setup):

```tcl
set_property -dict {PACKAGE_PIN B16 IOSTANDARD LVCMOS33} [get_ports {AD1_CS_N}]
set_property -dict {PACKAGE_PIN A16 IOSTANDARD LVCMOS33} [get_ports {AD1_D0}]
set_property -dict {PACKAGE_PIN B18 IOSTANDARD LVCMOS33} [get_ports {AD1_SCK}]
```

Top row:

```tcl
set_property -dict {PACKAGE_PIN B15 IOSTANDARD LVCMOS33} [get_ports {AD1_CS_N}]
set_property -dict {PACKAGE_PIN A15 IOSTANDARD LVCMOS33} [get_ports {AD1_D0}]
set_property -dict {PACKAGE_PIN A17 IOSTANDARD LVCMOS33} [get_ports {AD1_SCK}]
```

AD1 data on this setup has not yet been confirmed with these pins.

## PmodA (NOT verified)

| Header pin | Current .xdc / diagram | If it follows PmodB's pattern |
|:---:|:---:|:---:|
| 1 | B13 | B13 |
| 2 | A13 | A13 |
| 3 | B14 | E12 |
| 4 | A14 | D12 |
| 7 | E12 | B14 |
| 8 | D12 | A14 |
| 9 | C13 | C13 |
| 10 | C14 | C14 |

ESP32 uses header pins 1 (CS), 2 (MOSI), 3 (MISO), 4 (SCK). Test PmodA before relying on it.

## How to verify a Pmod

1. Remove all modules from the header.
2. Make every signal pin an input with `PULLTYPE PULLUP`, each driving its own LED.
3. Build and program. All mapped LEDs should be on.
4. Ground one signal pin at a time and note which LED goes off.
5. Never jumper to 3V3.
