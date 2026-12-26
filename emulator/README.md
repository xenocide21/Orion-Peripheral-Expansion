# Virtual OPX

`opx_dev.c` and `opx_dev.h` are OPX as the N64 sees it: lock, registers,
snapshots, device information and feedback of
[protocol 0.1](../docs/protocol/opx-protocol.md), in plain C with no
dependencies. An emulator passes on addresses and 16-bit reads and writes; the
program around it puts controllers in and takes rumble out. The header explains
each function.

| Emulator | State |
|---|---|
| ares, in NetCart Desktop | Works on the branch `claude/virtual-opx` of N64-NetCart |
| Mupen64Plus | Works in a test build of the public libretro core. Not in NetCart Desktop's builds yet, because those need Orion's source |
| Orion | Not started |

## What it leaves out

- Interrupts, the pairing commands, and every device without a real source. CAPS
  says so: it announces rumble and nothing else.
- Snapshots appear once per video field, where hardware would make about one per
  millisecond.
- Everything electrical, and bus timing. That it works here says nothing about
  either on a console.
- Real pressure, with one exception. The browser's Gamepad API does not deliver
  it, so NetCart Desktop reads original Xbox controllers over USB itself (tested
  with a simulated controller only). For other pads it can simulate pressure, and
  the device's name then says so.
