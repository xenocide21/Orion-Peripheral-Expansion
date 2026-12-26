# Street Racer 64 as the reference game

Findings from reading the source of version 0.23.0 (commit d07d274) [40]. 
**Update, 26 Dec 2026:** step 1 below and a first rumble are in the game's branch
[claude/opx](https://github.com/xenocide21/Street-Racing-64/tree/claude/opx)
(0.24.0-opx.1, `src/pads.c`), for gamepads. Measured with pretend controllers in
both emulators: the same frame rate in all nine scenes of the game's benchmark,
at most 0.2 ms more processor time per picture with OPX, none without. An online
race against a copy without OPX works. Not tried with a real controller or on a
console; wheels are not supported yet.

## It is closer than expected

- **[V]** The physics already take steering, throttle and brake as fractions
  from 0 to 1 (steering -1 to 1). Only the N64 buttons make them on or off:
  `main.c` sets `.throttle = j.btn.a` and `.brake = j.btn.b`.
- **[V]** The handbrake is on or off in the physics, and there is no clutch. Both
  would be new work in `car.c`.
- **[V]** Manual gears exist in drag races only, with one button to shift up.
- **[V]** Online play sends each car's position and motion, not button presses, so
  analog input needs no new packets. If the driving physics change, `GAME_VER`
  has to go up.
- **[V]** Sound effects are held in memory, so little cartridge traffic would
  delay OPX while driving **[A]**.

## Control plan

| Control | Pressure pad (DualShock 3, original Xbox) | Trigger pad (Xbox, DualSense) | Wheel |
|---|---|---|---|
| Throttle | South, pressure | Right trigger | Accelerator |
| Brake | West, pressure | Left trigger | Brake |
| Handbrake | East, pressure | Button | Lever or button |
| Steering | Left stick | Left stick | Wheel |
| Shift | Shoulders | Shoulders | Paddles or shifter |
| Clutch | - | - | Clutch pedal |

The face-button rows are a proposal. On a DualShock 3 the triggers are analog too,
so the player should be able to choose.

## Order of work

| Step | Change | Size |
|---|---|---|
| 1 | Progressive throttle and brake, higher-resolution steering, both pedals at once | Small |
| 2 | Rumble: collisions, ABS, wheelspin, road surface | Small to medium |
| 3 | Progressive handbrake | Medium: drifting was tuned around on/off, so it needs play testing |
| 4 | Manual gears in every race, sequential shifter | Medium |
| 5 | Force feedback from the front tires | Medium, needs a wheel |
| 6 | Clutch and H-pattern | Large: new physics |

## Rules

- Without OPX, nothing changes.
- With OPX, the extra options appear by themselves, and the N64 controller keeps
  working.
- **Fairness:** progressive pedals may be an advantage in timed and online races.
  Whether they share leaderboards is a design decision for later.
