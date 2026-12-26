# Emulator integration feasibility

**Result:** a virtual OPX is feasible in both cores with modest work, and it
follows a path NetCart has already proven. It can start before any hardware
exists. What limits it is the controller side: a browser can reach only part of
what a desktop app can.

**Since then:** the virtual device exists; see [emulator/](../../emulator/README.md).
This report is kept as it was written in Phase 1.

## 1. Shape

```mermaid
flowchart LR
  ROM["N64 game with libopx"] --> BUS["Emulated PI bus"]
  BUS --> DEV["Virtual OPX: registers,<br/>snapshots, feedback records"]
  DEV <--> HOST["Host side: reads real controllers,<br/>writes OPX records"]
  HOST <--> D["Desktop: SDL3 or raw HID"]
  HOST <--> W["Browser: Gamepad API, WebHID"]
  HOST <--> S["Tests: scripted input"]
```

The left half is the hardware's register behavior and is the same everywhere. The
right half stands in for the microcontroller. The game cannot tell, and no
game-specific patch exists.

## 2. ares

- **[V]** ares has a list of bus devices. A device implements `piAddress`,
  `piReadHalf` and `piWriteHalf`, then calls `pi.attach()` [5].
- **[V]** NetCart Desktop's native core already adds NetCart this way, in one
  header, `desktop/native/netcart_dev.hpp` [9]. OPX would be a second header.
- **[V]** ares leaves 0x0500_05C0 to 0x05FF_FFFF unanswered [5].
- **Work needed for interrupts:** only the 64DD sets the CART interrupt, and it
  sets the line directly [5]. With a second source, the two have to be combined.
- **License:** ISC, no conflict.

## 3. Mupen64Plus

- **[V]** The core maps memory ranges to handlers in `device.c`, and chooses a DMA
  handler by address in `get_pi_dma_handler` [6]. NetCart's patch hooks into both
  places [9].
- **[V]** With a 64DD loaded, the whole of 0x05xx_xxxx belongs to it [6]. The OPX
  check has to come first in both places.
- **License:** GPL-2.0. An MIT device file can be included; the built core is GPL.

## 4. Orion on the web

Orion's source was not available for this investigation. This section relies on
NetCart's documentation, which describes the Mupen64Plus core that Orion uses
and how NetCart was added to it [9]. The core side would be the Mupen64Plus
patch. The controller side depends on the browser:

| Browser feature | Chrome, Edge | Firefox | Safari | Useful for |
|---|---|---|---|---|
| Gamepad API, buttons with values | Yes | Yes | Yes | Sticks, triggers, buttons |
| Rumble (`playEffect`) | Yes | No | Yes, 16.4 and later | Two motors |
| Trigger rumble | Yes, 126 and later | No | No | Xbox trigger motors |
| WebHID | Yes, 89 and later | No | No | Raw reports: DualShock 3 pressure, DualSense triggers |
| WebUSB | Yes, 61 and later | No | No | Non-HID devices such as the original Xbox pad |
| Web Bluetooth | Partly | No | No | LE only; no use for Sony or Switch pads |

**[V]** From MDN's compatibility data [41].

- **[A] Pressure through the Gamepad API is not dependable.** The interface has a
  value for each button, but the drivers under it mostly drop the pressure (see
  [peripherals](../research/peripherals.md#1-pressure-sensitive-buttons)).
- **[V] WebUSB cannot open HID devices** [42], so a DualShock 3 needs WebHID.
- **[V] WebHID blocks keyboards and mice** [43]. Those come from ordinary page
  events.
- **[H]** WebHID could drive a wheel's force feedback in Chrome. The permission
  prompt, other drivers holding the device, and timing are untested.
- Each WebHID or WebUSB device needs a click and a permission from the player.

## 5. Desktop

- **[V]** NetCart Desktop is an Electron app and reads pads through the browser's
  Gamepad API, treating every button as on or off [9]. Electron offers WebHID too
  [44].
- **Recommended:** a native input module using SDL3. **[V]** SDL reads the
  DualShock 3's pressure as ten extra axes [20], and has drivers for most pads in
  scope.
- **[V] Catch:** that SDL driver is off by default on Windows and Linux. On
  Windows a DualShock 3 also needs a driver, and SDL's source names DsHidMini
  [20]. The app has to switch it on and tell the player.
- **[A]** The original Xbox pad works through libusb with a small driver of our
  own; on Windows the player has to assign a generic USB driver first.
- **Wheels:** SDL has a haptics interface that covers constant force, springs and
  dampers **[A]**.

## 6. What works where

| Feature | Browser | Desktop | Hardware |
|---|---|---|---|
| Sticks, triggers, buttons | Yes | Yes | Yes |
| DualShock 3 pressure | Chrome and Edge, by WebHID, if the system lets go of the pad **[H]** | Yes | Yes |
| Original Xbox pressure | Doubtful | Yes, with setup | Yes |
| Rumble | Not in Firefox | Yes | Yes |
| Adaptive triggers | Chrome and Edge, by WebHID | Yes | Yes |
| Wheel force feedback | Not planned | Yes | Yes, family by family |
| Keyboard and mouse | Yes, page events | Yes | Yes |

## 7. Keeping the two worlds the same

- One header, generated from the protocol document, for library, emulators and
  firmware.
- One conformance ROM. It has to pass on Mupen64Plus, on ares and, one day, on a
  console.
- The emulated device copies the unpleasant parts too: silent while locked, open
  bus, snapshot selection, the feedback timeout.
- HARDWARE reports board type 0 for virtual, for bug reports only. Games must not
  behave differently.
- **Emulators do not prove hardware.** Bus timing, contention and electrical load
  are invisible to them.
- **Scripted input** can replace the controllers, so tests need no devices.

## 8. Effort

| Step | Size |
|---|---|
| ares device, polling only | Small |
| Mupen64Plus device and patch | Small to medium |
| Scripted input and conformance ROM | Medium |
| SDL3 input module for NetCart Desktop, Windows and Linux | Medium |
| WebHID for Orion | Medium, limited to Chrome and Edge |
| Force feedback on wheels | Large, and needs real wheels |

None of this has been started. NetCart, NetCart Desktop and Orion are unchanged.
