# Technical risk assessment

Likelihood and impact are judgments from the Phase 1 research, not measurements.

| # | Risk | Likelihood | Impact | What to do | Settled in |
|---|---|---|---|---|---|
| R1 | No source for the EXT connector | High | High | Measure a real port first; ask connector makers and the 64DD community; consider a custom part; alternatives B and C | Before Phase 6 |
| R2 | Bus unreliable with cartridge, NetCart and OPX attached | Medium | High | Bus switches at the connector, short traces, tests with several cartridges and board revisions | Phases 6, 7 |
| R3 | A cartridge answers in OPX's window, and both drive the bus | Low | High: errors, possibly damage | Silent until unlocked; listen before driving; test each flash cartridge; keep a second candidate region | Phase 6 |
| R4 | 12 V reaches a signal pin through a wrong pinout or a misaligned plug | Medium | High: destroys console or OPX | Confirm pins with a meter on each console; keyed housing; first tests on a spare console | Phase 6 |
| R5 | The port cannot power OPX | High | Low | USB-C supply from the start | Design |
| R6 | OPX feeds a console that is switched off | Medium | Medium | Switches with I_off; test in both power orders | Phase 6 |
| R7 | Wheel injures someone or runs away | Low | High | Timeout that cannot be turned off, stop on reset, strength limit by default | Phase 4 on |
| R8 | Controller support becomes endless | High | Medium | A published list; add devices one by one; plain HID as the fallback | Ongoing |
| R9 | License conflict: BTstack, or copied driver code | Medium | Medium | Read BTstack's and Raspberry Pi's terms before a firmware release; write our own code from documentation | Phase 6 |
| R10 | Emulator and hardware drift apart | Medium | High | One generated header, one conformance ROM for all | Phase 3 on |
| R11 | Interrupt line shared badly | Medium | Medium | Polling is the standard; open drain only | Phase 2 |
| R12 | Older console revisions or PAL boards differ | Low | Medium | Measure at least two revisions; ask owners for others | Phase 7 |
| R13 | Enclosure does not fit later shells | Medium | Medium | Design for the smaller opening | Phase 8 |
| R14 | Firmware update leaves OPX dead | Low | Medium | Bootloader in ROM, two firmware copies | Phase 6 |
| R15 | FPGA not ready when the game looks for OPX | Low | Low | The library looks again for a second after power-up | Phase 4 |
| R16 | Radio and USB approval needed for sale | High | Medium | Pre-certified radio module; budget for tests before selling | Phase 8 |
| R17 | Trademarks: "Nintendo 64", "PlayStation", "Xbox" | Low | Medium | Describe compatibility only; no logos | Phase 8 |

**The three to work on first: R1, R4 and R2.** All start with the same step, an
afternoon with a console, a meter and a camera.
