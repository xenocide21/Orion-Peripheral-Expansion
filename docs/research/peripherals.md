# Controllers and other peripherals

What each kind of device can really deliver, and what it takes to support it.

## 1. Pressure-sensitive buttons

| Controller | Pressure on face buttons | Evidence |
|---|---|---|
| DualShock 3 / Sixaxis | **Yes**, 8 bits each: 4 face buttons, 4 D-pad directions, L1, R1, and L2/R2 | **[V]** SDL reads each one from its own report byte [20] |
| Original Xbox (Duke, Controller S) | **Yes**, 8 bits each: A, B, X, Y, black, white, and both triggers | **[V]** TinyUSB's XInput driver reads one byte per button; Linux documents it [21][22] |
| DualShock 2 (PS2) | Yes, over the PS2's own port, not USB | **[A]** Known, not researched. USB adapters vary and many drop the pressure |
| Xbox 360, One, Series | **No.** Triggers only | **[V]** Buttons are single bits in the report [21][22] |
| DualShock 4, DualSense | **No.** L2 and R2 only | **[V]** Buttons are bit fields in Linux's report structures [23] |
| Switch Pro, Joy-Con | **No**, and ZL and ZR are on/off too | **[A]** |

- **Rule for OPX:** a button counts as pressure-sensitive only when the
  controller reports a value for it. A digital button never gets an invented
  one.
- **[V]** Common drivers throw the data away. Linux's DualShock 3 driver ignores
  the analog values of everything except L2 and R2 [24], and its Xbox driver
  reports the original pad's buttons as digital [22].
- **[V]** Libraries need changes as well: the TinyUSB XInput driver reduces the
  original Xbox buttons to on/off above a threshold of 0x20 [21].

## 2. Controllers

| Device | Connection | Protocol | Rumble and extras | Difficulty |
|---|---|---|---|---|
| Generic HID and DirectInput pads | USB | HID, described by the device | Usually none | Low to read, medium to map: button order differs by model |
| Original Xbox | USB through an adapter cable | XID, not HID | Two motors | Low. **[A]** The pad contains its own USB hub |
| Xbox 360 wired | USB | XInput, vendor-specific | Two motors | Low [21] |
| Xbox 360 wireless | Microsoft's USB receiver | XInput with pairing messages | Two motors | Medium [21] |
| Xbox One, Series | USB | GIP, vendor-specific, with a startup sequence | Two motors and two trigger motors | Medium [21] |
| Xbox One S and later, Series | Bluetooth | HID over Bluetooth; Series pads use LE | Rumble | Medium [25] |
| DualShock 3 | USB; Bluetooth after pairing by USB | HID with quirks | Two motors, one of them on/off **[A]** | Medium [20][25] |
| DualShock 4 | USB or Bluetooth Classic | HID with Sony's reports | Two motors, light bar, motion | Medium [23][25] |
| DualSense | USB or Bluetooth Classic | HID with Sony's reports | Haptics, adaptive triggers, motion | Medium; triggers use an unofficial, reverse-engineered format [23][25] |
| Switch Pro, Joy-Con | USB or Bluetooth Classic | HID with Nintendo's handshake | HD rumble, motion | Medium [25] |
| Switch 2 Pro | Bluetooth LE | Nintendo's own service | HD rumble, motion | Medium [25] |

**Bluetooth Classic is a must.** **[V]** DualShock 3, DualShock 4, DualSense and
the Switch controllers all use BR/EDR [25]. A chip that has only Bluetooth LE
cannot connect them. That rules out the ESP32-S3 as the only radio.

"DirectInput" and "XInput" are Windows interfaces, not USB protocols. OPX has to
speak to the devices beneath them: HID for the first, and the Xbox protocols
for the second.

## 3. Wheels, pedals and shifters

| Family | Reading axes | Force feedback |
|---|---|---|
| Wheels with standard HID PID | HID | **[V]** A public USB standard. Linux has one shared driver for it, with extra fixes for some makers [26] |
| Logitech G25, G27, G29 and similar | HID after a command to leave compatibility mode | **[V]** Logitech's own commands, documented by the Linux drivers. Those drivers update the wheel about every 2 ms [27] |
| Logitech G920, G923 (Xbox) | HID | **[V]** A different Logitech protocol, HID++ [28] |
| Thrustmaster, Fanatec | HID | **[H]** Vendor protocols, not researched yet |
| Wheels in Xbox One mode | GIP | **[V]** Listed as unsupported by the xone Linux driver [29]. Not a target |

- **Pedals and shifters** plugged into the wheel arrive in the wheel's report.
  Stand-alone USB sets are normally plain HID **[A]**.
- **H-pattern shifters** report one button per gate, and neutral as none **[A]**.
- **Recommendation:** read any wheel as HID first, then force feedback for HID
  PID wheels and one Logitech family. Add others one at a time, with the device
  in hand.
- **Safety:** a force-feedback wheel can injure. OPX must stop the motor when the
  game stops sending, on reset, and on disconnection.

## 4. Keyboards, mice, flight sticks

- **Keyboards and mice [V]:** TinyUSB has a host driver for both [30]. The simple
  "boot" report covers nearly every model **[A]**.
- **Flight sticks and HOTAS [A]:** mostly plain HID, with many axes and buttons.
  The record format allows 8 axes and 32 buttons; larger sets need an extended
  record.

## 5. Feedback

| Feature | Feasible? |
|---|---|
| Two-motor rumble | Yes, on every pad above that has motors |
| Trigger motors (Xbox One and later) | Yes over USB: the rumble command has a field for each trigger [22] |
| Adaptive triggers (DualSense) | Yes, with community-documented commands [25]. Sony could change them in a firmware update |
| HD rumble, DualSense haptics | Simple strength levels only. Detailed waveforms are audio streams and out of scope for now |
| Wheel force feedback | Constant force first; springs and dampers computed in OPX or the wheel, so that the N64 only sends targets |
