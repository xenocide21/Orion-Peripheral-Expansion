#!/usr/bin/env python3
"""Writes controllers.json: USB vendor and product number -> which controller.

    python3 controllers/generate.py <SDL's controller_list.h>

The numbers come from src/joystick/controller_list.h of SDL
(https://github.com/libsdl-org/SDL; its notice is in NOTICE), and from EXTRA
below for controllers that list leaves out. models.json says what each model is.
"""
import json, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
MODELS = json.load(open(os.path.join(HERE, "models.json")))["models"]

TYPES = {"XBox360Controller": "XBOX_360", "XBoxOneController": "XBOX_ONE", "XBoxEliteController": "XBOX_ELITE", "PS3Controller": "PS3",
         "PS4Controller": "PS4", "XInputPS4Controller": "PS4", "PS5Controller": "PS5", "PS5EdgeController": "PS5_EDGE",
         "SwitchProController": "SWITCH_PRO", "SwitchInputOnlyController": "SWITCH", "XInputSwitchController": "SWITCH",
         "Switch2ProController": "SWITCH2_PRO", "Switch2InputOnlyController": "SWITCH2", "SwitchJoyConLeft": "SWITCH_JOYCON_L",
         "SwitchJoyConRight": "SWITCH_JOYCON_R", "SwitchJoyConPair": "SWITCH_JOYCONS", "SteamController": "STEAM", "SteamControllerV2": "STEAM",
         "SteamControllerNeptune": "STEAM_DECK", "SteamControllerTriton": "STEAM_2", "8BitDoController": "EIGHTBITDO", "HoriSteamController": "HORI_STEAM"}

# Not gamepads: they would be recognized as a controller whose buttons they lack.
NOT_PADS = re.compile(r"guitar|drum|wheel|dance|taiko|midi|x-plorer|kiosk|rock band|wooting|mousething|tac pro|mascon|big button|beat pad|dj hero|keyboard|pxn v900", re.I)
NO_NAME = re.compile(r"unknown|from sdl|user log|\?\?|generic|knockoff|knock off", re.I)
# Windows gives this number to every Xbox One and Series pad, so it names none.
SHARED = {(0x045e, 0x02ff)}

