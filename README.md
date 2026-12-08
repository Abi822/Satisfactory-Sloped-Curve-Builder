# Smooth Slope Builder

A Satisfactory mod that adds two build modes to square foundations:

- **Smooth Slope** climbs or drops between two heights in a smooth curve instead of a hard ramp.
- **Smooth Bridge** fills the gap between two foundations, ramps or slopes that line up.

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

## Smooth Bridge

1. Pick a square foundation and switch to **Smooth Bridge**.
2. Aim at the top of the foundation, ramp or slope on one side of the gap and click.
3. Aim at the one on the other side. It must be straight ahead along a side of the first one.
4. Click to build. Right-click picks a different first foundation.

The bridge foundations are stretched or shortened to fill the gap exactly, down to a third of their length, and ease
from the angle of one end to the angle of the other.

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

   ```bat
   set UE=C:\Program Files\Unreal Engine - CSS
   set PROJECT=D:\SF\SatisfactoryModLoader\FactoryGame.uproject
   set GAME=D:\SteamLibrary\steamapps\common\Satisfactory
   set PACKAGE=D:\SF\Satisfactory Smooth Slope Builder\Package Build
   "%UE%\Engine\Build\BatchFiles\RunUAT.bat" -ScriptsForProject="%PROJECT%" PackagePlugin -project="%PROJECT%" -clientconfig=Shipping -serverconfig=Shipping -utf8output -DLCName=SmoothSlopeBuilder -build -platform=Win64 -nocompileeditor -installed -Target=FactoryGameSteam -Target=FactoryGameEGS -CopyToGameDirectory_Windows="%GAME%"
   robocopy "%GAME%\FactoryGame\Mods\SmoothSlopeBuilder" "%PACKAGE%\SmoothSlopeBuilder" /MIR
   "%SystemRoot%\System32\tar.exe" -a -c -f "%PACKAGE%\SmoothSlopeBuilder.zip" -C "%PACKAGE%" SmoothSlopeBuilder
   ```

   The packaged mod goes to `<game folder>\FactoryGame\Mods\SmoothSlopeBuilder`, and a copy goes to
   `D:\SF\Satisfactory Smooth Slope Builder\Package Build`: the `SmoothSlopeBuilder` folder and
   `SmoothSlopeBuilder.zip`. The zip works on Steam and Epic.

## Releasing on GitHub

1. Package as above. For a later version, first raise `VersionName` and `SemVersion` in `SmoothSlopeBuilder.uplugin`.
2. On the GitHub page, open **Releases** and choose **Draft a new release**.
3. Create a tag such as `v1.0.0`, attach `Package Build\SmoothSlopeBuilder.zip` and choose **Publish release**.

Keep the file name `SmoothSlopeBuilder.zip`. The download link under Install always points at the latest release's
copy of it.
