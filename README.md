# SWAT3Modern

A drop-in mod that brings **SWAT 3: Tactical Game of the Year Edition** (GOG, 2.1) up to modern standards. It is a single `dsound.dll` that applies its changes in memory while the game runs. No game file is patched.

![Officer camera with the scaled HUD](review/officer-camera.png)

> **Built on top of [SWAT 3: Last Resort](https://www.swat3lastresort.org/index.php/download)** by Slippery Jim. This mod was developed on Last Resort 0.8.6's `swat.exe` and is meant to run alongside it. Get the current version from the [official site](https://www.swat3lastresort.org/index.php/download) or [ModDB](https://www.moddb.com/games/swat-3/addons/last-resort-setup-v087). No Last Resort files are included here, and the original GOG `swat.exe` works too.

## Features

- **Borderless fullscreen** at your desktop resolution. Menus keep their 4:3 shape.
- **Alt-tab** leaves the game on screen instead of minimising it.
- **HUD scaling** in whole steps, so nothing is stretched. Covers the command menu, icons, pause menu, officer cameras and optiwand view.
- **Crosshair size** as a separate setting.
- **Toggle lean:** press the same lean key again to straighten up.
- **Toggle crouch** on the crouch command.
- **Tab closes the command menu** from its top list. In a submenu it still goes back first.
- **Equipment wheel:** hold the weapon status key, move the mouse, release to select. It uses the game's own icons.
- **Wider flashlight** that spreads with distance instead of staying a small fixed spot.
- **Smooth character movement:** officers, suspects and civilians no longer shake at high frame rates.

## Requirements

- Your own copy of SWAT 3. The game is **not** included.
- Recommended: [Last Resort](https://www.swat3lastresort.org/index.php/download), which adds redrawn menus, larger textures and a longer view distance.
- dgVoodoo 2, which the GOG version already ships with (`DDraw.dll` and `D3DImm.dll`).

## Install

1. Back up `dgVoodoo.conf` in your SWAT 3 folder.
2. Copy everything from [`install`](install) into the folder that contains `swat.exe`.
3. Start the game as usual.

If you have customised `dgVoodoo.conf`, keep yours and change only these two lines:

```ini
ScalingMode          = stretched_ar
FullscreenAttributes = fake
```

## Uninstall

Delete `dsound.dll`, `swat3modern.ini` and `swat3modern.log`, then restore your `dgVoodoo.conf` backup.

## Settings

Edit `swat3modern.ini`, then restart the game.

| Setting | Default | Meaning |
|---|---|---|
| `HudScale` | 0 | 0 = automatic, 1 = original size, 2 = double, and so on |
| `CrosshairScale` | 100 | Crosshair size in percent, 25 to 400, on top of `HudScale` |
| `ScalePauseMenu` | 1 | Enlarge the in-mission pause menu to match the HUD |
| `ToggleLean` | 1 | Lean key toggles |
| `ToggleCrouch` | 1 | Crouch key toggles |
| `TabClosesMenu` | 1 | Tab closes the command menu; `M` or a number key reopens it |
| `RadialEquipment` | 1 | Equipment wheel instead of the grid |
| `Flashlight` | 1 | 0 = original flashlight |
| `FlashlightHalfAngle` | 17 | Beam half-angle in degrees; larger is wider |
| `FlashlightSmoothMs` | 70 | Easing time when the beam jumps to a farther surface |
| `SmoothMovement` | 1 | Smooth out character movement |
| `SmoothMovementMs` | 70 | Amount of smoothing; higher is smoother but trails slightly more |
| `NativeResolution` | 1 | Run missions at the desktop resolution |
| `StayOnFocusLoss` | 1 | Stay on screen when alt-tabbing |

## Compatibility

Tested at 2560x1440 on Windows 11 with the original GOG `swat.exe` and with the Last Resort 0.8.6 version of it (800x600 menus).

Not tested yet: other screen resolutions, multiplayer, a full mission playthrough, Last Resort 0.8.7, and Last Resort's 1366x768 and 1920x1080 executables.

The mod checks the game's code before each hook and skips any that do not match. If something does not work, look in `swat3modern.log`.

## Building

You need [Zig](https://ziglang.org/), used as the C compiler (built with 0.17.1), and a POSIX shell such as Git Bash:

```sh
sh source/build.sh
```

This writes `source/dsound.dll`. Set `ZIG` if `zig` is not on your PATH, for example `ZIG="python -m ziglang"`.

## Credits

SWAT 3 was made by Sierra. [Last Resort](https://www.swat3lastresort.org/) is by Slippery Jim and its contributors. This is an unofficial fan project, not affiliated with or endorsed by the game's rights holders, dgVoodoo or Last Resort.
