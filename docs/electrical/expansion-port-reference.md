# Nintendo 64 expansion-port technical reference

What is known about the EXT port under the console, for a device that has to
live on it. Marks and source numbers are explained in the
[README](../../README.md#how-claims-are-marked).

## 1. Overview

- **[V]** The port is a 50-pin connector, marked P6 or `50P-EXT` on published
  schematics. It carries the cartridge slot's signals, position for position [1][3].
- **[V]** The one electrical difference is 12 V: the port has it on pins 13, 14,
  38 and 39. The cartridge slot has contacts only on 13 and 38 [1].
- **[V]** Officially it was used by the 64DD, sold only in Japan. The Doctor
  V64 backup unit used it too [1][2].
- **[A]** Everything the RCP drives onto the bus reaches the cartridge slot and
  the EXT port at the same time. On the NUS-CPU-03 layout the address/data and
  strobe lines run from the RCP to these pins with no buffer between [3].

## 2. Pinout

Two sources agree on every signal below: a published reading of an early NTSC
schematic [1], and the net list of OpeN64, a recreated NUS-CPU-03 board that
has been built with original chips [3]. The net list was read from its
`OpeN64.kicad_pcb` for this report.

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | GND | 26 | GND |
| 2 | GND | 27 | GND |
| 3 | AD15 | 28 | AD0 |
| 4 | AD14 | 29 | AD1 |
| 5 | AD13 | 30 | AD2 |
| 6 | GND | 31 | GND |
| 7 | AD12 | 32 | AD3 |
| 8 | /WR | 33 | ALE_L |
| 9 | +3.3 V | 34 | +3.3 V |
| 10 | /RD | 35 | ALE_H |
| 11 | AD11 | 36 | AD4 |
| 12 | AD10 | 37 | AD5 |
| 13 | +12 V | 38 | +12 V |
| 14 | **+12 V** (EXT only) | 39 | **+12 V** (EXT only) |
| 15 | AD9 | 40 | AD6 |
| 16 | AD8 | 41 | AD7 |
| 17 | +3.3 V | 42 | +3.3 V |
| 18 | CIC data to PIF (SEC1) | 43 | PIF data to CIC (SEC2) |
| 19 | CIC clock (SECCLK) | 44 | /INT (CPU INT1) |
| 20 | /RESET (cold reset) | 45 | /NMI |
| 21 | EXTJOY (Joybus channel 5, cartridge EEPROM) | 46 | CSYNC |
| 22 | GND | 47 | GND |
| 23 | GND | 48 | GND |
| 24 | Audio left in | 49 | Audio right in |
| 25 | GND | 50 | GND |

**[H] Orientation.** Neither source shows which way round the numbers sit on the
EXT connector as seen from below. Find a ground and a 3.3 V pin with a meter
before trusting any position [1]. Wikipedia calls the port "essentially a
mirror image" of the cartridge slot [2], so a cartridge pinout must not be copied
without checking.

### What OPX should do with each group

| Signals | Use in OPX |
|---|---|
| AD0-15, ALE_L, ALE_H, /RD, /WR | Bus interface |
| /RESET, /NMI | Inputs only: leave the bus, stop all motors |
| /INT | Open-drain output, off by default |
| SEC1, SEC2, SECCLK | **Do not connect.** The cartridge's lockout chip uses them |
| EXTJOY | **Do not connect.** Cartridge EEPROM saves and clocks answer here |
| Audio, CSYNC | Do not connect |
| 3.3 V, 12 V | See section 4 |

## 3. Signals

- **[V]** The bus is 3.3 V logic. SummerCart64, a working open-source flash
  cartridge, connects an FPGA with 3.3 V LVCMOS pins directly to it [4].
- **[V]** AD0-15 carry the upper address half, then the lower half, then data.
  The device latches the upper half as ALE_H falls and the lower half as ALE_L
  falls. /RD and /WR then strobe one 16-bit word each, and the address counts
  up by itself during a burst [4][5].
- **[V]** A read that nothing answers returns the low 16 address bits in both
  halves of the word. Emulators model it that way [5][6], and NetCart's
  specification lists it as documented console behavior [9].
- **[V]** /INT goes to the CPU's INT1 input with a 47 kΩ pull-up on NUS-CPU-03
  [3]. libdragon sees it as the CART interrupt [7].
- **[V]** SummerCart64 drives /INT low while an interrupt is pending, then high
  for one clock, then releases it [4]. That brief high drive matters if two
  devices share the line; see
  [NetCart coexistence](../architecture/netcart-coexistence.md#4-interrupts).
- **[H]** Drive strength, line capacitance and ringing with a cartridge, NetCart
  and OPX all attached are unknown.

## 4. Power

- **[V]** The console's power supply is rated 3.3 V at 2.7 A and 12 V at 0.8 A
  [1][10].
- **[V]** On NUS-CPU-03, 12 V feeds only the audio amplifier and a 78M05 that
  makes the board's 5 V [1][3]. The port has no 5 V pin.
- **[H]** How much current is left over is unknown. No measurement of the
  console's own draw, and no figure for the 64DD's, was found.
- **[A]** USB devices should not be powered from the console. Four USB ports at
  500 mA are 10 W, more than the whole 12 V rail's 9.6 W rating.

## 5. Address space

| PI address | Used for | Timing registers |
|---|---|---|
| 0x0500_0000 to 0x05FF_FFFF | 64DD registers and buffers. The ASIC uses only the first 0x5C0 bytes | Domain 2 |
| 0x0600_0000 to 0x07FF_FFFF | 64DD boot ROM (4 MiB used) | Domain 1 |
| 0x0800_0000 to 0x0FFF_FFFF | Cartridge SRAM and FlashRAM | Domain 2 |
| 0x1000_0000 to 0x1FBF_FFFF | Cartridge ROM | Domain 1 |
| 0x1FC0_0000 to 0x1FCF_FFFF | PIF, inside the console, not on this bus | - |
| 0x1FD0_0000 to 0x7FFF_FFFF | Free in the original design; now NetCart and flash-cartridge registers | Domain 1 |

**[V]** Sources: ares, Mupen64Plus and libdragon agree on this map [5][6][7].

- **[V]** The CPU reaches 0x0500_0000 directly at 0xA500_0000, with 32-bit
  accesses only [7]. DMA reaches the whole space.
- **[V]** libdragon's older `dma_read()` and `dma_write()` force bit 28 on, so
  0x05xx_xxxx turns into 0x15xx_xxxx, inside cartridge ROM. `libopx` has to use
  `dma_read_async()` or the raw calls [7].

### Known users of the bus

| Device | Addresses | Source |
|---|---|---|
| 64DD | 0x0500_0000 to 0x0500_05BF, 0x0600_0000 to 0x063F_FFFF | [5] |
| SummerCart64, 64DD mode on | All of 0x0500_xxxx: it compares only the upper 16 bits | [4] |
| SummerCart64 registers | 0x1FFC_0000 to 0x1FFF_FFFF | [4] |
| EverDrive-64 (X series), 64drive extended | 0x1F80_0000 | [7] |
| 64drive | 0x1800_0000 | [7] |
| ISViewer debug output | 0x13FF_0000 | [7] |
| NetCart | 0x1FE0_0000 to 0x1FE0_FFFF | [9] |

## 6. Timing

One RCP cycle is 16 ns (62.5 MHz). Each register holds the number of cycles
minus one [5].

| Setting | Address to first strobe | Strobe width | Gap |
|---|---|---|---|
| Domain 2 as libdragon sets it for SRAM (LAT 5, PWD 0xC, RLS 2) | 96 ns | 208 ns | 48 ns |
| Domain 1 with the usual ROM header (LAT 0x40, PWD 0x12, RLS 3) | 1,040 ns | 304 ns | 64 ns |

- **[V]** The values are read from libdragon and the formula from ares; run
  `tools/pi_timing.py` for the table [5][7].
- **[A]** Domain 2 is shared with cartridge saves, and libdragon rewrites its
  timing when a game opens SRAM. OPX has to meet the fast row even if `libopx`
  asks for slower timing. **Requirement: decode an address within 96 ns and put
  data out well inside the 208 ns strobe. Target: 100 ns from /RD falling.**
- **[H]** Real edge times and hold times are not in these sources. They need a
  logic analyzer and an oscilloscope.

## 7. DMA

- **[V]** The PI has one DMA channel. While it runs, CPU access to the bus has
  to wait [5][7].
- **[V]** The memory address must be a multiple of 8 and the bus address even.
  Transfers are split at the domain's page size, and the address is sent again
  for each page [5][7].
- **[V]** When a DMA ends, the PI raises its own interrupt, separate from /INT.
- **[A]** A long cartridge transfer delays OPX more than anything OPX does: 64
  KiB takes 8 to 12 ms by the model. Games should read OPX before starting
  large loads, or split those loads.

## 8. Interrupt

- **[V]** /INT is level-sensitive: it interrupts for as long as it is held low,
  and there is no general way to acknowledge it. libdragon leaves it disabled
  and stops the game if a handler never clears it [7].
- **[V]** The 64DD and SummerCart64 use the same line [4][5]. A handler has to
  ask each device in turn whether it raised it.

## 9. 64DD communication

- **[V]** The 64DD answers in a small register block with a data register, a
  command and status register, sector buffers and two interrupt sources. An
  H8 microcontroller serves the commands behind an ASIC on the bus [5][11].
- **[A]** This is the same split OPX needs: fast logic on the bus, a processor
  behind it. It shows the port was designed for that.
- **[A]** OPX takes the 64DD's place, so the two are not used together unless
  OPX gets a pass-through connector, which is not planned.

## 10. Motherboard revisions

| Boards | Known differences |
|---|---|
| NUS-CPU-01 to -04 | The pinout above comes from an early NTSC board and an -03 [1][3] |
| NUS-CPU-05 to -07 | **[V]** The plastic around the port was made smaller, and a Doctor V64 no longer fits without changes [1][2] |
| NUS-CPU-08 to -09 | **[H]** The pinout is assumed unchanged. No source was found |
| PAL boards | **[H]** Same assumption |

**[A]** The enclosure has to be designed for the smaller opening.

FPGA consoles: **[V]** Analogue says a 64DD cannot be mounted to the Analogue 3D [12]. For the
ModRetro M64 nothing was found either way. OPX as proposed would not work on a
console without the port; see alternative C in the
[feasibility report](../feasibility/feasibility-report.md#7-alternatives).

## 11. Connector

- **[V]** On OpeN64's board, slot and port share one footprint: two rows of 25
  plated holes at 2.5 mm pitch, 8.7 mm apart [3].
- **[H]** The mating connector's type, gender, depth and maker are unknown. No
  part number or new-stock source was found.
- **[A]** If no part exists, the options are a card-edge or pin connector made
  for the job, a printed housing with standard 2.5 mm contacts, or parts from a
  donor 64DD, which cannot be a production plan. All need the real port in hand.

## 12. Existing hardware on this port

Only the 64DD and backup units such as the Doctor V64 were found. No current
homebrew device on the port turned up. That is an absence of search results,
not proof. Modern 64DD emulation, such as SummerCart64's, works from the
cartridge slot [4].

## 13. Measurements needed

1. Pin 1's position, and every ground and supply pin, on at least two board
   revisions.
2. Connector dimensions, photos and gender, and the clearance under the shell.
3. Current on both rails with a flash cartridge running: idle, and in a game.
4. AD, ALE, /RD and /WR waveforms at the port with a cartridge fitted.
5. Whether any cartridge drives the bus in 0x0501_0000 to 0x05FF_FFFF.
6. /INT rise time with its pull-up and two devices attached.
