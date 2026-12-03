# AXI Quad SPI MMIO

Configuration assumed: standard (x1) SPI, 8-bit transfers, SPI mode 2 (CPOL=1, CPHA=0), master, XIP off.
Offsets are from the base address in Vivado's Address Editor. All registers are accessed as 32-bit words.

Written from memory. Verify against AMD PG153.

## Registers

| Offset | Name | Access | Description |
|---|---|---|---|
| `0x1C` | DGIER | R/W | Bit 31: global interrupt enable |
| `0x20` | IPISR | R/toggle | Interrupt status. Writing 1 toggles a bit |
| `0x28` | IPIER | R/W | Interrupt enable |
| `0x40` | SRR | W | Write `0x0000000A` to reset the IP |
| `0x60` | SPICR | R/W | Control |
| `0x64` | SPISR | R | Status |
| `0x68` | SPI DTR | W | Transmit data, bits [7:0] |
| `0x6C` | SPI DRR | R | Receive data, bits [7:0] |
| `0x70` | SPISSR | R/W | Slave select, one bit per slave, active low |
| `0x74` | TX FIFO OCY | R | TX FIFO entries minus 1 (FIFO builds only) |
| `0x78` | RX FIFO OCY | R | RX FIFO entries minus 1 (FIFO builds only) |

## SPICR (`0x60`)

| Bit | Mask | Meaning |
|---|---|---|
| 0 | `0x001` | Loopback |
| 1 | `0x002` | SPI enable |
| 2 | `0x004` | Master mode |
| 3 | `0x008` | CPOL |
| 4 | `0x010` | CPHA |
| 5 | `0x020` | Reset TX FIFO |
| 6 | `0x040` | Reset RX FIFO |
| 7 | `0x080` | Manual slave select |
| 8 | `0x100` | Master transaction inhibit |
| 9 | `0x200` | LSB first |

Values for mode 2:

| Value | Use |
|---|---|
| `0x1EE` | Init: enabled, master, manual SS, inhibited, FIFOs cleared |
| `0x08E` | Start transfer |
| `0x18E` | Inhibit |

## SPISR (`0x64`)

| Bit | Meaning |
|---|---|
| 0 | RX empty |
| 1 | RX full |
| 2 | TX empty |
| 3 | TX full |
| 4 | Mode fault |
| 5 | Slave mode select (0 when selected as a slave) |
| 6 | CPOL/CPHA error |
| 7 | Slave mode error |
| 8 | MSB error |
| 9 | Loopback error |
| 10 | Command error |

Bits 6 to 10 relate mainly to dual and quad configurations.

## IPISR (`0x20`) and IPIER (`0x28`)

| Bit | Interrupt |
|---|---|
| 0 | Mode fault |
| 1 | Slave mode fault |
| 2 | DTR / TX FIFO empty |
| 3 | DTR underrun |
| 4 | DRR / RX FIFO full |
| 5 | DRR overrun |
| 6 | TX FIFO half empty |
| 7 | Slave select mode |
| 8 | DRR not empty |
| 9 | CPOL/CPHA error |
| 10 | Slave mode error |
| 11 | MSB error |
| 12 | Loopback error |
| 13 | Command error |

## One-byte transfer

1. Initialize once: SRR = `0x0A`, SPISSR = `0xFFFFFFFF`, SPICR = `0x1EE`.
2. Write the byte to SPI DTR.
3. Select slave 0: SPISSR = `0xFFFFFFFE`.
4. Start: SPICR = `0x08E`.
5. Wait until SPISR bit 0 (RX empty) is 0.
6. Inhibit: SPICR = `0x18E`.
7. Deselect: SPISSR = `0xFFFFFFFF`.
8. Read the received byte from SPI DRR.
