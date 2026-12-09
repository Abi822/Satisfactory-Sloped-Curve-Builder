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

Lock (**H**) and nudge before the first click to move the start. After it, lock and nudge to move the end. While
locked, the keys above do their normal jobs, except the mouse wheel.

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
   - **Caps Lock + mouse wheel** sets the bend size. It starts at one piece. A bigger bend is gentler.
4. Click to build. Right-click goes back to step 2.

Aiming too low gives the smallest height the bend fits. Limits: a bend of up to 16 foundations, a wall up to 128 foundations away,
and 200 m up or down.

With a wall or window, aim near an edge of a foundation, ramp or wall to start there, where vanilla snaps it. The
curve leaves away from that edge. This works for the C Curve too.

## C Curve

A C Curve goes up, curves over and comes back above where it started, like the letter C. Aim below the start to build
it downward instead.

1. Press **Left Alt** until the panel shows **Shape: C Curve**.
2. Place the start foundation and click.
3. Aim at the height of the top of the C. Everything else works as for a J Curve.
4. Click to build. Right-click goes back to step 2.

The C needs at least twice the bend size in height. Aiming lower gives that height.

## C Curve arch

Press **Backspace** while the C Curve is Vertical to flip it into an arch. Press it again for the normal C.

1. Place the start foundation and click. It stands up as the first leg.
2. Aim where the far leg should land.
3. Aim higher or lower to set the height. **Mouse wheel** changes it by one foundation.
4. Click to build. Right-click goes back to step 1.

The span is at least twice the bend size. Width builds arches side by side.

## Horizontal J and C Curves

Press **Delete** to switch between **Vertical** and **Horizontal**. Horizontal lays the curve on its side as a curved
wall.

- After the first click the start foundation stands on its edge. A wall or window stays upright, standing on the
  edge exactly where vanilla snaps it.
- The wall bends toward the side you aim at. A J turns 90° and a C makes a U-turn.
- Aim ahead to set where the bend ends and to the side to set how far the wall reaches. **Mouse wheel** moves it 1 m.
- **Page Up** / **Page Down** stack the wall 1 to 32 rows tall.

The sideways reach is at least the bend size, or twice it for a C.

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

The mod is plain C++ on top of SML 3.12.1, built inside the SatisfactoryModLoader project with Coffee Stain's
version of Unreal Engine. If you've made a Satisfactory mod before you already have all of this. If not, the
**Getting Started** guide on <https://docs.ficsit.app> goes through it in more detail than here.

### Tools

| Tool | Version |
| --- | --- |
| Satisfactory | Steam or Epic, started at least once |
| Visual Studio | 2022 (17.14), not 2026 |
| MSVC build tools | v143 v14.38-17.8 |
| Unreal Engine | 5.6.1-CSS from <https://github.com/satisfactorymodding/UnrealEngine/releases/latest> |
| Wwise | 2025.1.6.9117 |
| SatisfactoryModLoader | tag `v3.12.1` of <https://github.com/satisfactorymodding/SatisfactoryModLoader> |
| Git | any recent version |

In the Visual Studio installer, tick the **.NET desktop development**, **Desktop development with C++** and **Game
development with C++** workloads. Under individual components, also add **MSVC v143 - VS 2022 C++ x64/x86 build tools
(v14.38-17.8)**, **.NET 8.0 Runtime** and **.NET Framework 4.8.1 SDK**. Visual Studio says that MSVC version is out of
support, but the engine needs that one.

The regular Unreal Engine from the Epic launcher won't work. You need the 5.6.1-CSS build, and that download is
private. Link your GitHub account to an Epic Games account, accept the invite to the EpicGames organisation on GitHub,
then link it at <https://linker.ficsit.app/link>. After that, grab the three `UnrealEngine-CSS-Editor-Win64-*.bin`
files and the `.exe` from the latest release, put them in one folder and run the `.exe`. It goes to
`C:\Program Files\Unreal Engine - CSS` unless you change it.

Install Wwise through the Audiokinetic Launcher. Pick 2025.1.6.9117 with the Authoring and SDK (C++) packages and the
Windows (Visual Studio 2022) platform. Don't let the launcher update it later, since the project only works with that
version.

### SatisfactoryModLoader

Clone SML and switch to the 3.12.1 tag.

```powershell
git clone https://github.com/satisfactorymodding/SatisfactoryModLoader.git
cd SatisfactoryModLoader
git checkout v3.12.1
```

Then hook Wwise up to it. In the Wwise Launcher, go to the **Unreal Engine** tab, click **Open other** and pick
`FactoryGame.uproject`. Click **Integrate Wwise in Project**, choose 2025.1.6.9117 and a new Wwise project, and hit
**Integrate**. Open the `.wproj` it made, go to the **SoundBanks** tab, right-click the top folder and choose
**Generate Soundbank(s) for all platforms**.

### Adding this mod

Clone this repo into SatisfactoryModLoader's `Mods` folder. The folder has to be called `SlopedCurveBuilder` to match
the `.uplugin`.

```powershell
cd SatisfactoryModLoader\Mods
git clone https://github.com/Abi822/Satisfactory-Sloped-Curve-Builder.git SlopedCurveBuilder
```

If your copy of the repo lives somewhere else, link it in with a junction instead.

```powershell
cmd /c mklink /J "SatisfactoryModLoader\Mods\SlopedCurveBuilder" "path\to\Satisfactory-Sloped-Curve-Builder"
```

### Building

Right-click `FactoryGame.uproject` and pick **Generate Visual Studio project files**.

Open `FactoryGame.sln`, set it to **Development Editor** and **Win64**, then right-click **Games > FactoryGame** in
Solution Explorer and choose **Build**. Don't use Build Solution. The first build takes a long time because it
compiles the whole game module. After that it only rebuilds what you changed.

Once it's built, open `FactoryGame.uproject` to start the editor. If it asks which engine to use, pick 5.6.1-CSS.

The code is in `Source/SlopedCurveBuilder/Private`. The only asset is the see-through preview material in
`Content/Preview`.

### Packaging

Alpakit packages the mod for the game. You don't install it separately. It's already in the SatisfactoryModLoader
repo as `Mods\Alpakit` and gets built along with FactoryGame, so once the editor is open you'll find **Alpakit Dev**
and **Alpakit Release** in the **File** menu, and as the alpaca buttons on the toolbar.

Close the game before packaging. Alpakit can't overwrite the mod while the game has it loaded.

For testing, open **File > Alpakit Dev**. Under **Windows**, tick **Enabled** and **Copy to Game Path** and point it
at your game folder, something like `C:\Program Files (x86)\Steam\steamapps\common\Satisfactory`. Click **Alpakit!**
next to **SlopedCurveBuilder**. It builds the mod, copies it into `FactoryGame\Mods\SlopedCurveBuilder` and can
launch the game for you.

For a release, open **File > Alpakit Release** and tick **Windows**. If you want it on dedicated servers, tick
**Windows Server** and **Linux Server** too. Linux also needs Epic's clang cross-compile toolchain. Click
**Alpakit!** next to **SlopedCurveBuilder** and the zip shows up in
`SatisfactoryModLoader\Saved\ArchivedPlugins\SlopedCurveBuilder\SlopedCurveBuilder.zip`. That's the file to upload to
GitHub or <https://ficsit.app>.

If a build fails, **File > Alpakit Log** has the full output. If you added or removed source files, regenerate the
Visual Studio project files first.
