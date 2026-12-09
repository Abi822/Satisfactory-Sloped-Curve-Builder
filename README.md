# Smooth Slope Builder

A Satisfactory mod that adds one build mode, **Smooth Slope**, to square foundations, half foundations and pillars. It
builds five shapes:

- **Slope** climbs or drops between two heights in a smooth curve instead of a hard ramp.
- **J Curve** bends a block from flat into a vertical wall, going up or down, with a bend size you choose.
- **C Curve** is two J Curves joined. The block climbs a wall and bends back over the top. Flipped, it stands up as an
  arch.
- **Turn** bends a level block 90°.
- **Bridge** fills the gap between two foundations, ramps or slopes, and bends sideways to reach a foundation off to
  one side.

J and C Curves can also lie on their side as curved walls.

Everything it builds is a normal vanilla foundation or pillar. There is nothing to unlock, and the pieces stay if you
remove the mod.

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

## Using it

Pick a square foundation, half foundation or pillar in the build menu and switch build mode (**R** by default) to
**Smooth Slope**. A panel on the left of the screen shows the current settings and the key for each one. Parts of the
preview hidden behind walls or floors show as a faint outline, so you always see the whole shape.

| Key | What it does |
| --- | --- |
| **Left Alt** | Switch shape: Slope, J Curve, C Curve, Turn, Bridge |
| **Delete** | Placement of a J Curve or C Curve, Vertical or Horizontal |
| **Backspace** | Flip a Vertical C Curve between the normal C and an arch |
| **Page Up** / **Page Down** | Width, 1 to 4 lanes (Slope, J Curve, C Curve and Turn); rows of a Horizontal curve |
| **Caps Lock** + mouse wheel | Bend size of the J and C Curve, 1 to 16 pieces, shown in metres |
| Mouse wheel | Move the end by 1 m (Slope, J Curve and C Curve), or raise and lower an arch by one foundation |
| Hold **Left Ctrl** | Put the end of a Slope at the height you aim at |

These are the default keys. Switching between Slope, J Curve, C Curve and Turn keeps the start foundation you placed.

To move a whole Slope, curve or Turn after the first click, lock the hologram (**H**) and nudge it. The shape follows
the start foundation and stops following your aim until you unlock it. While the hologram is locked, Left Alt and Page Up /
Page Down do their usual nudge jobs and Delete and Backspace do nothing, so none of them change the shape, width or
placement.
The mouse wheel still moves the end, and the start foundation keeps its angle even with mods such as Infinite Nudge that
rotate a locked hologram.

<<<<<<< HEAD
## Settings

Open the pause menu, then **Mods**, **Smooth Slope Builder**. Changes apply straight away.

- **Keys** changes any of the six keys in the table above. Type the Unreal name of the key, like `LeftAlt`, `PageUp`,
  `Delete`, `BackSpace`, `CapsLock`, `F` or `One`. A name the game does not know falls back to the default.
- **Building** sets the steepest tilt of a Slope, from 10° to 60°. It is 40° by default. It also turns pairing of
  half foundations on or off.
- **Preview** turns the outline behind walls on or off and sets how strong it is.
- **Key panel** hides the panel or changes its size and how far down the screen it sits.

## Half foundations and pillars

Half foundations are laid in pairs. Every second one is turned around so each pair faces each other and looks like
one full foundation.

Half foundations and pillars build Slope, J Curve, C Curve and Bridge. Left Alt skips Turn while one is picked. In the
steps below, "foundation" means whichever piece you picked.

- **Half foundations** run with their 4 m side along the road, so the road is 8 m wide and each step is 4 m long. Width
  adds 8 m lanes. The road leaves through the front or back of the start half foundation, never its sides.
- **Pillars** lie on their side along the road. Place the start pillar standing up as usual. After the first click it
  lies down on the same spot, resting on what it stood on and pointing the way the road leaves. Width adds pillars side
  by side. A J Curve of pillars runs along the floor, bends, and carries on as a normal stack of upright pillars.
=======
A Slope of pillars cannot end on a ramp.
>>>>>>> d17118a142b3a9fa6a72b7f8d875081c9467b111

## Slope

1. Press **Left Alt** until the panel shows **Shape: Slope**.
2. Place the start foundation. Snapping, locking and nudging work as usual. Wider slopes show the extra lanes beside it.
3. Click. The slope leaves through the side of the start foundation that faces your aim.
4. Aim to set the length, in whole foundations.
   - **Mouse wheel** raises or lowers the end by 1 m.
   - **Hold Ctrl** to put the end at the height you aim at. The height stays when you let go.
   - **Aim at the top of a ramp** in line with the slope to end on that ramp instead of a flat foundation.
5. Click to build. Right-click goes back to step 2.

The start and end foundations sit flat on the grid. The foundations between them tilt a little more each step, hold
the steepest angle, then ease back. Every joint is closed, with no gaps above or below.

