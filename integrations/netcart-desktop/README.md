# NetCart Desktop

The virtual OPX runs in NetCart Desktop, part of
[N64-NetCart](https://github.com/xenocide21/N64-NetCart). `desktop/README.md`
there says how to use it. `opx_dev.c`, `opx_dev.h`, `opx_protocol.h` and the
[controller list](../../controllers) there are copies of the files here. Protocol
0.2 is on the branch `claude/controllers` until its next release.

The other way round, these are copies from there, for anyone who wants to
connect OPX to another emulator:

| File | What it does |
|---|---|
| `host.js` | Puts the gamepads a browser window sees into OPX's slots, and hands rumble back |
| `controllers.js` | Finds a gamepad's model in the controller list. On Windows it reads the device list for the Xbox-style ones, which the browser gives no numbers for |
| `xid.js` | Reads original Xbox controllers over WebUSB, with their button pressure. On Windows they need [this setup](../windows/README.md) |
| `opx_dev.hpp` | OPX on ares' cartridge bus |
| `mupen64plus/` | OPX on Mupen64Plus' bus, and the patch that connects it. Mupen64Plus is GPL-2.0-or-later, and so is a build with it |

