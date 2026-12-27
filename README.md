# Orion Peripheral Expansion (OPX)

OPX is a planned open-source add-on for the Nintendo 64. It is meant to plug
into the EXT port under the console, where the 64DD went, and let N64 homebrew
talk to modern controllers, wheels, keyboards and mice, including inputs the
N64 never had: pressure-sensitive buttons, analog triggers, variable rumble
and force feedback.

It does not replace or speed up the console's processors, and it does not
modify the console. A game that supports OPX still plays with a normal N64
controller when OPX is absent.

For every other game, commercial ones included, OPX itself acts as a normal N64
controller, through a short lead to the controller socket. See
[section 12 of the protocol](docs/protocol/opx-protocol.md#12-games-that-do-not-use-opx).

**Status: specification 0.2 and a virtual device (26 Dec 2026).** The protocol is
written down, and an emulated OPX that follows it works in NetCart Desktop 0.4. So does the first driver for games, [libopx](sdk/libopx/README.md).
Original Xbox controllers need [this setup](integrations/windows/README.md) on
Windows. No hardware or firmware exists yet, and nothing here has been
measured on a real console.

## What the research found

- **It looks feasible.** The EXT port carries the same bus as the cartridge
  slot, plus an interrupt line and extra 12 V pins, and the 64DD proves that a
  device there can work beside a cartridge.
- **The bus is not the bottleneck.** Reading one controller should take about
  14 µs, under 0.1% of a video field, by the timing model in
  [`tools/pi_timing.py`](tools/pi_timing.py).
- **OPX and NetCart can share the console**, because their address windows do
  not overlap. OPX cannot silence a cartridge the way NetCart can, so its
  window has to be one that no cartridge answers.
- **Few controllers have pressure-sensitive face buttons.** The DualShock 3 and
  the original Xbox controllers do. Xbox 360 and later, DualShock 4, DualSense
  and Switch controllers do not; most of those have analog triggers instead.
- **Biggest unknowns:** the mating connector, and how much power the port can
  give. Both need a real console and a meter.

## Documents

| # | Deliverable | File |
|---|---|---|
| 1 | Project README | this file |
| 2 | Technical feasibility report | [docs/feasibility/feasibility-report.md](docs/feasibility/feasibility-report.md) |
| 3 | Expansion-port technical reference | [docs/electrical/expansion-port-reference.md](docs/electrical/expansion-port-reference.md) |
| 4 | Preliminary hardware architecture | [docs/architecture/hardware-architecture.md](docs/architecture/hardware-architecture.md) |
| 5 | Protocol specification 0.2 | [docs/protocol/opx-protocol.md](docs/protocol/opx-protocol.md), as C: [opx_protocol.h](sdk/libopx/include/opx_protocol.h) |
| 6 | Emulator integration feasibility | [docs/feasibility/emulator-integration.md](docs/feasibility/emulator-integration.md) |
| 7 | NetCart coexistence analysis | [docs/architecture/netcart-coexistence.md](docs/architecture/netcart-coexistence.md) |
| 8 | Hardware component comparison | [docs/research/component-comparison.md](docs/research/component-comparison.md) |
| 9 | Technical risk assessment | [docs/feasibility/risk-assessment.md](docs/feasibility/risk-assessment.md) |
| 10 | Development roadmap | [ROADMAP.md](ROADMAP.md) |
| 11 | Bibliography | [docs/research/bibliography.md](docs/research/bibliography.md) |
| + | **Controllers OPX knows, and which have pressure-sensitive buttons** | [docs/controllers.md](docs/controllers.md) |
| + | Virtual OPX | [emulator/README.md](emulator/README.md) |
| + | Tests and the test ROM | [tests/README.md](tests/README.md) |
| + | Controllers and other peripherals | [docs/research/peripherals.md](docs/research/peripherals.md) |
| + | Street Racer 64 as reference game | [integrations/street-racer-64/README.md](integrations/street-racer-64/README.md) |

## How claims are marked

| Mark | Meaning |
|---|---|
| **[V]** Verified | Read directly in the cited source: a datasheet, a specification, or the source code or board files of a working project. It does not mean measured by this project. |
| **[A]** Assumption | A reasonable engineering conclusion from verified facts, not confirmed itself. |
| **[H]** Hypothesis | Not confirmed. It needs a measurement or a better source before anything depends on it. |

Numbers in square brackets, such as [3], refer to the
[bibliography](docs/research/bibliography.md).

## Folders

`docs/` holds the research and the specification, `controllers/` the list of
known controllers, `emulator/` the virtual device,
`tests/` the checks and the test ROM, `tools/` the timing model. The other folders
contain only a note on what will go there and in which phase, so that nothing
looks finished that is not.

## Related projects

- [NetCart](https://github.com/xenocide21/N64-NetCart): networking through the
  cartridge slot. OPX does not need it, and neither replaces the other.
- [Street Racer 64](https://github.com/xenocide21/Street-Racing-64): the first
  game planned to support OPX.

## License

Software, firmware and documentation: [MIT](LICENSE). For the hardware design
files, CERN-OHL-P-2.0 is recommended and not yet decided; see
[CONTRIBUTING.md](CONTRIBUTING.md#licenses).

OPX is a homebrew project and is not affiliated with Nintendo.