Limits: up to 128 foundations long and 200 m up or down. A slope that changes height needs at least 4 foundations.
The steepest tilt is 40°, which you can change in the settings. If the slope does not fit, the hologram turns red and says why.

## J Curve

1. Press **Left Alt** until the panel shows **Shape: J Curve**.
2. Place the start foundation and click. The curve leaves through the side that faces your aim.
3. Aim at the wall or pillar, at the height where the curve should end. The block runs flat, bends, and carries on as a
   vertical wall to that height. Aim below the start to bend down instead of up.
   - How far away you aim sets where the wall stands, in whole foundations. Its outside face lines up with the grid.
   - How high you aim sets the height, to the nearest metre. **Mouse wheel** raises or lowers it by 1 m.
   - **Caps Lock + mouse wheel** sets the bend size: how many foundations the bend takes to go from flat to vertical,
     both outward and upward. The panel shows it in metres. A bigger bend is gentler.
4. Click to build. Right-click goes back to step 2.

The foundations in the bend turn a little more each step until they stand on their side. They are stretched so the
outside of the curve is closed all the way round, and they overlap on the inside. The vertical part is split into equal
foundations so it ends exactly at the height.

The height must be at least the bend size. If it is not, the hologram turns red and says there is not enough height
for this bend. Limits: a bend of up to 16 foundations, a wall up to 128 foundations away, and 200 m up or down.

## C Curve

A C Curve is two J Curves joined. The block runs flat, bends up into a wall, then bends back over the top and runs back
upside down, ending right above the start foundation. Aim below the start to build it the other way up: the block bends
down, under, and back below the start.

1. Press **Left Alt** until the panel shows **Shape: C Curve**.
2. Place the start foundation and click. The curve leaves through the side that faces your aim.
3. Aim at the wall, at the height of the top of the C. Distance, height, mouse wheel and bend size work as for a
   J Curve.
4. Click to build. Right-click goes back to step 2.

The top is as long as the bottom. The C bends twice, so the height must be at least twice the bend size.

## C Curve arch

Press **Backspace** while the C Curve is Vertical to flip it into an arch that opens downward. The panel shows
**Facing: Down**. Press it again for the normal C.

1. Place the start foundation and click. It stands up on its end where it lay, as the foot of the first leg.
2. Aim at the spot where the far leg should land. The arch rises from the start, bends over the top and comes straight
   back down to the same ground level. The outside of the far leg lands where you aim, to the nearest metre.
3. How high you aim sets the height in whole foundations. **Mouse wheel** raises or lowers it by one foundation.
   **Caps Lock + mouse wheel** sets the bend size, as for a J Curve.
4. Click to build. Right-click goes back to step 1.

The span must be at least twice the bend size. If it is not, the hologram turns red and says there is not enough
room. Width builds arches side by side.

## Horizontal J and C Curves

Press **Delete** to switch the J and C Curve between **Vertical** and **Horizontal**. Horizontal lays the same shape on its
side as a curved wall:

- After the first click the start foundation stands on its edge, resting on what it lay on. The wall leaves through the
  side of the start foundation that faced away from you when you clicked.
- The wall runs ahead and bends toward the side you aim at. A J turns 90° and carries on sideways; a C makes a U-turn
  and comes back beside itself.
- How far ahead you aim sets where the bend ends. How far to the side you aim sets how far the wall reaches, to the
  nearest metre. **Mouse wheel** moves it out or in by 1 m.
- **Page Up** / **Page Down** stack the wall 1 to 4 rows tall.
- The top face of each foundation faces the inside of the curve.

The sideways reach must be at least the bend size, or twice it for a C. If it is not, the hologram turns red and says
there is not enough room.

## Turn

1. Press **Left Alt** until the panel shows **Shape: Turn**.
2. Place the start foundation, the same way as for a Slope.
3. Click. The turn leaves through the side of the start foundation that faces your aim.
4. Aim where the end foundation should go, ahead and off to the left or right. The block bends toward that side, and
   the end foundation sits a quarter turn round on the grid.
5. Click to build. Right-click goes back to step 2.

The bend is as big as the shorter of the two distances, ahead or across. The rest is straight foundations before or
after it. The joints turn a little more each step through the middle of the bend, then ease back.

The turn stays level. The foundations in the bend are stretched so the outside edge is closed all the way round. They
overlap on the inside, and the tops can flicker where they overlap. Wider turns need more room: if the turn is too
tight for the width, the hologram turns red and says so. Limits: up to 64 foundations ahead and 64 across.

## Bridge

1. Press **Left Alt** until the panel shows **Shape: Bridge**.
2. Aim at the top of the foundation, ramp or slope on one side of the gap and click.
3. Aim at the one on the other side. It must line up with the grid of the first one.
4. Click to build. Right-click picks a different first foundation.

The bridge is one foundation wide. Its foundations are stretched or shortened to fill the gap exactly, down to a third
of their length, and ease from the angle of one end to the angle of the other.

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
