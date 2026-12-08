# Smooth Slope Builder

A Satisfactory mod that adds three build modes to square foundations:

- **Smooth Slope** climbs or drops between two heights in a smooth curve instead of a hard ramp.
- **Smooth Turn** bends a level road 90° into a J curve.
- **Smooth Bridge** fills the gap between two foundations, ramps or slopes, and bends sideways to reach a foundation
  off to one side.

Everything it builds is a normal vanilla foundation. There is nothing to unlock, and the foundations stay if you remove the mod.

## Install

1. Install SML 3.12.1 or newer. Satisfactory Mod Manager (<https://smm.ficsit.app>) installs it with any mod, or
   download it from <https://ficsit.app/mod/SML>.
2. Download [SmoothSlopeBuilder.zip](https://github.com/Abi822/Satisfactory-Sloped-Curve-Builder/releases/latest/download/SmoothSlopeBuilder.zip)
   from the latest release.
3. Unzip it into `<game folder>\FactoryGame\Mods`. You should end up with
   `FactoryGame\Mods\SmoothSlopeBuilder\SmoothSlopeBuilder.uplugin`.
4. Start the game.

The download works on the Windows game from Steam and from Epic. It has no dedicated server build.

To remove the mod, delete the `SmoothSlopeBuilder` folder.

## Smooth Slope

Modes: **Smooth Slope**, **Smooth Slope (2 wide)**, **(3 wide)** and **(4 wide)**.

1. Pick a square foundation in the build menu and switch build mode (**R** by default) until a Smooth Slope mode shows.
2. Place the start foundation. Snapping, locking and nudging work as usual. Wide modes show the extra lanes beside it.
3. Click. The slope leaves through the side of the start foundation that faces your aim.
4. Aim to set the length, in whole foundations.
   - **Mouse wheel** raises or lowers the end by 1 m.
   - **Hold Ctrl** to put the end at the height you aim at. The height stays when you let go.
   - **Aim at the top of a ramp** in line with the slope to end on that ramp instead of a flat foundation.
5. Click to build. Right-click goes back to step 2.

The start and end foundations sit flat on the grid. The foundations between them tilt a little more each step, hold
the steepest angle, then ease back. Every joint is closed, with no gaps above or below.

Limits: up to 128 foundations long and 200 m up or down. A slope that changes height needs at least 4 foundations.
The steepest tilt is 40°. If the slope does not fit, the hologram turns red and says why.

## Smooth Turn

Modes: **Smooth Turn**, **Smooth Turn (2 wide)**, **(3 wide)** and **(4 wide)**.

1. Pick a square foundation and switch build mode (**R**) until a Smooth Turn mode shows.
2. Place the start foundation, the same way as for Smooth Slope.
3. Click. The turn leaves through the side of the start foundation that faces your aim.
4. Aim where the end foundation should go, ahead and off to the left or right. The road bends toward that side, and
   the end foundation sits a quarter turn round on the grid.
5. Click to build. Right-click goes back to step 2.

The bend is as big as the shorter of the two distances, ahead or across. The rest is straight foundations before or
after it. The joints turn a little more each step through the middle of the bend, then ease back.

The turn stays level. The foundations in the bend are stretched so the outside edge is closed all the way round. They
overlap on the inside, and the tops can flicker where they overlap. Wide modes need more room: if the turn is too tight
for the width, the hologram turns red and says so. Limits: up to 64 foundations ahead and 64 across.

## Smooth Bridge

1. Pick a square foundation and switch to **Smooth Bridge**.
2. Aim at the top of the foundation, ramp or slope on one side of the gap and click.
3. Aim at the one on the other side. It must line up with the grid of the first one.
4. Click to build. Right-click picks a different first foundation.

The bridge foundations are stretched or shortened to fill the gap exactly, down to a third of their length, and ease
from the angle of one end to the angle of the other.

When the far end is straight ahead, the bridge runs straight. When it is off to one side, the bridge bends sideways
and goes into the far foundation through the side that faces the first one:

- If that is the far foundation's back, the bridge shifts over in an S.
- If it is one of its sides, the bridge turns the corner into it.

To bend sideways, both ends must be flat and at the same height. A short gap can only shift a little: a gap of
three foundations shifts less than half a foundation, while six can shift two. The hologram turns red when the bend
is too sharp.

## Multiplayer and saves

Every player needs the mod, including the host. The client sends the slope it planned, and the host checks it and
plans it again before building.

The mod stores nothing in the save. Bridge foundations keep their stretch in their normal transform.

## Building from source

You need the Satisfactory modding toolchain from the **Getting Started** guide at <https://docs.ficsit.app>:
Visual Studio 2022 with MSVC v14.38, Unreal Engine 5.6.1-CSS, Wwise and the SML 3.12.1 starter project.

1. Put this folder in the starter project as `Mods\SmoothSlopeBuilder` (a copy or a junction).
2. Right-click `FactoryGame.uproject` and choose **Generate Visual Studio project files**.
3. Close the game and package the mod. Change the four paths to yours:
