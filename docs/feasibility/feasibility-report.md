# Technical feasibility report

Phase 1, 26 December 2026. Marks and source numbers are explained in the
[README](../../README.md#how-claims-are-marked).

## 1. Verdict

**Feasible, with two things to settle before any hardware is built.**

| Question | Answer | Confidence |
|---|---|---|
| Can a device on the EXT port talk to games? | Yes. It is the cartridge bus, and the 64DD did it | High |
| Fast enough for input? | Yes, with a very large margin | High for the bus, by a model |
| Together with cartridges and NetCart? | Yes, by address. Electrically untested | Medium |
| Modern controllers? | Yes, most of them, family by family | High |
| Pressure-sensitive buttons? | Yes, from DualShock 3 and original Xbox pads only | High |
| Force feedback? | Yes for standard HID wheels, then one maker at a time | Medium |
| Virtual OPX before hardware? | Yes, in both emulator cores | High |
| **Can the connector be bought or made?** | **Unknown** | **Open** |
| **Can the port power OPX?** | **Unknown.** Plan for a USB-C supply | **Open** |

**Recommendation:** keep the EXT port as the interface, and go on to the
specification and the virtual prototype. They depend on neither open question.

## 2. The port

Details: [expansion-port reference](../electrical/expansion-port-reference.md).

- **[V]** 50 pins: the cartridge bus, an interrupt line and extra 12 V pins [1][3].
- **[V]** 3.3 V logic, which current FPGAs and microcontrollers use directly [4].
- **[A]** OPX has about 96 ns to decode an address and 208 ns to answer in the
  fastest normal setting. That suits an FPGA; for a microcontroller alone it is
  unproven.
- **[A]** 0x05xx_xxxx, outside the 64DD's own registers, is the best region.

## 3. Performance

### Bus

From the timing model in [`tools/pi_timing.py`](../../tools/pi_timing.py), which
uses ares' formula [5], at the Domain 2 timing that libdragon sets for SRAM. Not
measured on hardware.

| Read | Bytes | Time | Share of a 59.94 Hz field |
|---|---|---|---|
| 1 device | 96 | 14 µs | 0.08% |
| 4 devices | 288 | 42 µs | 0.25% |
| 8 devices | 544 | 79 µs | 0.47% |
| For comparison: 64 KiB of game data | 65,536 | 8,400 µs | 50% |

- DMA runs beside the CPU. The CPU's share is starting it, waiting for it if the
  data is needed at once, and refreshing the cache for a few lines: a few
  microseconds **[A]**.
- A single 32-bit CPU read costs about 2.7 µs in ares' model [5], so DMA wins from
  a few words on.

### Latency

| Stage | Typical | Basis |
|---|---|---|
| Controller, wired or wireless | 3.5 to 8.3 ms by cable and 6.8 to 13 ms by Bluetooth for a DualSense Edge and an Xbox Series pad, in one set of tests | **[V]** [45] |
| USB polling | 1 ms at best at full speed; the device chooses its interval | USB 2.0, **[A]** |
| OPX processing and transfer to the FPGA | under 0.5 ms | Target |
| Waiting for the game's next read | 0 to 16.7 ms at 60 Hz, 0 to 33 ms at 30 Hz | Arithmetic |
| Bus transfer | 0.014 ms | Model |
| Drawing and display | One to three frames | **[A]** |

The controller, the game's frame rate and the display decide the delay. OPX
should add under 1 ms.

### Targets

| Measure | Target | Why |
|---|---|---|
| USB polling | Each device's own fastest interval, down to 1 ms | Limit of full-speed USB |
| Added latency, report received to readable by the N64 | 1 ms or less, 99% of the time | Small beside a 16.7 ms field |
| Snapshot rate | 1,000 per second | Matches the polling limit |
| Bus use, 4 devices once a field | Under 0.5% | The model says 0.25% |
| N64 CPU time per frame | Under 20 µs | To be measured with the diagnostic ROM |
| Feedback, N64 to OPX | Once a frame | Targets only; OPX fills in |
| Feedback, OPX to a wheel | 500 per second where the wheel accepts it | Linux's Logitech drivers use about 2 ms [27] |
| Devices at once | 4 gamepads, or 1 wheel and 2 others | 15 hardware-polled endpoints [32] |
| Bluetooth | 4 pads; latency measured, not promised | Shared radio |

## 4. Input and feedback

Details: [peripherals](../research/peripherals.md).

- Digital buttons, sticks and triggers: no obstacle.
- Pressure: real only on the DualShock 3 and original Xbox families. For other
  pads, games should offer triggers as the progressive control.
- Bluetooth needs a radio with Classic mode, which excludes the ESP32-S3 alone.
- Force feedback has a public standard and several private protocols. Every wheel
  outside the standard is a project of its own.

## 5. Emulation

Details: [emulator integration](emulator-integration.md). Both cores can host
the device the way they host NetCart. The desktop app can offer everything except
real bus timing. In browsers, only Chrome and Edge can reach pressure or adaptive
triggers.

## 6. What would stop the project

1. No connector can be found or made at a sensible price.
2. The bus becomes unreliable with a cartridge, NetCart and OPX attached.
3. Common flash cartridges answer in every address region OPX could use.

Each can be tested with a console, a breakout and a logic analyzer, before a
finished board is designed. See the [risk assessment](risk-assessment.md).

## 7. Alternatives

| | Interface | For | Against |
|---|---|---|---|
| **A (preferred)** | EXT port | Always free, independent of the cartridge, interrupt line, hidden under the console | Connector unknown; missing on some FPGA consoles |
| B | Cartridge pass-through, perhaps built into NetCart | Connector easy to make; works on FPGA consoles with a real slot **[H]** | Ties input to NetCart's hardware, or stacks two adapters |
| C | Controller port, with new Joybus commands | Cheapest; one microcontroller; no bus timing. BlueRetro shows adapters there work [46] | About 1 ms to move 32 bytes at 4 µs per bit **[A]**; other adapters and consoles may refuse unknown commands **[H]** |
| D | EXTJOY line on either port | One wire | Shared with cartridge saves. **Rejected** |

**C is worth keeping in mind.** The register protocol was laid out so that the same
64-byte records could also travel over Joybus. A game using `libopx` would then
not have to know which one is fitted.

**A and C now go together (26 Dec 2026).** Games that do not know OPX read only the
controller sockets, and those lines are not on the EXT port. Ashley wants such
games to get a normal N64 controller from OPX, so the unit also needs a lead to
each socket it plays as. It sends only what a standard controller sends; the
modern data stays on the EXT port. See the
[protocol, section 12](../protocol/opx-protocol.md#12-games-that-do-not-use-opx).

## 8. Next steps for review

1. Approve the direction: EXT port, FPGA plus microcontroller plus radio module,
   the 0x05xx region, polling by DMA.
2. Phase 2: turn the [protocol draft](../protocol/opx-protocol.md) into a
   specification.
3. Phase 3: virtual OPX in ares and Mupen64Plus with scripted input. That needs
   approval, because it touches NetCart Desktop's code on a branch.
4. In parallel, whenever a console is at hand: the
   [measurements](../electrical/expansion-port-reference.md#13-measurements-needed).
