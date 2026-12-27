# Tests

| Test | Checks |
|---|---|
| `python3 tests/check_spec.py` | The specification's tables and `opx_protocol.h` agree |
| `python3 tests/check_controllers.py` | The controller list, `opx_protocol.h` and [docs/controllers.md](../docs/controllers.md) agree |
| `tests/test_opx_dev.c` (command at its top) | The virtual device follows the protocol, over its bus functions |
| `tests/rom/` | The same from the N64's side, on an emulator or later on hardware |

## The test ROM

Build it with [libdragon](https://github.com/DragonMinded/libdragon) (preview
branch): `N64_INST=/path/to/libdragon make` in `tests/rom`. It runs 26 checks, or
29 if a NetCart is plugged in too, and then shows live what each controller
sends. The right trigger drives the motors. Without an OPX it says so and keeps
looking.

It has run on ares and Mupen64Plus only, never on a console.
