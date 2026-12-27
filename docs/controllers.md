# Controllers OPX knows

OPX tells a game which controller is plugged in, so that a game can show the
right button names, choose a layout, or ask for a certain controller. The list
is in [controllers/](../controllers): USB numbers of 536 controllers from
SDL and other open sources, sorted into 35 models. A pad of another brand counts as the
model it behaves as and keeps its own name.

The list only names controllers. What a controller can do always comes from the
device itself.

## Controllers with pressure-sensitive buttons

Very few were ever made. In all of these the buttons themselves are analog, with
up to 256 levels:

| Controller | Pressure on | On a PC | With NetCart Desktop |
|---|---|---|---|
| **Original Xbox**: "Duke", Controller S, and licensed pads of that time | A, B, X, Y, black, white | USB with a breakaway adapter; Windows needs [a driver](../integrations/windows/README.md) | Supported. Not yet tried with a real one |
| **PlayStation 3**: DualShock 3 and Sixaxis | Cross, Circle, Square, Triangle, L1, R1, D-pad | USB; Windows needs a driver such as [DsHidMini](https://github.com/nefarius/DsHidMini) | Recognized, but its button pressure is not read yet |
| **PlayStation 2**: DualShock 2 | Cross, Circle, Square, Triangle, L1, R1, L2, R2, D-pad | Only through an adapter, and many adapters pass on no pressure. No adapter is confirmed yet | Not supported |

Third-party PlayStation 3 pads mostly have plain buttons; no model with pressure
has been confirmed. The numbers cannot tell, so OPX only claims pressure where
it is measured.

**No pressure in the buttons:** Xbox 360, Xbox One, One S, One X, Series X and S,
Elite, PlayStation 4 and 5, all Switch controllers, and modern remakes such as
the Hyperkin Duke. Sony dropped it
[with the DualShock 4](https://gameinformer.com/b/news/archive/2013/10/23/playstation-4-controller-removes-pressure-sensitive-buttons.aspx).
Those with analog triggers still give a game two variable inputs, which is what
gas and brake need.

**Perhaps later:** keyboards with analog keys, such as Wooting's. They measure how
far a key is down rather than how hard it is pressed.

## Models

"Pressure" means that the brand's own controller of this model has it. "Known"
counts the USB numbers in the list, other brands included.

| Number | Model | Button names | Triggers | Pressure | Known |
|---|---|---|---|---|---|
| 0x0101 | Xbox controller (original) | Xbox | analog | yes | 28 |
| 0x0102 | Xbox 360 controller | Xbox | analog | no | 150 |
| 0x0103 | Xbox One controller | Xbox | analog | no | 109 |
| 0x0104 | Xbox One S/X controller | Xbox | analog | no | 4 |
| 0x0105 | Xbox Series X/S controller | Xbox | analog | no | 29 |
| 0x0106 | Xbox Elite controller | Xbox | analog | no | 1 |
| 0x0107 | Xbox Elite controller Series 2 | Xbox | analog | no | 3 |
| 0x0108 | Xbox Adaptive Controller | Xbox | analog | no | 3 |
| 0x0202 | PlayStation 2 DualShock 2 | PlayStation | on or off | yes | 6 |
| 0x0203 | PlayStation 3 controller | PlayStation | analog | yes | 49 |
| 0x0204 | PlayStation 4 controller | PlayStation | analog | no | 65 |
| 0x0205 | PlayStation 5 DualSense | PlayStation | analog | no | 13 |
| 0x0206 | PlayStation 5 DualSense Edge | PlayStation | analog | no | 1 |
| 0x0207 | PlayStation 5 Access controller | PlayStation | analog | no | 1 |
| 0x0301 | Switch controller | Nintendo | on or off | no | 18 |
| 0x0302 | Switch Pro Controller | Nintendo | on or off | no | 5 |
| 0x0303 | Joy-Con pair | Nintendo | on or off | no | 3 |
| 0x0304 | Joy-Con (left) | Nintendo | on or off | no | 2 |
| 0x0305 | Joy-Con (right) | Nintendo | on or off | no | 2 |
| 0x0306 | Switch 2 Pro Controller | Nintendo | on or off | no | 3 |
| 0x0307 | Switch 2 controller | Nintendo | on or off | no | 3 |
| 0x0308 | N64 controller for Switch | Nintendo | on or off | no | 1 |
| 0x0309 | SNES controller for Switch | Nintendo | on or off | no | 1 |
| 0x030A | Genesis/Mega Drive controller for Switch | Nintendo | on or off | no | 1 |
| 0x030B | GameCube controller | Nintendo | analog | no | 2 |
| 0x0401 | Steam Controller (2015) | Xbox | analog | no | 7 |
| 0x0402 | Steam Deck | Xbox | analog | no | 1 |
| 0x0403 | Steam Controller (new) | Xbox | analog | no | 4 |
| 0x0404 | Stadia Controller | Xbox | analog | no | 1 |
| 0x0405 | Luna Controller | Xbox | analog | no | 2 |
| 0x0406 | NVIDIA Shield Controller | Xbox | analog | no | 3 |
| 0x0407 | 8BitDo controller | Nintendo | analog | no | 7 |
| 0x0408 | HORIPAD for Steam | Xbox | analog | no | 2 |
| 0x0409 | Logitech F series (switch on D) | Xbox | on or off | no | 3 |
| 0x040A | 8BitDo controller for PC | Xbox | analog | no | 3 |

- The Xbox One X came with the same controller as the One S.
- An adapter shows its own number, not that of the controller behind it.
- Many Switch pads of other brands use the Pro Controller's number and appear as
  one.
- Wheels, guitars, drums and dance pads are left out. They are not gamepads.

## What a game can ask for

OPX is optional unless the developer decides otherwise. With
[libopx](../sdk/libopx/README.md) a game states what it needs, and it can be as
strict as it likes:

```c
/* a second stick and analog triggers, on any controller */
static const opx_need_t twin_stick = { .axes = OPX_AXIS_RX | OPX_AXIS_RY | OPX_AXIS_LT | OPX_AXIS_RT };

/* real pressure on the A button (Cross) */
static const opx_need_t pressure = { .pressure = 1 << OPX_PRESSURE_SOUTH };

/* only these two controllers */
static const uint16_t sony[] = { OPX_MODEL_PS4, OPX_MODEL_PS5, 0 };
static const opx_need_t only_sony = { .models = sony };

if (!opx_detect())                     message("This game needs an OPX.");
else if (opx_find(&twin_stick, 0) < 0) message("Connect a controller with two sticks.");
```

`opx_missing(slot, &need)` says what a certain controller lacks. For hints on the
screen, `opx_button_name(slot, OPX_BTN_SOUTH)` gives "A", "CROSS" or "B",
whichever is printed on the player's controller.

Buttons are numbered by position, so a mapping made for one gamepad works on all
of them. Ask for abilities rather than models wherever that is enough: then
controllers that OPX does not know work as well.

## How a controller is recognized

By its USB vendor and product number, which also Bluetooth controllers have. A
real OPX reads them from the controller. In an emulator it depends on the PC:

- **Windows** passes all Xbox-style controllers to programs under one name, "Xbox
  360 Controller", also an Xbox One pad. NetCart Desktop therefore asks Windows'
  device list for the numbers. If several different Xbox-style pads are plugged
  in from the start, it cannot tell which is which and says "Xbox controller".
- **Linux** passes the numbers on.

If a controller is not recognized, everything still works; it is only called by
the name it gives itself, and the model is 0.

## Sources

[SDL's controller list](https://github.com/libsdl-org/SDL/blob/main/src/joystick/controller_list.h)
([notice](../controllers/NOTICE)), the Linux driver
[xpad](https://github.com/torvalds/linux/blob/master/drivers/input/joystick/xpad.c)
for the original Xbox, and [peripherals.md](research/peripherals.md) for pressure.
None of it was measured by this project. To add a controller, add a line to
`EXTRA` in [generate.py](../controllers/generate.py) and run it.
