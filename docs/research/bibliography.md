# Bibliography

Read in December 2026. Commits are given so that every claim can be checked
against the same text.

## Console and bus

1. **Console Artisan, Nintendo 64 Repair Reference.**
   https://consoleartisan.com/reference/n64/ . Pin tables for the slot and the EXT
   port (`P6`, `50P-EXT`), supply ratings, board revisions. It marks its EXT table as
   coming from a single schematic.
2. **Wikipedia, Doctor V64** and **64DD.** https://en.wikipedia.org/wiki/Doctor_V64 ,
   https://en.wikipedia.org/wiki/64DD . Background only.
3. **OpeN64**, a recreated NUS-CPU-03 board. https://github.com/cy-888/OpeN64 , commit
   4c40512f, CERN-OHL-P-2.0. The net list was read from `OpeN64/OpeN64.kicad_pcb`,
   connector `P6`.
4. **SummerCart64.** https://github.com/Polprzewodnikowy/SummerCart64 .
   `docs/01_memory_map.md`, `fw/rtl/n64/n64_pi.sv`, `fw/rtl/n64/n64_top.sv`,
   `fw/project/lcmxo2/sc64.lpf`.
5. **ares.** https://github.com/ares-emulator/ares , commit 620acad1, ISC.
   `ares/n64/pi/`, `ares/n64/dd/`.
6. **Mupen64Plus core.** https://github.com/mupen64plus/mupen64plus-core , commit
   eb403312, GPL-2.0. `src/device/device.c`, `device.h`, `rcp/pi/pi_controller.c`.
7. **libdragon**, preview branch. https://github.com/DragonMinded/libdragon , commit
   39d0d60. `src/dma.c`, `include/dma.h`, `src/sram.c`, `src/usb.c`,
   `src/interrupt.c`, `include/interrupt.h`, `include/dd.h`.
8. **PicoCart64.** https://github.com/kbeckmann/PicoCart64 , commit cff8e80. Hardware
   under CERN-OHL-P-2.0.
9. **NetCart.** https://github.com/xenocide21/N64-NetCart , commit 0c0cfd6. `SPEC.md`,
   `desktop/native/netcart_dev.hpp`, `desktop/renderer/input.js`,
   `reference-emulator/`, `driver/CHANGELOG.md`.
10. **N64 power supply pinout and ratings.** https://english.cxem.net/pinout/pinout19.php .
    Read only as a search summary; it agrees with [1].
11. **64DD H8 ROM disassembly.** https://github.com/Thar0/64DD-H8-ROM , commit afdb83a.
    Used only for its README's description of the drive.
12. **Analogue 3D, Compatible Media.**
    https://www.analogue.co/support/3d/guide/compatible-media

## Controllers and drivers

20. **SDL**, DualShock 3 driver. https://github.com/libsdl-org/SDL ,
    `src/joystick/hidapi/SDL_hidapi_ps3.c`.
21. **tusb_xinput.** https://github.com/Ryzee119/tusb_xinput , `xinput_host.c`, README.
22. **Linux xpad driver.** https://github.com/torvalds/linux ,
    `drivers/input/joystick/xpad.c`, and
    https://www.kernel.org/doc/html/v6.9/input/devices/xpad.html
23. **Linux hid-playstation driver.** Same repository,
    `drivers/hid/hid-playstation.c`. Report structures of DualShock 4 and DualSense.
24. **Linux hid-sony driver.** Same repository, `drivers/hid/hid-sony.c`, comment in
    `sixaxis_mapping`.
25. **Bluepad32, supported gamepads.** https://github.com/ricardoquesada/bluepad32 ,
    `docs/supported_gamepads.md`.
26. **Linux HID PID drivers.** Same repository as [22],
    `drivers/hid/usbhid/hid-pidff.c`, `drivers/hid/hid-universal-pidff.c`.
27. **Logitech wheel drivers.** `drivers/hid/hid-lg4ff.c`, and
    https://github.com/berarma/new-lg4ff (README: timer settings).
28. **Logitech G920 force feedback patch.** https://lkml.iu.edu/1511.2/04949.html
29. **xone.** https://github.com/medusalix/xone , README, supported devices.

## Components

30. **TinyUSB.** https://github.com/hathach/tinyusb , README.
31. **Pico-PIO-USB.** https://github.com/sekigon-gonnoc/Pico-PIO-USB , README.
32. **RP2350 datasheet.** https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf .
    Pin types, USB host, mask ROM, erratum RP2350-E9.
33. **ESP-USB host library.** https://github.com/espressif/esp-usb ,
    `docs/en/usb_host.rst`.
34. **ST AN4879, USB hardware guidelines.** https://www.st.com/resource/en/application_note/an4879-usb-hardware-design-guidelines-for-stm32-microcontrollers-stmicroelectronics.pdf .
    Read only as a search summary; the claim resting on it is marked [A].
35. **ESP-IDF Bluetooth overview, ESP32-S3.**
    https://docs.espressif.com/projects/esp-idf/en/v5.3/esp32s3/api-guides/bluetooth.html
36. **Raspberry Pi Radio Module 2.**
    https://www.raspberrypi.com/news/raspberry-pi-radio-module-2-available-now-at-4/
37. **Pico 2 W datasheet.** https://datasheets.raspberrypi.com/picow/pico-2-w-datasheet.pdf
38. **Lattice iCE40 UltraPlus.**
    https://www.latticesemi.com/en/Products/FPGAandCPLD/iCE40UltraPlus
39. **TI SN74CB3T16211 datasheet.** https://www.ti.com/lit/ds/symlink/sn74cb3t16211.pdf

## Software, browsers, latency

40. **Street Racer 64.** https://github.com/xenocide21/Street-Racing-64 , commit d07d274.
    `src/car.h`, `src/car.c`, `src/main.c`, `src/netplay.c`, `src/sound.c`.
41. **MDN browser compatibility data.** https://github.com/mdn/browser-compat-data ,
    `api/GamepadHapticActuator.json`, `GamepadButton.json`, `HID.json`, `USB.json`,
    `Bluetooth.json`.
42. **WebUSB specification.** https://github.com/WICG/webusb , `index.bs`, protected
    interface classes.
43. **WebHID blocklist.** https://github.com/WICG/webhid , `blocklist.txt`.
44. **Electron, device access.** https://github.com/electron/electron ,
    `docs/tutorial/devices.md`.
45. **Controller latency tests.**
    https://gamepadla.com/compare/sony-dualsense-edge_vs_xbox-core-controller.html .
    Stick latency. Other sites report different figures.
46. **BlueRetro.** https://github.com/darthcloud/BlueRetro , README.

## Wanted but not reached

- **N64brew Wiki** (https://n64brew.dev), pages Parallel Interface, 64DD and Game Pak.
  The site refused automated access. It is the community's best reference and should
  be compared with the port reference by hand.
- **ConsoleMods Wiki, N64 connector pinouts**
  (https://consolemods.org/wiki/N64:Connector_Pinouts): the same. Its expansion-port
  section is reported to have no table [1].
- A 64DD service manual, or any measurement of its current draw.
- A part number for the EXT connector or its counterpart.
- Orion's source code.
