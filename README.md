# Sloped Curve Builder

A Satisfactory mod that adds one build mode, **Slope Curve**, to square foundations, half foundations, pillars and
walls such as the Frame Window. It builds five shapes:

- **Slope** climbs or drops between two heights in a smooth curve instead of a hard ramp.
- **J Curve** bends from flat into a vertical wall, up or down.
- **C Curve** goes up and curves back over the top, like a C. Flipped, it becomes an arch.
- **Turn** bends a level block 90°.
- **Bridge** fills the gap between two foundations, ramps, slopes or walls, and can bend sideways. Set to Vertical, it
  builds an arch between two points.

## Install

1. Install SML 3.12.1 or newer. Satisfactory Mod Manager (<https://smm.ficsit.app>) installs it with any mod, or
   download it from <https://ficsit.app/mod/SML>.
2. Download [SlopedCurveBuilder.zip](https://github.com/Abi822/Satisfactory-Sloped-Curve-Builder/releases/latest/download/SlopedCurveBuilder.zip)
   from the latest release.
3. Unzip it into `<game folder>\FactoryGame\Mods`. You should end up with
   `FactoryGame\Mods\SlopedCurveBuilder\SlopedCurveBuilder.uplugin`.
4. Start the game.

To remove the mod, delete the `SlopedCurveBuilder` folder.

## Using it

Pick a square foundation, half foundation, pillar or wall in the build menu and switch build mode (**R** by default) to
**Slope Curve**. A panel on the left shows the current settings and their keys. Parts of the preview hidden behind
walls show as a faint outline.

| Key | What it does |
| --- | --- |
| **Left Alt** | Switch shape: Slope, J Curve, C Curve, Turn, Bridge |
| **Delete** | Placement of a J Curve, C Curve or Bridge, Vertical or Horizontal |
| **End** | Turn a wall or window of a J Curve, C Curve or Bridge on its side, or back upright |
| **Backspace** | Flip a Vertical C Curve between the normal C and an arch |
| **Page Up** / **Page Down** | Width, 1 to 32 lanes (Slope, J Curve, C Curve, Turn and Bridge); rows of a Horizontal curve |
| **Caps Lock** + mouse wheel | Bend size of the J and C Curve, 1 to 16 pieces, shown in metres. On the Bridge it lifts or drops the middle |
| Mouse wheel | Move the end by 1 m (Slope, J Curve and C Curve), or raise and lower an arch by one foundation |
| Hold **Left Ctrl** | Put the end of a Slope at the height you aim at |

These are the default keys. Switching shape keeps the start foundation you placed.

Every shape uses the hologram lock the same way. Lock it (**H**) before the first click and nudge it like in vanilla to
move the start, and the click keeps the nudge. After the first click, aim at the end, lock again and nudge to move only
the end. The shape follows the nudge while the start stays put. While locked, the keys above do their normal jobs
instead, except the mouse wheel, which still moves the end.

## Slope

1. Press **Left Alt** until the panel shows **Shape: Slope**.
2. Place the start foundation. Snapping, locking and nudging work as usual.
3. Click. The slope leaves through the side that faces your aim.
4. Aim to set the length.
   - **Mouse wheel** raises or lowers the end by 1 m.
   - **Hold Ctrl** to put the end at the height you aim at.
   - **Aim at the top of a ramp** to end on that ramp.
5. Click to build. Right-click goes back to step 2.

The ends sit flat on the grid and the foundations between them tilt gradually, with no gaps.

Limits: up to 128 foundations long and 200 m up or down. A slope that changes height needs at least 4 foundations.
The steepest tilt is 40°, which you can change in the settings. If the slope does not fit, the hologram turns red and says why.

## J Curve

1. Press **Left Alt** until the panel shows **Shape: J Curve**.
2. Place the start foundation and click. The curve leaves through the side that faces your aim.
3. Aim at the height where the curve should end. Aim below the start to bend down.
   - How far away you aim sets where the wall stands.
   - **Mouse wheel** raises or lowers the height by 1 m.
   - **Caps Lock + mouse wheel** sets the bend size. It starts at the tightest bend, one piece. A bigger bend is gentler.
4. Click to build. Right-click goes back to step 2.

If you aim lower than the bend needs, the curve takes the smallest height that fits the bend, so you can aim at the
floor and scroll up from there. Limits: a bend of up to 16 foundations, a wall up to 128 foundations away,
and 200 m up or down.

With a wall or window, aim near an edge of a foundation, ramp or wall to start there. Before the first click the
hologram stands on that edge exactly where vanilla snaps it, like the Bridge, so you can lock and nudge it. The first
piece then lies flat off that edge, or stands on it for an arch or a horizontal curve, and the curve always leaves away
from it. This works for the C Curve too.

## C Curve

A C Curve goes up, curves over and comes back above where it started, like the letter C. Aim below the start to build
it downward instead.

1. Press **Left Alt** until the panel shows **Shape: C Curve**.
2. Place the start foundation and click.
3. Aim at the height of the top of the C. Everything else works as for a J Curve.
4. Click to build. Right-click goes back to step 2.

The C needs at least twice the bend size in height. Aiming lower, even at the floor, gives that smallest height.

## C Curve arch

Press **Backspace** while the C Curve is Vertical to flip it into an arch. Press it again for the normal C.

1. Place the start foundation and click. It stands up as the first leg.
2. Aim where the far leg should land.
3. Aim higher or lower to set the height. **Mouse wheel** changes it by one foundation.
4. Click to build. Right-click goes back to step 1.

The span is at least twice the bend size. Aiming closer gives that smallest span. Width builds arches side by side.

## Horizontal J and C Curves

Press **Delete** to switch between **Vertical** and **Horizontal**. Horizontal lays the curve on its side as a curved
wall.

- After the first click the start foundation stands on its edge. A wall or window stays upright, standing on the
  edge exactly where vanilla snaps it.
- The wall bends toward the side you aim at. A J turns 90° and a C makes a U-turn.
- Aim ahead to set where the bend ends and to the side to set how far the wall reaches. **Mouse wheel** moves it 1 m.
- **Page Up** / **Page Down** stack the wall 1 to 32 rows tall.

The sideways reach is at least the bend size, or twice it for a C. Aiming closer gives that smallest reach.

## Walls and windows on their side

Placement only decides which way the curve or bridge runs. A wall or window keeps standing upright the way vanilla
places it, in both Vertical and Horizontal. Press **End** to roll it a quarter turn onto its side, and press it again
to stand it back up. The panel shows **Piece: Upright** or
**Piece: On its side**. Each shape remembers its own choice, and you can change it after the first click.

## Turn

1. Press **Left Alt** until the panel shows **Shape: Turn**.
2. Place the start foundation and click.
3. Aim where the end should go, ahead and to the left or right.
4. Click to build. Right-click goes back to step 2.

The turn stays level. The bend uses the shorter of the two distances and the rest is straight. The tops can flicker
where the bend overlaps on the inside. Wider turns need more room. Limits: up to 64 foundations ahead and 64 across.

## Bridge

1. Press **Left Alt** until the panel shows **Shape: Bridge**.
2. Aim at the top of the foundation, ramp or slope on one side of the gap and click.
3. Aim at the one on the other side. It must line up with the grid of the first one.
4. Click to build. Right-click picks a different first foundation.

The pieces stretch or shrink to fill the gap exactly, and the bridge can climb or drop steeply, up to straight up or
down in the middle. **Page Up** / **Page Down** add lanes side by side. **Caps Lock** + mouse wheel lifts the middle of the
bridge 1 m at a time, or drops it below the auto shape, up to the length of the bridge. The whole bridge bows smoothly
through the new middle. It also works while the hologram is locked with **H**.

When you build with a wall or window, or aim at one, the bridge leaves from the edge you click. A wall or window stands
up on that edge like in vanilla. If the other end is higher the bridge goes straight up from there and bends over to it,
if it is lower it hangs straight down, and if it is level or too close for that it leaves flat. Lifting the middle above
the start makes it go up instead of down. On a standing wall the edge is its top, on the side you aim at. On a wall lying
flat it is one of the long edges, the same edges vanilla snaps to.

To move the start, lock the hologram (**H**) before the first click and nudge it like in vanilla. The end gets the
same nudge sideways and up or down, so the bridge stays lined up.

If the far end is off to one side, the bridge bends sideways, either in an S or around a corner. Both ends must then be
flat and at the same height, and short gaps can only shift a little.

### Arch

Press **Delete** to switch the Bridge from **Horizontal** to **Vertical**. Vertical builds an arch. The first piece stands
up on the edge you click, and the arch curves over and comes straight down onto the foundation, ramp, slope or wall you
aim at next. The end can be in front of or behind the first piece, and both ends can be on the same floor. The end lands
on the edge that faces the start, in line with the first piece. **Caps Lock** + mouse wheel makes the arch taller or
flatter, and **Page Up** / **Page Down** add arches side by side. Lock the end with **H** to nudge it forward, back, up
or down.

## Multiplayer and saves

Every player needs the mod, including the host.

The mod stores nothing in the save.

## Building from source

This is a C++ mod for SML 3.12.1. It builds inside the SML starter project with the Coffee Stain build of Unreal
Engine. The full guide is **Getting Started** at <https://docs.ficsit.app>. The steps below are the short version
with the exact versions this mod is built with.

### What you need

| Tool | Version |
| --- | --- |
| Satisfactory | Steam or Epic, started at least once |
| Visual Studio | 2022 (17.14), not 2026 |
| MSVC build tools | v143 v14.38-17.8 |
| Unreal Engine | 5.6.1-CSS from <https://github.com/satisfactorymodding/UnrealEngine/releases/latest> |
| Wwise | 2025.1.6.9117 |
| SML starter project | tag `v3.12.1` of <https://github.com/satisfactorymodding/SatisfactoryModLoader> |
| Git | any recent version |

**Visual Studio.** Install these workloads:

- .NET desktop development
- Desktop development with C++
- Game development with C++

Then add these individual components:

- MSVC v143 - VS 2022 C++ x64/x86 build tools (v14.38-17.8)
- .NET 8.0 Runtime
- .NET Framework 4.8.1 SDK

The engine needs this exact MSVC version, even though Visual Studio marks it out of support.

**Unreal Engine 5.6.1-CSS.** A normal Unreal Engine install doesn't work. The download is private, so first link your
GitHub account to an Epic Games account and accept the invite to the EpicGames organisation. Then link it at
<https://linker.ficsit.app/link>.

From the latest release, download the three `UnrealEngine-CSS-Editor-Win64-*.bin` files and the `.exe` into one
folder, then run the `.exe`. It installs to `C:\Program Files\Unreal Engine - CSS` by default.

**Wwise.** Install the Audiokinetic Launcher. Through it, install Wwise 2025.1.6.9117 with the Authoring and SDK (C++)
packages and the Windows (Visual Studio 2022) platform. Don't update it later, because the project only works with
this version.

### Set up the starter project

1. Clone SML and check out the 3.12.1 release:

   ```powershell
   git clone https://github.com/satisfactorymodding/SatisfactoryModLoader.git
   cd SatisfactoryModLoader
   git checkout v3.12.1
   ```

2. In the Wwise Launcher, open the **Unreal Engine** tab, choose **Open other** and pick `FactoryGame.uproject`.
   Click **Integrate Wwise in Project**, choose version 2025.1.6.9117 and a new Wwise project, and click
   **Integrate**.
3. Open the new `.wproj` in Wwise. On the **SoundBanks** tab, right-click the top folder and choose
   **Generate Soundbank(s) for all platforms**.

### Add this mod

Clone this repository into the starter project's `Mods` folder. The folder must be named `SlopedCurveBuilder`, the
same as the `.uplugin` file:

```powershell
cd SatisfactoryModLoader\Mods
git clone https://github.com/Abi822/Satisfactory-Sloped-Curve-Builder.git SlopedCurveBuilder
```

If you keep the repository somewhere else, link it in instead:

```powershell
cmd /c mklink /J "SatisfactoryModLoader\Mods\SlopedCurveBuilder" "path\to\Satisfactory-Sloped-Curve-Builder"
```

### Build

1. Right-click `FactoryGame.uproject` and choose **Generate Visual Studio project files**. On Windows 11 it is under
   **Show more options**.
2. Open `FactoryGame.sln`. Set the configuration to **Development Editor** and the platform to **Win64**.
3. In Solution Explorer, right-click **Games > FactoryGame** and choose **Build**. Don't use Build Solution. The first
   build compiles the whole game module and takes a while. Later builds only recompile what changed.
4. Open `FactoryGame.uproject` to start the editor. If it asks which engine to use, pick 5.6.1-CSS.

All of the mod's code is in `Source/SlopedCurveBuilder/Private`. It has no Blueprints or assets that need the editor.

### Package and test

Close the game first, because Alpakit can't replace a mod the game has loaded.

**To test.** In the editor, open **File > Alpakit Dev**. Under **Windows**, tick **Enabled** and **Copy to Game Path**,
and pick your game folder, for example `C:\Program Files (x86)\Steam\steamapps\common\Satisfactory`. Then click
**Alpakit!** next to **SlopedCurveBuilder**. It builds the mod, copies it to `FactoryGame\Mods\SlopedCurveBuilder`,
and can start the game for you.

**To release.** Open **File > Alpakit Release** and tick the **Windows** target. Tick **Windows Server** and
**Linux Server** too if the mod should run on dedicated servers. Linux needs Epic's clang cross-compile toolchain.
Click **Alpakit!** next to **SlopedCurveBuilder**. The zip lands in
`SatisfactoryModLoader\Saved\ArchivedPlugins\SlopedCurveBuilder\SlopedCurveBuilder.zip`, ready to upload to a
GitHub release or to <https://ficsit.app>.

**If something goes wrong.** **File > Alpakit Log** shows the full output. Most build errors come from the wrong MSVC
version, or from a project that hasn't been regenerated after files were added or removed. Run step 1 of
**Build** again.
