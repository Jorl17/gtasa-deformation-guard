# Deformation Guard

Keeps cars believable when they are dented by [Proper Vehicle Damage](https://www.patreon.com/jessica_natalia). Without it, a side of a car can suddenly be pressed in so far that it goes past the driver, for example after a door was open. This add-on removes such false dents and limits how small a car can get.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [Proper Vehicle Damage](https://www.patreon.com/jessica_natalia) 0.4 by Jéssica Natália.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.DeformationGuard.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Deformation Guard`, and copy `AppRecipes.DeformationGuard.asi` and `AppRecipes.DeformationGuard.ini` into it.
4. Start the game. Then open `AppRecipes.DeformationGuard.log`, which is in the same folder. The lines `size limits on` and `saved shape correction on` mean that the add-on works.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## Settings

The settings are in `AppRecipes.DeformationGuard.ini`:

- `Enabled`: 0 turns the add-on off.
- `MinWidth`, `MinLength` and `MinHeight`: the smallest size that a dented car can have, in percent of the undamaged car. They can be from 30 to 100.
- `EnableLog`: 1 writes a line to the log when the dents of a car grow. 0 writes no log.

With [Settings Menu](https://github.com/Jorl17/gtasa-settings-menu) you can change the three sizes while you play.

## How it works

**False dents.** [Proper Vehicle Damage](https://www.patreon.com/jessica_natalia) uses a frame of points to dent a car, but it has such a frame for only a few cars at a time. When a car leaves that list, the positions of its points are saved, and they are put back when the frame is built again, for example just before a hit. The undamaged points are measured from the car as it is at that moment, including open doors. If a door was shut at the first moment and open at the second, the difference looks like a dent of up to 1.2 m. We remember the undamaged points each time a car is saved and put back only the dents.

**Limits.** Before each update of the car body, we move every point back that is beyond the limits in the settings file or inside the space of the people in the car. Points whose position is not a number go back to their undamaged position.

We change [Proper Vehicle Damage](https://www.patreon.com/jessica_natalia) only in memory. When it is another version than 0.4, we do nothing.

In the log, there is a line with `kept only the dents of a saved shape` each time we corrected a saved car, and a line with `LIMITED` each time a limit was reached.

`guard.cpp` contains the calculations, and `plugin.cpp` the hooks and the log.

### Offsets in Proper Vehicle Damage.asi 0.4

The offsets count from the start of the loaded file:

| Address | Name in the source | What it is |
|---|---|---|
| `0x1B630` | `kRestoreShape` | puts the saved points back |
| `0x1DE60` | `kSaveShape` | saves the points of a car |
| `0x68770` | `kUpdateMesh` | updates the body of a car from its points |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

There is no test for this add-on.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
