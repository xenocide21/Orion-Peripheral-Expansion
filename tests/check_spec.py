#!/usr/bin/env python3
"""The specification and sdk/libopx/include/opx_protocol.h say the same.

Compares the register table, the areas, the button and pressure numbers and the
offset of every field in the record tables. Needs a C compiler (CC, or cc).

    python3 tests/check_spec.py
"""
import os, re, subprocess, sys, tempfile
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPEC = open(os.path.join(ROOT, "docs/protocol/opx-protocol.md"), encoding="utf-8").read()
INCLUDE = os.path.join(ROOT, "sdk/libopx/include")

def section(start, end):
    return SPEC[SPEC.index(start):SPEC.index(end, SPEC.index(start))]

def rows(text):
    for line in text.splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if line.startswith("|") and re.match(r"^(0x[0-9A-Fa-f]+|\d+)", cells[0]):
            yield cells

checks = []   # (C expression, value in the specification, where)
def check(c, value, where): checks.append((c, value, where))

for off, size, *_ in rows(section("## 2. Window", "## 3.")):
    name = {0: "REGISTERS", 0x400: "SNAPSHOT", 0x800: "INFO", 0xC00: "FEEDBACK"}[int(off, 16)]
    check("OPX_AREA_" + name, int(off, 16), "section 2")
registers = list(rows(section("## 4. Registers", "## 5.")))
for off, name, *_ in registers: check("OPX_REG_" + name, int(off, 16), "section 4")
text = section("## 3. Detection", "## 4.")
for value, name in zip(re.findall(r"`(0x[0-9A-F]{8})`", text), ["OPX_KEY_1", "OPX_KEY_2", "OPX_ID", "OPX_ID_INV", "OPX_KEY_LOCK"]):
    check(name, int(value, 16), "section 3")
check("OPX_BASE", int(re.search(r"device: `(0x\w+)`", SPEC).group(1).replace("_", ""), 16), "section 2")
major, minor = map(int, re.match(r"# OPX protocol (\d+)\.(\d+)", SPEC).groups())
check("OPX_PROTOCOL_MAJOR", major, "title"); check("OPX_PROTOCOL_MINOR", minor, "title")

FIELDS = {
    "opx_header_t": ("**Header", "**Gamepad", ["sequence", "time", "connected", "reserved0", "status", "reserved1", "sequence_end"]),
    "opx_record_t": ("**Gamepad", "- **Keyboard", ["type", "flags", "connection", "pad.buttons", "pad.lx", "pad.lt", "pad.steer", "pad.accel",
                     "pad.gear", "pad.hat", "pad.pressure", "pad.gyro", "report_time", "report_count", "reserved"]),
    "opx_info_t": ("## 7.", "## 8.", ["type", "link", "connection", "vendor", "buttons", "axes", "pressure", "pressure_bits", "axis_bits",
                   "feedback", "steer_range", "interval", "port", "family", "model", "reserved0", "name", "reserved1", "connection_end"]),
    "opx_feedback_t": ("## 8.", "## 9.", ["large", "trigger_left", "force", "spring_center", "spring", "adaptive_mode", "adaptive",
                       "periodic", "periodic_rate", "reserved"]),
}
for struct, (start, end, names) in FIELDS.items():
    table = list(rows(section(start, end)))
    if len(table) != len(names): sys.exit(f"{struct}: {len(table)} rows in the specification, {len(names)} here")
    for (off, *_), name in zip(table, names): check(f"offsetof({struct}, {name})", int(off), struct)

BUTTONS = ["SOUTH", "EAST", "WEST", "NORTH", "L1", "R1", "L2", "R2"]
PRESSURE = ["SOUTH", "EAST", "WEST", "NORTH", "L1", "R1"]
for bit, _, index in list(rows(section("## 6.", "**Honesty rule")))[:8]:
    check(f"OPX_BTN_{BUTTONS[int(bit)]}", 1 << int(bit), "section 6")
    if index.isdigit(): check(f"OPX_PRESSURE_{PRESSURE[int(index)]}", int(index), "section 6")

defined = set(re.findall(r"#define (OPX_REG_\w+)", open(os.path.join(INCLUDE, "opx_protocol.h")).read()))
missing = defined - {"OPX_REG_" + r[1] for r in registers}
if missing: sys.exit(f"registers only in the header: {sorted(missing)}")

with tempfile.TemporaryDirectory() as tmp:
    src, exe = os.path.join(tmp, "t.c"), os.path.join(tmp, "t")
    with open(src, "w") as f:
        f.write('#include <stdio.h>\n#include <stddef.h>\n#include "opx_protocol.h"\nint main(void) {\n')
        for c, _, _ in checks: f.write(f'printf("%lu\\n", (unsigned long)({c}));\n')
        f.write("return 0; }\n")
    subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-I", INCLUDE, src, "-o", exe], check=True)
    got = [int(x) for x in subprocess.run([exe], check=True, capture_output=True, text=True).stdout.split()]
bad = [(c, v, g, w) for (c, v, w), g in zip(checks, got) if v != g]
for c, v, g, w in bad: print(f"{w}: {c} is {g:#x} in the header, {v:#x} in the specification")
print(f"{len(checks) - len(bad)} of {len(checks)} values agree")
sys.exit(bool(bad))
