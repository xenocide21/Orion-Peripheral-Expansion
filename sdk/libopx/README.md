# libopx

[include/opx_protocol.h](include/opx_protocol.h) is protocol 0.2 as C constants
and structures, for games, firmware and emulators alike.

[include/opx.h](include/opx.h) and [src/opx.c](src/opx.c) are the driver for
libdragon games. Copy the three files into a game; the header shows how to use
them. Without an OPX every call is harmless. The [test ROM](../../tests/rom) uses
it, on the virtual OPX in ares and Mupen64Plus. It has never run on a console.

Which controller is connected, its button names, and what a game may ask for:
[docs/controllers.md](../../docs/controllers.md).

Not in it yet: keyboards and mice as anything but raw records, dead zones and
curves, and other bus layers than libdragon's.
