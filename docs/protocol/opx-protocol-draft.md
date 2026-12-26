# OPX protocol, draft 0

A preliminary proposal for review. **No address or offset here is final.** All of
it is a design choice of this project unless marked otherwise.

## 1. Principles

- The N64 polls. One DMA per frame brings the complete state of every device.
- A read is always one consistent moment, never half old and half new.
- OPX says what a device really has. Nothing is invented.
- New versions add. They never change or remove (section 10).
- Values are big-endian. Registers are 32 bits and accessed as whole words.

## 2. Window

One 64 KiB window. Working base for the emulator prototype: `0x05F0_0000`, for
the reasons in [NetCart coexistence](../architecture/netcart-coexistence.md#2-address-space).
Software uses offsets from one `OPX_BASE` constant.

| Offset | Size | Contents | Access |
|---|---|---|---|
| 0x0000 | 256 B | Registers | 32-bit read/write |
| 0x0400 | 1 KiB | Snapshot: 32-byte header, then 8 device records of 64 bytes | DMA or read |
| 0x0800 | 1 KiB | Device information: 8 records of 128 bytes | DMA or read |
| 0x0C00 | 512 B | Feedback: 8 records of 64 bytes | DMA or write |
| 0x1000 | 1 KiB | Event queue, optional | DMA or read |
| Other | | Reserved. Reads return 0 | |

## 3. Detection and locking

After power-up, /RESET or /NMI, OPX is **locked**: it drives nothing and ignores
everything except writes to KEY.

1. Write `0x4F505831` ("OPX1"), then `0x554E4C4B` ("UNLK"), to KEY.
2. Read ID and ID_INV. OPX is present if ID is `0x4F505831` and ID_INV is
   `0xB0AFA7CE`, its complement.
3. Read VERSION. Go on only if the protocol's major number is known.

With nothing there, the bus returns the low half of the address in both halves
of the word, so neither value can appear by chance. Writing `0xFFFFFFFF` to KEY
locks OPX again.

## 4. Registers

| Offset | Name | Access | Meaning |
|---|---|---|---|
| 0x00 | KEY | W | Unlock and lock |
| 0x04 | ID | R | "OPX1" |
| 0x08 | ID_INV | R | Complement of ID |
| 0x0C | VERSION | R | [31:24] protocol major, [23:16] minor, [15:0] firmware build |
| 0x10 | HARDWARE | R | [31:16] board type (0 = virtual), [15:0] board revision |
| 0x14 | CAPS | R | bit0 interrupt, bit1 event queue, bit2 Bluetooth, bit3 rumble, bit4 force feedback, bit5 adaptive triggers, [15:8] number of device slots |
| 0x18 | STATUS | R | bit0 ready, bit1 devices changed, bit2 error, bit3 pairing, bit4 event queue overflowed |
| 0x1C | CONTROL | W | bit0 soft reset, bit1 clear "devices changed", bit2 clear error, bit3 stop all feedback, bit4 start pairing, bit5 stop pairing |
| 0x20 | DEVICES | R | [7:0] one bit per connected slot, [15:8] count |
| 0x24 | SEQUENCE | R | Number of the newest snapshot |
| 0x28 | TIME | R | Free-running microseconds |
| 0x2C | ERROR | R | Last error code |
| 0x30 | IRQ_ENABLE | W | bit0 devices changed, bit1 new snapshot, bit2 event. All 0 after unlock |
| 0x34 | IRQ_STATUS | R | Pending causes |
| 0x38 | IRQ_ACK | W | Write 1 to clear a cause |
| 0x3C | FEEDBACK_GO | W | One bit per slot: use that slot's feedback record now |
| 0x40 | FEEDBACK_TIMEOUT | W | Milliseconds without FEEDBACK_GO until motors stop. 250 after unlock, 1,000 at most, never off |

## 5. Snapshot

Reading offset 0x0400 as the **first address of a transfer** picks the newest
complete snapshot and holds it until 0x0400 is addressed again. The FPGA keeps
three buffers: one held for the N64, the newest complete one, and one being
filled. A transfer split at a page boundary
sends a new address, but not 0x0400, so it stays in the same snapshot.

Because one address cycle decides, the first word and the rest must come from
one DMA, or from CPU reads that start at 0x0400.

**Header, 32 bytes**

| Offset | Type | Field |
|---|---|---|
| 0 | u32 | Sequence number |
| 4 | u32 | Time it was taken, in µs (compare with TIME) |
| 8 | u8 | Connected slots, one bit each |
| 9 | u8 | Slots with a new report since the last snapshot |
| 10 | u16 | Copy of STATUS |
| 12 | | Reserved, 0 |
| 28 | u32 | Sequence number again. If it differs from the first, discard |

**Gamepad or wheel record, 64 bytes**

| Offset | Type | Field |
|---|---|---|
| 0 | u8 | Type: 0 empty, 1 gamepad, 2 wheel, 3 keyboard, 4 mouse, 5 flight stick, 6 other |
| 1 | u8 | Flags: bit0 connected, bit1 wireless, bit2 battery low, bit3 motion valid |
| 2 | u16 | Connection count: goes up each time something is plugged in here |
| 4 | u32 | Buttons, one bit each (section 6) |
| 8 | s16 x 4 | Left X, left Y, right X, right Y. Up and right are positive |
| 16 | u16 x 2 | Left trigger, right trigger |
| 20 | s16 | Steering. Positive is right |
| 22 | u16 x 4 | Accelerator, brake, clutch, handbrake. 0 is released |
| 30 | s8 | Gear of an H-pattern shifter: -1 reverse, 0 neutral, 1 to 8. Valid only if the device information says so |
| 31 | u8 | D-pad as a direction, 0 to 7, or 8 for none |
| 32 | u8 x 12 | Pressure, in the order of section 6 |
| 44 | s16 x 6 | Gyro X, Y, Z and acceleration X, Y, Z |
| 56 | u32 | Time of the device's last report, in µs |
| 60 | u16 | Number of the device's last report |
| 62 | u16 | Reserved, 0 |

- **Keyboard:** bytes 4 to 35 are a 256-bit map of HID key codes.
- **Mouse:** buttons at 4; at 8, 12 and 16, running totals of X, Y and wheel as
  s32. The game subtracts the last values it saw, so no movement is lost.
- **Extended devices** (HOTAS and similar) may later use two slots.

The N64 may read only as much as it needs. A game for one player reads 96 bytes.

## 6. Buttons and pressure

Buttons are named by position, so that a game need not know the brand.

| Bit | Button | Pressure index |
|---|---|---|
| 0 | South (A, Cross) | 0 |
| 1 | East (B, Circle) | 1 |
| 2 | West (X, Square) | 2 |
| 3 | North (Y, Triangle) | 3 |
| 4 | Left shoulder (L1); white on the original Xbox pad | 4 |
| 5 | Right shoulder (R1); black on the original Xbox pad | 5 |
| 6 | Left trigger, digital | see trigger axis |
| 7 | Right trigger, digital | see trigger axis |
| 8 to 11 | D-pad up, down, left, right | 6 to 9 |
| 12, 13 | Select, Start | |
| 14, 15 | Left and right stick press | |
| 16, 17 | Home, extra (share, touchpad) | |
| 18 to 21 | Paddles, or shift up and shift down on a wheel (18, 19) | |
| 22 to 31 | Further buttons, in the device's order | |

Pressure indices 10 and 11 are reserved.

**Honesty rule.** The device information holds a pressure mask with one bit per
index, set only when the controller reports a real value there. For every other
index the pressure byte is 0, even while the button is held. `libopx` returns
"not supported" for those rather than a number.

## 7. Device information, 128 bytes

| Offset | Type | Field |
|---|---|---|
| 0 | u8 | Type, as in the snapshot |
| 1 | u8 | Connection: 0 USB, 1 Bluetooth Classic, 2 Bluetooth LE, 3 virtual |
| 2 | u16 | Connection count |
| 4 | u16 x 2 | USB vendor and product number |
| 8 | u32 | Buttons it has |
| 12 | u16 | Analog axes it has: left X, left Y, right X, right Y, left trigger, right trigger, steering, accelerator, brake, clutch, handbrake, H-pattern shifter |
| 14 | u16 | **Pressure mask** |
| 16 | u8 | Real bits of pressure resolution |
| 17 | u8 | Real bits of steering or stick resolution |
| 18 | u16 | Feedback it accepts: large motor, small motor, trigger motors, constant force, spring, damper, friction, adaptive triggers, light |
| 20 | u16 | Steering range in degrees, 0 if unknown |
| 22 | u16 | Measured time between reports, in 0.1 ms |
| 24 | | Reserved, 0 |
| 64 | char x 32 | Name, padded with zeros |
| 96 | | Reserved, 0 |

"Real bits" keeps a game from treating an 8-bit stick, scaled to 16 bits, as
high resolution.

## 8. Feedback, 64 bytes per slot

| Offset | Type | Field |
|---|---|---|
| 0 | u16 x 2 | Large and small motor, 0 to 65535 |
| 4 | u16 x 2 | Left and right trigger motor |
| 8 | s16 | Constant force. Positive pushes to the right |
| 10 | s16 | Spring center |
| 12 | u16 x 3 | Spring, damper and friction strength |
| 18 | u8 x 2 | Adaptive trigger mode, left and right: 0 off, 1 resistance, 2 wall, 3 vibration |
| 20 | u8 x 6 | Start, end and strength for left, then right |
| 26 | u16 | Periodic effect strength, for road surface and ABS |
| 28 | u16 | Periodic effect frequency, in 0.1 Hz |
| 30 | | Reserved, write 0 |

Write the record, then set the slot's bit in FEEDBACK_GO. OPX takes the whole
record at that moment. Fields the device cannot do are ignored.

The game sends targets at its own pace. The microcontroller refreshes the device
and computes springs and vibration, so 30 or 60 updates a second from the N64
are enough.

**Safety:** motors stop on lock, reset, NMI, disconnection, or when FEEDBACK_GO
has not been written within FEEDBACK_TIMEOUT. A game that crashes cannot leave a
wheel pulling.

## 9. Polling, interrupts, events

**Polling is the standard way.** A game reads input once a frame anyway, and one
DMA costs 14 µs for one device. An interrupt would not make a 60 Hz game react
sooner, and it shares its line with other hardware.

- **Interrupt, optional:** for hot-plugging, or for reading input at an exact
  time. Off by default; the handler reads IRQ_STATUS and writes IRQ_ACK.
- **Event queue, optional, second version:** short presses between two frames,
  with timestamps, for keyboards and rhythm games. Not needed for driving.

## 10. Versions

- Major 0 is the draft and may change. From major 1 on, only additions within a
  major number: reserved fields, codes and bits get a meaning.
- Software ignores bits, types and fields it does not know. Reserved fields read
  0 and are written 0.
- Games carry their own `libopx`, so the registers are the contract, as with
  NetCart. A later major number must keep answering the "OPX1" key as version 1.

## 11. libopx

| Function | Does |
|---|---|
| `opx_init()` / `opx_shutdown()` | Unlock and check / stop feedback and lock |
| `opx_detect()` | True if OPX is there |
| `opx_get_version()`, `opx_get_capabilities()` | VERSION, CAPS |
| `opx_poll()` | Starts the snapshot DMA, or waits for it |
| `opx_get_device_count()`, `opx_get_device_info()` | From the header and information records |
| `opx_get_button()`, `opx_get_axis()` | From the last snapshot |
| `opx_get_pressure()` | A value, or "not supported" |
| `opx_set_rumble()`, `opx_set_force_feedback()` | Fill the record and send it |

- Plain C with a small bus layer: one for libdragon, others later.
- Must not use libdragon's `dma_read()` or `dma_write()`, which change addresses
  below 0x1000_0000, and must leave the bus idle after register writes. NetCart's
  driver 1.1 already deals with the second [9].
- Dead zones and curves belong in the library, not in the device, so that games
  always get raw values.
- A helper that fills a libdragon `joypad_inputs_t` from OPX would let a game
  support ordinary pads with almost no change.

## 12. Open questions

1. The final base address (Phase 7, once measured).
2. Are 8 slots enough with a wheel, pedals and a shifter as separate devices?
   Should OPX be able to merge them into one record?
3. Which player is which? Proposal: slots are in the order of connection, and the
   game assigns players.
4. The adaptive trigger modes, after trying a DualSense.
