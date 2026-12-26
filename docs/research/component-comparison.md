# Hardware component comparison

A shortlist with reasons, not a parts order. Prices are list prices found in
December 2026 and will change.

## 1. What the parts have to do

1. Answer the N64 bus within the limits in the
   [port reference](../electrical/expansion-port-reference.md#6-timing): decode
   in 96 ns, data by about 100 ns after /RD.
2. Handle 22 bus-side signals: AD0-15, ALE_L, ALE_H, /RD, /WR, /INT, /RESET.
   /NMI makes 23.
3. Host at least four USB devices at full and low speed. Every controller in
   scope runs at 12 Mbit/s or less **[A]**.
4. Speak Bluetooth Classic and LE.
5. Stay harmless on the bus when unpowered or being updated.

## 2. Microcontrollers

| | RP2040 | RP2350B | ESP32-S3 | ESP32 (original) | STM32H7 class |
|---|---|---|---|---|---|
| USB host | Full/low speed, plus more ports in PIO [30][31] | Same [32] | Full/low speed; hubs optional, with gaps in error handling [33] | None | Full speed; high speed with an external PHY **[A]** [34] |
| Bluetooth Classic | With a CYW43439 radio | With a CYW43439 radio | **No, LE only [V]** [35] | Yes | No, needs a radio |
| Bluetooth LE | With the radio | With the radio | Yes | Yes | Needs a radio |
| Controller library | Bluepad32, TinyUSB | Bluepad32, TinyUSB | Bluepad32 (LE pads) | Bluepad32, BlueRetro | TinyUSB |
| GPIO | 30 | 48 [32] | Enough for a link to an FPGA | Same | Plenty |
| Tolerates a live bus while unpowered | No statement found | **Yes, up to 3.63 V [V]** [32] | No statement found | No statement found | Depends on the part |
| Fit | Good | **Best** | Poor alone | Bluetooth only | Capable, more work |

- **RP2350 [V]:** its A2 stepping has erratum E9, extra input leakage that weak
  pull-downs cannot overcome. Later steppings fix it [32]. Specify A4 or newer.
- **RP2350 USB [V]:** the host hardware polls up to 15 interrupt endpoints by
  itself [32], enough for the devices in scope behind a hub **[A]**.
- **Hub:** TinyUSB supports several hub levels [30]. The original Xbox pad has a
  hub inside **[A]**, so that support is needed.
- **ESP32-S3** is NetCart's network chip, and sharing it would have been handy.
  Missing Bluetooth Classic decides against it.
- **Original ESP32** is a possible radio-only helper. It has no USB host.

## 3. Radio

**Raspberry Pi Radio Module 2 (RM2) [V]:** the CYW43439 of the Pico W and Pico 2
W, with Bluetooth 5.2 Classic and LE. It has a modular certification, an SPI
link and a $4 list price [36].
Pico 2 W is the same combination ready to use, for development [37].

## 4. Bus interface

| | Small FPGA (iCE40UP5K) | FPGA with flash (MachXO2 class) | CPLD | RP2350B alone, using PIO |
|---|---|---|---|---|
| Meets the timing | **Yes [A]:** fixed logic, a few clock cycles | **Yes [V]:** SummerCart64 uses this family on the same bus [4] | Yes for registers | **[H]** Unproven for the 96 ns decode. PicoCart64 serves cartridge ROM from an RP2040, at slower timing [8] |
| Buffer memory | 120 Kbit block RAM and 1 Mbit single-port RAM [38] | Block RAM | Almost none | 520 KB |
| Pins | 39 in the 48-pin package [38]: 23 for the bus leaves 16, some of them special-purpose **[A]** | Many | Many | 48, shared with everything else |
| Ready after power-up | Has to load from flash first | Faster, flash inside | At once | After its firmware starts |
| Open tools | Yes, complete | Partly | Partly | Yes |
| Shared with NetCart | **Yes**, the same chip | No | No | No |

**CPLD:** fast enough, but too small for buffered snapshots.

## 5. Protection and power

| Job | Candidate | Why |
|---|---|---|
| Isolate the bus | Bus switches with partial-power-down (I_off), such as TI's SN74CB3T16211 | **[V]** Almost no added delay, and no current into an unpowered board [39] |
| USB port power | One current-limited switch per port | A short on one device must not reach the console |
| Supply | USB-C, 5 V input, for all USB ports | See the port reference, section 4 |
| ESD | Protection arrays on the USB lines | Normal practice |

## 6. Shortlist

**FPGA:** iCE40UP5K. **Processor:** RP2350 (A4 or newer). **Radio:** RM2.
**USB:** a four-port hub on the RP2350's host port. **Isolation:** I_off bus
switches.

It is a preliminary choice. Two results would change it:

- An RP2350B that meets the bus timing alone, with margin, would remove the FPGA
  and most of the cost. It is worth one bench test early in Phase 6.
- A hub chip or USB library that fails with real controllers would bring the
  STM32 back.