# vendor, product, model, name (None: the model's own name)
EXTRA = [
    (0x045e, 0x02ea, "XBOX_ONE_S", None), (0x045e, 0x02e0, "XBOX_ONE_S", None), (0x045e, 0x02fd, "XBOX_ONE_S", None), (0x045e, 0x0b20, "XBOX_ONE_S", None),
    (0x045e, 0x0b12, "XBOX_SERIES", None), (0x045e, 0x0b13, "XBOX_SERIES", None),
    (0x045e, 0x0b0a, "XBOX_ADAPTIVE", None), (0x045e, 0x0b0c, "XBOX_ADAPTIVE", None), (0x045e, 0x0b21, "XBOX_ADAPTIVE", None),
    (0x045e, 0x0b00, "XBOX_ELITE_2", None), (0x045e, 0x0b05, "XBOX_ELITE_2", None), (0x045e, 0x0b22, "XBOX_ELITE_2", None),
    # original Xbox: numbers as in the Linux driver xpad
    (0x045e, 0x0202, "XBOX", None), (0x045e, 0x0285, "XBOX", None), (0x045e, 0x0287, "XBOX", None), (0x045e, 0x0288, "XBOX", None), (0x045e, 0x0289, "XBOX", None),
    (0x046d, 0xca84, "XBOX", "Logitech Cordless (Xbox)"), (0x046d, 0xca88, "XBOX", "Logitech Compact (Xbox)"),
    (0x0738, 0x4506, "XBOX", "Mad Catz Wireless (Xbox)"), (0x0738, 0x4516, "XBOX", "Mad Catz Control Pad (Xbox)"),
    (0x0738, 0x4520, "XBOX", "Mad Catz Control Pad Pro (Xbox)"), (0x0738, 0x4526, "XBOX", "Mad Catz Control Pad Pro (Xbox)"),
    (0x0738, 0x4522, "XBOX", "Mad Catz LumiCON (Xbox)"), (0x0738, 0x4536, "XBOX", "Mad Catz MicroCON (Xbox)"),
    (0x0738, 0x4556, "XBOX", "Mad Catz Lynx (Xbox)"), (0x0738, 0x4586, "XBOX", "Mad Catz MicroCON WL (Xbox)"),
    (0x0c12, 0x8801, "XBOX", "Nyko (Xbox)"), (0x0c12, 0x8802, "XBOX", "Zeroplus (Xbox)"), (0x0c12, 0x8810, "XBOX", "Zeroplus (Xbox)"),
    (0x0c12, 0x880a, "XBOX", "Pelican Eclipse (Xbox)"), (0x0e4c, 0x1097, "XBOX", "Radica Gamester (Xbox)"), (0x0e4c, 0x3510, "XBOX", "Radica Gamester (Xbox)"),
    (0x0e6f, 0x0003, "XBOX", "Logic3 Freebird (Xbox)"), (0x0e6f, 0x0005, "XBOX", "Eclipse Wireless (Xbox)"), (0x0e6f, 0x0006, "XBOX", "Edge Wireless (Xbox)"),
    (0x0e6f, 0x0008, "XBOX", "Afterglow Pro (Xbox)"), (0x0f30, 0x0202, "XBOX", "Joytech Advanced (Xbox)"), (0x0f30, 0x8888, "XBOX", "BigBen XBMiniPad (Xbox)"),
    (0x102c, 0xff0c, "XBOX", "Joytech Wireless (Xbox)"),
    (0x054c, 0x0268, "PS3", "PS3 DualShock 3/Sixaxis"),
    (0x054c, 0x05c4, "PS4", "PlayStation 4 DualShock 4"), (0x054c, 0x09cc, "PS4", "PlayStation 4 DualShock 4"), (0x054c, 0x0ba0, "PS4", "PlayStation 4 DualShock 4"),
    (0x054c, 0x0ce6, "PS5", None), (0x054c, 0x0df2, "PS5_EDGE", None), (0x054c, 0x0e5f, "PS5_ACCESS", None),
    (0x057e, 0x2009, "SWITCH_PRO", None), (0x057e, 0x2069, "SWITCH2_PRO", None), (0x057e, 0x200e, "SWITCH_JOYCONS", None),
    (0x057e, 0x2006, "SWITCH_JOYCON_L", None), (0x057e, 0x2007, "SWITCH_JOYCON_R", None), (0x057e, 0x2008, "SWITCH_JOYCONS", None),
    (0x057e, 0x2067, "SWITCH_JOYCON_L", "Joy-Con 2 (left)"), (0x057e, 0x2066, "SWITCH_JOYCON_R", "Joy-Con 2 (right)"), (0x057e, 0x2068, "SWITCH_JOYCONS", "Joy-Con 2 pair"),
    (0x057e, 0x2017, "SWITCH_SNES", None), (0x057e, 0x2019, "SWITCH_N64", None), (0x057e, 0x201e, "SWITCH_GENESIS", None),
    (0x057e, 0x0337, "GAMECUBE", "GameCube controller adapter"), (0x057e, 0x2073, "GAMECUBE", "GameCube pad for Switch 2"),
    # adapters for PlayStation 2 controllers; they pass on no pressure
    (0x0810, 0x0001, "PS2", "PlayStation 2 pad on an adapter"), (0x0810, 0x0003, "PS2", "PlayStation 2 pad on an adapter"),
    (0x0925, 0x8866, "PS2", "PlayStation 2 pad on an adapter"), (0x0925, 0x8888, "PS2", "PlayStation 2 pad on an adapter"),
    (0x1345, 0x1000, "PS2", "PlayStation 2 pad on an adapter"), (0x1345, 0x6005, "PS2", "PlayStation 2 pad on an adapter"),
    (0x1949, 0x041a, "LUNA", None), (0x0955, 0xb400, "SHIELD", None),
    (0x2dc8, 0x6012, "EIGHTBITDO_PC", "8BitDo Ultimate 2 Wireless"), (0x2dc8, 0x3106, "EIGHTBITDO_PC", "8BitDo Ultimate Wired"),
    (0x2dc8, 0x310a, "EIGHTBITDO_PC", "8BitDo Ultimate 2C Wireless"),
    (0x25f0, 0xc121, "PS3", None), (0x24c6, 0x5b02, "XBOX_360", None), (0x0925, 0x0005, "PS3", None), (0x8888, 0x0308, "PS3", None),
    (0x20d6, 0xa711, "SWITCH", "PowerA Wired Controller Plus"), (0x20d6, 0xa715, "SWITCH", "PowerA Fusion Arcade Stick"),
    (0x0e6f, 0x0193, "SWITCH2_PRO", "Turtle Beach Wireless RGB"), (0x146b, 0x0605, "PS4", "NACON PS4 controller"),
    (0x146b, 0x0611, "XBOX_ONE", "NACON Revolution 3"), (0x0c12, 0x0e10, "PS4", "Armor 3 Pad PS4"), (0x0c12, 0x0ef8, "XBOX_360", None),
    (0x18d1, 0x9400, "STADIA", None), (0x1949, 0x0419, "LUNA", None), (0x0955, 0x7210, "SHIELD", None), (0x0955, 0x7214, "SHIELD", None),
    (0x046d, 0xc216, "LOGITECH_F", "Logitech F310 (switch on D)"), (0x046d, 0xc218, "LOGITECH_F", "Logitech F510 (switch on D)"),
    (0x046d, 0xc219, "LOGITECH_F", "Logitech F710 (switch on D)"),
    (0x046d, 0xc21d, "XBOX_360", "Logitech F310"), (0x046d, 0xc21e, "XBOX_360", "Logitech F510"), (0x046d, 0xc21f, "XBOX_360", "Logitech F710"),
]
MICROSOFT_OWN = {0x028e, 0x028f, 0x0291, 0x02a1, 0x02a9, 0x0719, 0x02d1, 0x02dd, 0x02e3}

