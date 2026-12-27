# OPX protocol 0.2

What a game sees of OPX: the contract between games, the device and emulators.
Constants and structures for C are in
[opx_protocol.h](../../sdk/libopx/include/opx_protocol.h). The virtual OPX in
[emulator/](../../emulator/README.md) implements this version.

**Status: 0.2, for trying out.** Until 1.0 anything may still change, and the
base address stays open until it has been measured on a real console. No hardware
exists yet. All of it is a design choice of this project unless marked otherwise.
Section 14 lists what changed.

## 1. Principles

- The N64 polls. One DMA per frame brings the complete state of every device.
- A read is always one consistent moment, never half old and half new.
- OPX says what a device really has. Nothing is invented.
- A game that knows nothing of OPX gets a normal N64 controller (section 12).
- New versions add. They never change or remove (section 10).
- Values are big-endian. Registers are 32 bits and accessed as whole words.

## 2. Window

One 64 KiB window. Working base for the virtual device: `0x05F0_0000`, for
the reasons in [NetCart coexistence](../architecture/netcart-coexistence.md#2-address-space).
Software uses offsets from one `OPX_BASE` constant.

| Offset | Size | Contents | Access |
|---|---|---|---|
| 0x0000 | 256 B | Registers | 32-bit read/write |
| 0x0400 | 1 KiB | Snapshot: 32-byte header, then 8 device records of 64 bytes | DMA or read |
| 0x0800 | 1 KiB | Device information: 8 records of 128 bytes | DMA or read |
| 0x0C00 | 512 B | Feedback: 8 records of 64 bytes | DMA or write |
| Other | | Reserved. Reads return 0, writes do nothing | |

- The feedback area is write-only and reads 0. The snapshot and information
  areas ignore writes. A write-only register reads 0.
- A register takes effect when its second halfword arrives. A transfer that
  brings only half a word changes nothing.
- The address goes up during a transfer and stays inside the window.

## 3. Detection and locking

After power-up, /RESET or /NMI, OPX is **locked**: it drives nothing and ignores
everything except writes to KEY. Unlocking sets every register to its value after
power-up and clears the feedback area. Devices that are plugged in stay so, and
STATUS "devices changed" is set after a reset if there are any.

1. Write `0x4F505831` ("OPX1"), then `0x554E4C4B` ("UNLK"), to KEY.
2. Read ID and ID_INV. OPX is present if ID is `0x4F505831` and ID_INV is
   `0xB0AFA7CE`, its complement.
3. Read VERSION. Go on only if the protocol's major number is known.

The two keys must follow each other with no other write to OPX in between. With
nothing there, the bus returns the low half of the address in both halves of the
word, so neither value can appear by chance. Writing `0xFFFFFFFF` to KEY locks
OPX again.

## 4. Registers

| Offset | Name | Access | Meaning |
|---|---|---|---|
| 0x00 | KEY | W | Unlock and lock |
| 0x04 | ID | R | "OPX1" |
| 0x08 | ID_INV | R | Complement of ID |
| 0x0C | VERSION | R | [31:24] protocol major, [23:16] minor, [15:0] firmware build |
| 0x10 | HARDWARE | R | [31:16] board type (0 = virtual), [15:0] board revision |
| 0x14 | CAPS | R | bit0 interrupt, bit1 event queue, bit2 Bluetooth, bit3 rumble, bit4 force feedback, bit5 adaptive triggers, [15:8] number of device slots. Bit1, the event queue, is always 0 in this version |
| 0x18 | STATUS | R | bit0 ready, bit1 devices changed, bit2 error, bit3 pairing |
| 0x1C | CONTROL | W | bit0 reset: registers and feedback as after unlock, bit1 clear "devices changed", bit2 clear error, bit3 stop all feedback, bit4 start pairing, bit5 stop pairing |
| 0x20 | DEVICES | R | [7:0] one bit per connected slot, [15:8] count |
| 0x24 | SEQUENCE | R | Number of the newest snapshot. It may already be past the one being read |
| 0x28 | TIME | R | Free-running microseconds, wraps after 71 minutes |
| 0x2C | ERROR | R | Last error: 0 none, 1 feedback for an empty slot, 2 a device OPX does not support, 3 a device failed, 4 too little power, 5 internal |
| 0x30 | IRQ_ENABLE | W | bit0 devices changed, bit1 new snapshot. All 0 after unlock, and without effect if CAPS has no interrupt |
| 0x34 | IRQ_STATUS | R | Pending causes |
| 0x38 | IRQ_ACK | W | Write 1 to clear a cause |
| 0x3C | FEEDBACK_GO | W | One bit per slot: use that slot's feedback record now |
| 0x40 | FEEDBACK_TIMEOUT | W | Milliseconds without FEEDBACK_GO until motors stop. 250 after unlock. 0 means 250, and more than 1,000 means 1,000: it cannot be turned off |

## 5. Snapshot

Reading offset 0x0400 as the **first address of a transfer** picks the newest
complete snapshot and holds it until 0x0400 is addressed again. The FPGA keeps
three buffers: one held for the N64, the newest complete one, and one being
filled. A transfer split at a page boundary
sends a new address, but not 0x0400, so it stays in the same snapshot. Before
the first read of 0x0400 after power-up the area holds zeros.

Because one address cycle decides, the first word and the rest must come from
one DMA, or from CPU reads that start at 0x0400.

**Header, 32 bytes**

| Offset | Type | Field |
|---|---|---|
| 0 | u32 | Sequence number |
| 4 | u32 | Time it was taken, in µs (compare with TIME) |
| 8 | u8 | Connected slots, one bit each |
| 9 | u8 | Reserved, 0 |
| 10 | u16 | Low half of STATUS when the snapshot was taken |
| 12 | | Reserved, 0 |
| 28 | u32 | Sequence number again. If it differs from the first, discard |

**Gamepad, wheel or flight stick record, 64 bytes**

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
| 60 | u16 | Number of the device's last report. The same as last time: nothing new. 0: connected, but no report yet |
| 62 | u16 | Reserved, 0 |

- **Keyboard:** bytes 4 to 35 are a 256-bit map of HID key codes. Code `c` is bit
  `c & 7` of byte `4 + c / 8`.
- **Mouse:** buttons at 4; at 8, 12 and 16, running totals of X, Y and wheel as
  s32. The game subtracts the last values it saw, so no movement is lost.
- **Other** (type 6), for devices OPX has no layout for: buttons at 4 and up to
  twelve axes as s16 from 8, both in the device's own order. The game has to let
  the player assign them.
- Bytes 0 to 3 and 56 to 63 mean the same in every record. Bytes a type does not
  use are 0.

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

An axis that a device does not have reads 0. A trigger that is only on or off is
a button, not an axis.

**Honesty rule.** The device information holds a pressure mask with one bit per
index, set only when the controller reports a real value there. For every other
index the pressure byte is 0, even while the button is held. `libopx` returns
"not supported" for those rather than a number.

## 7. Device information, 128 bytes

| Offset | Type | Field |
|---|---|---|
| 0 | u8 | Type, as in the snapshot |
| 1 | u8 | Link: 0 USB, 1 Bluetooth Classic, 2 Bluetooth LE, 3 virtual |
| 2 | u16 | Connection count |
| 4 | u16 x 2 | USB vendor and product number |
| 8 | u32 | Buttons it has |
| 12 | u16 | Analog axes it has, from bit 0: left X, left Y, right X, right Y, left trigger, right trigger, steering, accelerator, brake, clutch, handbrake, H-pattern shifter. For type 6: one bit per axis |
| 14 | u16 | **Pressure mask** |
| 16 | u8 | Real bits of pressure resolution, 0 if unknown |
| 17 | u8 | Real bits of steering or stick resolution, 0 if unknown |
| 18 | u16 | Feedback it accepts, from bit 0: large motor, small motor, trigger motors, constant force, spring, damper, friction, adaptive triggers, periodic effect |
| 20 | u16 | Steering range in degrees, 0 if unknown |
| 22 | u16 | Measured time between reports, in 0.1 ms, 0 if unknown |
| 24 | u8 | N64 controller port this device also plays as (section 12): 1 to 4, or 0 for none |
| 25 | u8 | Button labels: 0 unknown, 1 Xbox, 2 PlayStation, 3 Nintendo |
| 26 | u16 | Model: which controller it is, or behaves as; 0 if unknown. The numbers are in [controllers.md](../controllers.md) |
| 28 | | Reserved, 0 |
| 64 | char x 32 | Name, padded with zeros |
| 96 | | Reserved, 0 |
| 126 | u16 | Connection count again |

This area has no latch. If the two connection counts differ, the device was
changed during the read: read again. An empty slot reads 0 everywhere.

**The model is for names and for games that ask for one controller.** It never
says what a controller can do: buttons, axes, pressure and feedback are the
fields above, filled in from the device itself. A pad of another brand carries
the model it behaves as and keeps its own name. When OPX cannot tell, the model
is 0; it does not guess. The labels can be known without the model.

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
record at that moment. Fields the device cannot do are ignored. For an empty slot
nothing happens but error 1; the other slots in the same write still take theirs.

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

- **Interrupt, optional (CAPS bit0):** for hot-plugging, or for reading input at
  an exact time. Off by default; the handler reads IRQ_STATUS and writes IRQ_ACK.
- **Event queue, later (CAPS bit1):** short presses between two frames, with
  timestamps, for keyboards and rhythm games. Not needed for driving, so it is
  not in this version. 0x1000 to 0x13FF are kept free for it.

## 10. Versions

- Major 0 is the draft and may change. From major 1 on, only additions within a
  major number: reserved fields, codes and bits get a meaning.
- Software ignores bits, types and fields it does not know. Reserved fields read
  0 and are written 0.
- Games carry their own `libopx`, so the registers are the contract, as with
  NetCart. A later major number must keep answering the "OPX1" key as version 1.

## 11. libopx

The driver is in [sdk/libopx](../../sdk/libopx/README.md).

| Function | Does |
|---|---|
| `opx_init()` / `opx_shutdown()` | Unlock and check / stop feedback and lock |
| `opx_detect()` | True if OPX is there |
| `opx_get_version()`, `opx_get_capabilities()` | VERSION, CAPS |
| `opx_poll()` | Reads the snapshot, and keeps feedback from timing out |
| `opx_poll_ahead()` | Optional: starts the read early, so that `opx_poll()` need not wait |
| `opx_get_device_count()`, `opx_get_device_info()` | From the header and information records |
| `opx_get_button()`, `opx_get_axis()`, `opx_get_device()` | From the last snapshot |
| `opx_get_n64_port()` | The port a device also plays as (section 12) |
| `opx_get_pressure()` | A value, or "not supported" |
| `opx_get_model()`, `opx_get_family()` | Which controller, and whose button labels |
| `opx_button_name()` | "A", "CROSS" or "RB", as printed on this controller |
| `opx_missing()`, `opx_find()` | Whether a controller has what the game asks for, and what is missing |
| `opx_set_rumble()`, `opx_set_force_feedback()` | Fill the record and send it |

- Plain C with a small bus layer: one for libdragon, others later.
- Must not use libdragon's `dma_read()` or `dma_write()`, which change addresses
  below 0x1000_0000, and must leave the bus idle after register writes. NetCart's
  driver 1.1 already deals with the second [9].
- Dead zones and curves belong in the library, not in the device, so that games
  always get raw values.
- A helper that fills a libdragon `joypad_inputs_t` from OPX would let a game
  support ordinary pads with almost no change.

### Games that require something

OPX is an extra unless the developer decides otherwise. A game may insist on OPX,
on abilities (a second stick, more buttons, measured pressure) or on certain
models. `opx_need_t` states it, `opx_find()` finds a controller that has it, and
`opx_missing()` says what to tell the player. [controllers.md](../controllers.md#what-a-game-can-ask-for)
has examples.

- Ask for abilities, not models, wherever that is enough. Controllers that OPX
  does not recognize, and ones that do not exist yet, then work too.
- A game that requires OPX must say so on the screen when there is none. Without
  OPX it still starts on every console, with the controller in the socket.

## 12. Games that do not use OPX

Commercial games, and homebrew without OPX support, read the four controller
sockets and nothing else. For them OPX does the translation itself: it plays the
part of a standard N64 controller and sends what the modern one does, in N64
terms. The game needs no patch and no driver, and cannot tell the difference.

**It is always on.** OPX does not wait to find out whether a game uses it. Each
device that is assigned to a port answers there from power-up on, whether OPX is
locked or unlocked, before, during and after a game that uses the window. There
is no switch that a game could leave in the wrong position, so a crash, a reset
or another cartridge always ends in a working controller.

**A game that uses OPX** reads the window and ignores the ports whose devices it
has. Byte 24 of the device information names the port, so that one player is not
counted twice. Several devices may name the same port. A game may also mix: an
original controller in port 1 and an OPX device for player 2.

**What OPX sends.** The answers of a standard controller: 14 buttons and the
stick. This is the default for a gamepad; the player can change it, and OPX
remembers it for each controller:

| N64 | From |
|---|---|
| A, B | South, West |
| Z | Left trigger |
| L | Left shoulder |
| R | Right shoulder or right trigger |
| Start | Start |
| D-pad | D-pad |
| C up, down, left, right | Right stick; North and East are also C up and C down |
| Stick | Left stick. Full tilt is about 80, as on an original controller, not the 127 the format could hold |

- Pressure and analog triggers become on or off here. The format has no room for
  more.
- An unassigned port, or one whose device is unplugged, does not answer, as with
  an empty socket.
- OPX should also answer as a Rumble Pak when the device has motors, and pass
  the rumble on. A Controller Pak is not planned for the first version.

**Hardware consequence.** The expansion port cannot carry this. Its one
controller-style line, EXTJOY, is channel 5, which belongs to the cartridge's
save chip; the four sockets' lines are not on the connector (see the
[pinout](../electrical/expansion-port-reference.md)). So OPX needs a short lead
from the unit to each controller socket it plays as: one for one player, up to
four. The leads only carry the N64 controller signal. Everything else stays on
the expansion port, and original controllers work in the other sockets.

In an emulator there is nothing to plug in: the emulator's own controller input
is the translation, and the host fills in byte 24.

## 13. Open questions

1. The final base address, once it has been measured on a console.
2. The adaptive trigger modes, after trying a DualSense.
3. Whether the leads to the controller sockets are fixed or can be unplugged, and
   how many come with the unit.
4. Whether a wheel's effects need more than the fields in section 8, after trying
   a wheel.

Settled for this version, and open to change after use:

- **Slots.** Eight. A wheel, pedals and a shifter that are separate USB devices
  take a slot each. OPX does not merge them, because it cannot know which belong
  together; a game or `libopx` can.
- **Which player is which.** OPX fills the lowest free slot. Slots are not
  players: the game assigns those.

## 14. Changes

**0.2:** bytes 25 to 27 of the device information: button labels and model. They
were reserved and 0, so 0.1 games and devices work with 0.2 ones.

**0.1, since the draft:**

| Change | Why |
|---|---|
| The header's "slots with a new report" is gone | OPX takes a snapshot about every millisecond and a game reads one every 16 ms or more, so the bits would nearly always describe the wrong interval. The report number in each record answers the question |
| The connection count is repeated at the end of a device information record | That area has no latch, so a game could read half of one device and half of the next |
| The event queue is left out | Nothing needs it yet |
| "Light" is out of the feedback list, "periodic effect" is in | The record had no field for a light, and had fields for the periodic effect that no bit announced |
| Section 12, and byte 24 of the device information | A game without OPX support must get a normal controller, without being changed |
| Record type 6 has a layout | Controllers OPX does not know would have had none |
| Error codes, limits and what each write does in odd cases are written down | Two implementations have to agree on them |
