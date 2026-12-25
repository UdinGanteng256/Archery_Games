# NOCK field interface

Open [NOCK.figcraft](NOCK.figcraft) in FigCraft. The 1920 by 1080 frames use editable text, vectors and four shared colors. The world plates are captures of the project with its gameplay overlay hidden. The drawn reticles and numbers illustrate states. The live game computes them in [NockHUD.cpp](../../Source/Test1/Core/NockHUD.cpp).

Start the NOCK prototype on frame 01. Press P for pause, choose Settings and click Back. Escape pops the current menu. The outcome frames return to play with R. The settings values on the design board are examples. Change the actual saved values in Unreal.

| Frame | Purpose |
| --- | --- |
| 01 | Projected bow sight and corner telemetry |
| 02 and 03 | Pause, input and accessibility settings |
| 04 and 05 | Contextual takedown and persistent wound |
| 06 and 07 | Sector cleared and signal lost |
| 08 | Magnified shape comparison including the four-tick alternative |

## Icons

[NockIcons.figcraft](NockIcons.figcraft) contains the seven 48-unit vector masters. PNG exports are tinted by Slate in game. To update a glyph, export at 3x with the same frame name and reimport its texture under `/Game/Core/UI`. Texture settings are UserInterface2D, UI group and Never Stream.

```powershell
& 'D:\ARTCRAFT\FigCraft\figcraft-cli.exe' export docs/figcraft/NockIcons.figcraft --scale 3 --out Saved/NockIcons
```

## Controls

WASD moves. Mouse aims. Hold left mouse to draw and release to loose. Right mouse cancels. Hold Q for breath, Shift to sprint, C toggles crouch. E retrieves and F uses the knife. P opens pause in PIE, where the editor can reserve Escape. In standalone use P or Escape. Use arrows and Enter or click rows and the left and right value controls. R restarts.

Run `nock.Weighty 1` or `nock.Recurve 1` in the Unreal console for the alternatives. Set either to 0 to restore the recommended version.

## Reproduce the Gym checks

The development probe runs in a standalone editor game, takes UI screenshots under Saved, then loads Ravine during hit-stop. Use a fresh standalone session for each run.

```powershell
& 'E:\Unreal Engine\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe' "$PWD\Test1.uproject" /Game/Maps/L_Gym_ArcheryTest -game -windowed -ResX=1920 -ResY=1080 -nosound -ExecCmds="r.ScreenPercentage 60,nock.GymCheck"
```

Search the log for `NockCheck`. The test drives the character handlers, advances the governor clock explicitly and queries the bullseye with a straight visibility trace. It also exercises the native menu stack. It does not simulate physical keyboard switches or desktop Alt-Tab. The result screens are forced for layout inspection. Use `-Reduced` to suppress camera shake, motion and flashing for the wound sequence in the probe.
