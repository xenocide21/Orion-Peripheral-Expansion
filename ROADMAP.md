# Roadmap

Each phase ends with a review. No dates are given, because the order depends on
when a console and test equipment are available.

| Phase | Goal | Needs | Done when |
|---|---|---|---|
| **1. Research** (this) | Is it feasible, and what is unknown? | Sources | The reports are reviewed and a direction is chosen |
| **2. Specification** | Protocol 0.1, register header, `libopx` interface | Phase 1 approved | The header is generated from the document; open questions answered |
| **3. Virtual prototype** | OPX in ares and Mupen64Plus, with scripted input | Approval to branch NetCart Desktop | The conformance ROM passes on both cores; released NetCart games still pass |
| **4. Diagnostic software** | `libopx` and a diagnostic ROM; real controllers through NetCart Desktop | Phase 3; a DualShock 3 or original Xbox pad | Every device, value and motor is visible on screen |
| **5. Street Racer 64** | Progressive pedals, high-resolution steering, feedback | Phase 4; approval to change the game | Plays as before without OPX; races online with mixed players |
| **6. Physical prototype** | Bench board, bus board, first connection | Port measured; connector solved | The conformance ROM passes on one console |
| **7. Validation** | Latency, stability, several consoles and cartridges, NetCart alongside | Phase 6; a NetCart prototype | Every target in the feasibility report is measured |
| **8. Production** | Final board, enclosure, documents, firmware | Phase 7 | Someone else can build one from the files |

## Can run early

- **Port measurements (from Phase 6):** any time a console and a meter are at hand.
  They decide the connector question.
- **Controller bench board (from Phase 6):** needs only an RP2350 board and pads.

## Decisions wanted after Phase 1

1. Direction: EXT port, FPGA plus RP2350 plus radio module, polling by DMA.
2. Working address 0x05F0_0000 for the virtual prototype, final after measuring.
3. Hardware license: CERN-OHL-P-2.0 recommended.
4. Approval to add a virtual OPX to NetCart Desktop on a branch.
