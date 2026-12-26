# Contributing

OPX is in its research phase. The most useful contributions right now are
measurements on real consoles and corrections with a source.

## Rules for claims

1. Mark every technical claim **[V]**, **[A]** or **[H]** as the README defines.
2. A **[V]** needs a source in `docs/research/bibliography.md`. For source code
   or board files, give the commit.
3. An emulator shows what software sees. It is not evidence for voltages,
   currents or real bus timing.
4. A measurement names the console's board revision and region, the instrument
   and the setup, and includes the raw capture.
5. Never check in a schematic, test result or implementation that is not real.
   A folder with nothing to hold says so in its README.

## Safety

The EXT port has 12 V pins next to 3.3 V signals. Do not connect a prototype to
a console until its pinout has been confirmed with a meter on that console.

## Licenses

- **Software, firmware, gateware, documentation:** MIT.
- **Hardware design files (recommended, undecided):** CERN-OHL-P-2.0, the
  permissive CERN license. It fits MIT's spirit and is what OpeN64 and
  PicoCart64 use [3][8]. CERN-OHL-S-2.0 is the alternative if modified boards
  should have to be published too.
- **Emulator code:** Mupen64Plus is GPL-2.0 and ares is ISC [5][6]. Our own OPX
  device can be MIT in both, but a built Mupen64Plus core stays GPL.
- **Bluetooth:** BTstack, which Raspberry Pi's SDK uses, is not MIT. Its terms
  need checking before any firmware release (risk R9).

Do not copy code or schematics from a project whose license does not allow it,
and do not use Nintendo's confidential documents or leaked source.
