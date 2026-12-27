#!/usr/bin/env python3
"""controllers/, sdk/libopx/include/opx_protocol.h and docs/controllers.md agree.

    python3 tests/check_controllers.py
"""
import json, os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def read(p): return open(os.path.join(ROOT, p), encoding="utf-8").read()

known, listed = json.loads(read("controllers/models.json")), json.loads(read("controllers/controllers.json"))
models, families = known["models"], known["families"]
header, doc = read("sdk/libopx/include/opx_protocol.h"), read("docs/controllers.md")
bad = []
def check(ok, what):
    if not ok: bad.append(what)

defined = {k: int(v, 0) for k, v in re.findall(r"#define OPX_MODEL_(\w+)\s+(\w+)", header) if k != "UNKNOWN"}
check(defined == {k: m["number"] for k, m in models.items()}, "models in the header")
check({k: int(v) for k, v in re.findall(r"#define OPX_FAMILY_(\w+)\s+(\d+)", header)} == families, "families in the header")
check(len(set(defined.values())) == len(defined), "a model number is used twice")
for k, m in models.items():
    check(m["family"] in families, f"{k}: family")
    count = sum(1 for c in listed.values() if c[0] == k)
    row = next((l for l in doc.splitlines() if l.startswith(f"| 0x{m['number']:04X} | {m['name']} |")), "")
    cells = [c.strip() for c in row.strip("|").split("|")]
    check(len(cells) == 6 and cells[4] == ("yes" if m.get("pressure") else "no") and cells[5] == str(count), f"{k}: row in docs/controllers.md")
for ids, (model, *name) in listed.items():
    check(re.fullmatch(r"[0-9a-f]{4}:[0-9a-f]{4}", ids) and model in models, ids)
    label = name[0] if name else models[model]["name"]
    check(0 < len(label) <= 31 or not name, f"{ids}: name does not fit in the information record")
    check(re.fullmatch(r"[ -~]+", label), f"{ids}: name")
check(f"numbers of {len(listed)} controllers" in doc and f"into {len(models)} models" in " ".join(doc.split()), "counts in docs/controllers.md")
for b in bad: print(b)
print(f"{len(listed)} controllers, {len(models)} models: " + ("they agree" if not bad else f"{len(bad)} problems"))
sys.exit(bool(bad))
