# Preliminary hardware architecture

For review. Nothing here is a schematic, and no part is ordered or tested.

## 1. Block diagram

```mermaid
flowchart LR
  N64["N64 EXT port"] <--> ISO["Bus switches<br/>off until ready"]
  ISO <--> FPGA["FPGA<br/>address decode, registers,<br/>triple-buffered snapshots"]
  FPGA <-->|"SPI and 2 signal lines"| MCU["Microcontroller<br/>USB host, drivers,<br/>feedback, updates"]
  MCU <--> HUB["USB hub"] <--> PORTS["4 USB-A ports"]
  MCU <--> BT["Bluetooth radio<br/>Classic and LE"]
  PWR["USB-C 5 V input"] --> HUB
  PWR --> MCU
  PWR --> FPGA
  FPGA -.->|"open drain, optional"| INT["/INT"]
  MCU -->|"leads, 1 to 4"| JOY["Controller sockets<br/>as normal N64 controllers"]
```

## 2. Who does what

| Part | Job | Never does |
|---|---|---|
| Bus switches | Keep OPX off the bus until it is powered and configured | |
| FPGA | Answers the N64 in time, holds complete snapshots, takes commands, counts time | Knows nothing about controllers |
| Microcontroller | USB, Bluetooth, pairing, turning each device's report into the OPX format and into a normal N64 controller on the [leads](../protocol/opx-protocol.md#12-games-that-do-not-use-opx), effects, updates | Never has to meet the parallel bus's timing |
| N64 | Reads one snapshot per frame, sends feedback targets | Never sees USB or Bluetooth |

This is the 64DD's split of ASIC and microcontroller, and also NetCart's split
of FPGA and ESP32.

## 3. Rules on the bus

1. **Silent by default.** On the expansion port OPX drives nothing until a game has written the unlock
   key, so no existing game can be disturbed.
2. **Own window only.** It drives AD only while /RD is low and the latched
   address is inside its window.
3. **No gating.** OPX sits beside the cartridge, not between it and the console,
   so it cannot hold a cartridge back. Its window must be free by design.
4. **Reset means off.** /RESET or /NMI locks the registers again, releases /INT
   and stops every motor.
5. **Never touch** the lockout lines, EXTJOY, audio or CSYNC.

## 4. Power

- **Proposal:** a USB-C 5 V input powers all of OPX. With no cable, OPX is simply
  absent, the bus switches stay open, and the console plays as usual with an
  original controller. The leads are dead too then.
- **[H]** Small loads might run from the console's 12 V pins, which would allow
  Bluetooth-only use without a second cable. That waits for the current
  measurements.
- **[A]** OPX may be on while the console is off. The bus switches must then keep
  it from feeding the console through its signal pins.

## 5. Updates, recovery and diagnostics

- **Updates:** by USB from a computer. The RP2350's ROM bootloader cannot be
  erased, so a failed update can always be repeated **[V]** [32]. The
  microcontroller updates the FPGA's configuration.
- **Reset and pairing** buttons, recessed.
- **LEDs:** power, bus unlocked, one per USB port, Bluetooth, error.
- **Update from the N64:** left out for now. It would let a faulty game damage
  the device.

## 6. Enclosure

A flat box under the console, much thinner than a 64DD, with USB ports facing
the player. The EXT cover is taken off and kept; nothing else changes on the
console. Limits: the smaller opening on NUS-CPU-05 and later, the console's feet
and ventilation, and the force when the console is lifted. None of this can be
drawn before the port is measured.

## 7. Prototype steps

1. **Bench board without a console:** RP2350 board, radio and hub, printing the
   OPX records over serial. It proves controllers, pressure and feedback.
2. **Bus board against a simulated N64:** a second microcontroller plays the
   console and tries the fastest timing.
3. **Breakout on the real port, listening only.** It measures and drives nothing.
4. **First connection** to a console kept for tests, with current limits.

Steps 1 and 2 need neither the EXT connector nor a console.