def tidy(name):
    name = re.split(r"\s+--?\s+|\s*http|,|\.(?:\s|$)| added | only | when ", name)[0]
    name = re.sub(r"\s*\([^)]*\)?", "", name).replace('"', "").replace("8Bitdo", "8BitDo").replace("PDP INJUSTICE", "PDP Injustice").strip()
    name = re.sub(r"\s+(for|For) (Nintendo |Microsoft )?(Xbox 360|Xbox One|Xbox|PS3|PS4|PS5|Switch 2|Switch|iOS)$", "", name)
    name = re.sub(r"[^\x20-\x7e]+", "", name).strip()
    name = re.sub(r"\b(madcats|madcatz|mad cats)\b", "Mad Catz", name, flags=re.I)
    if "logitech xinput" in name: name = "Logitech gamepad"
    name = name[:1].upper() + name[1:]
    if len(name) > 31: name = name.replace(" Controller", "").replace("Nintendo Switch ", "")
    if len(name) > 31: name = name[:31].rsplit(" ", 1)[0]      # what fits in OPX's information record
    return name if len(name) > 3 and not NO_NAME.search(name) else None

def main():
    text = open(sys.argv[1], encoding="utf-8").read()
    out = {}
    for m in re.finditer(r'^\s*\{ MAKE_CONTROLLER_ID\s*\( (0[xX]\w+), (0[xX]\w+) \), k_eControllerType_(\w+), (?:NULL|"([^"]*)") \},?\s*(?://\s*(.*))?$', text, re.M):
        ids, kind, name, comment = (int(m[1], 16), int(m[2], 16)), m[3], m[4], m[5] or ""
        if kind not in TYPES or ids in SHARED or NOT_PADS.search(f"{name} {comment}"): continue
        model = TYPES[kind]
        if model == "XBOX_ONE" and "Series X" in f"{name} {comment}": model = "XBOX_SERIES"
        if model.startswith("STEAM"): name = comment = ""
        out.setdefault(ids, [model, tidy(name or comment)])
    for vendor, product, model, name in EXTRA: out[vendor, product] = [model, name]
    for product in MICROSOFT_OWN: out[0x045e, product][1] = None
    rows = []
    for (vendor, product), (model, name) in sorted(out.items()):
        if model not in MODELS: sys.exit(f"no model {model}")
        rows.append(f'  "{vendor:04x}:{product:04x}": ' + json.dumps([model] + ([name] if name else [])))
    with open(os.path.join(HERE, "controllers.json"), "w") as f: f.write("{\n" + ",\n".join(rows) + "\n}\n")
    print(f"{len(rows)} controllers, {sum(1 for r in rows if ', ' in r)} with a name of their own")

main()
