# NetCart coexistence analysis

**Result:** the two can share one console on paper. Their addresses, timing
domains and jobs are separate. What remains is electrical and needs hardware;
neither device has been built.

## 1. Two positions on one bus

| | NetCart | OPX |
|---|---|---|
| Place | Between the console and the game cartridge | On the EXT port, beside both |
| Can hold the cartridge back | Yes: it gates the cartridge's /RD and /WR [9] | **No** |
| Window | 0x1FE0_0000 to 0x1FE0_FFFF, Domain 1 [9] | Proposed inside 0x0501_0000 to 0x05FF_FFFF, Domain 2 |
| Work | Network, lobby, packets | Input and feedback |
| Needs the other | No | No |

## 2. Address space

Candidate windows for OPX:

| Window | For | Against |
|---|---|---|
| **0x05xx_0000, not 0x0500 (preferred)** | Reserved for this port in the original design; the CPU reaches it directly; free on SummerCart64 even in 64DD mode, which claims only 0x0500_xxxx [4]; ares leaves it open [5] | Shares Domain 2 timing with saves; Mupen64Plus gives the whole range to its 64DD when one is loaded, so our device must come first there [6] |
| 0x0500_0800 and up | Next to the 64DD's registers | SummerCart64 in 64DD mode answers there: two devices driving the bus |
| 0x1FE1_0000 | Beside NetCart | Crowded: NetCart and flash cartridges; nothing reserves it |
| 0x2000_0000 and up | Nothing known uses it | No direct CPU address below the 64-bit range; decoding by old cartridges unknown |

**Working address for the emulator prototype: 0x05F0_0000, 64 KiB.** It is a
placeholder, defined in one place, and not final until measured.

- **[H]** No original cartridge answers in 0x05xx_xxxx. The 64DD relied on that,
  since it was used with cartridges plugged in, so it is likely.
- **[H]** EverDrive and 64drive behavior there is unknown.

## 3. Shared bus time

- One transfer at a time, in turn. The N64 is the only one that starts any, so
  the two devices cannot collide in time if both stay in their windows **[A]**.
- By the model, one controller is 14 µs per read. A full 1,400-byte NetCart
  packet at Domain 1 timing is about 0.27 ms. Four packets and four OPX devices
  come to about 1.1 ms, or 7% of a field.
- **Rule for games:** read OPX first in the frame, then NetCart, then load data.

## 4. Interrupts

- NetCart rev 0 polls and does not use /INT [9]. OPX leaves it off by default, so
  nothing is shared today.
- If both use it later, each must only ever pull the line low and let the
  resistor raise it. SummerCart64 briefly drives it high when it lets go [4].
  Against another device holding it low, that is a short conflict of one FPGA
  clock. A series resistor on OPX's output limits the current **[A]**.

## 5. Electrical load

- **[H]** Cartridge, NetCart and OPX together are more load than the bus was
  built for. OPX should add as little as possible: bus switches at the
  connector, and short traces.
- **Contention test:** address each window in turn and watch the AD lines for
  in-between voltages.

## 6. Multiplayer

- The networks never carry raw OPX input. Each game reads its own device and
  sends whatever its own protocol sends.
- **[V]** Street Racer 64 sends each car's position, speed and steering, not
  button presses [40]. Analog pedals need no protocol change, and players with
  and without OPX can race together.
- A game that sends inputs instead (lockstep) would have to add analog values
  to its packets and raise its `GAME_VER`.

## 7. Emulators

NetCart is already a bus device in both NetCart Desktop cores [9]. A virtual OPX
becomes a second one next to it; see
[emulator integration](../feasibility/emulator-integration.md). NetCart's
regression test, `desktop/test/games.js`, has to pass with OPX on and off.

## 8. Separation

- Separate repositories, drivers, version numbers and unlock keys.
- `libopx` does not include or require the NetCart driver, or the reverse.
- NetCart's rule that released games keep working holds for OPX as well.
