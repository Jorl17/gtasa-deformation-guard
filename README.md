# Deformation Guard

Cars dented by [Proper Vehicle Damage](https://www.patreon.com/jessica_natalia) keep a sensible shape.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [Proper Vehicle Damage](https://www.patreon.com/jessica_natalia) 0.4 by Jéssica Natália.

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file and the `.ini` file into a new folder in `modloader`, for example `modloader/Deformation Guard/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the files again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## Details

A plugin for GTA San Andreas 1.0 US that works with Proper Vehicle Damage 0.4 by Jéssica Natália. That mod stays unmodified. With any other version of it, the plugin turns itself off.

### What we correct

**Saved shapes.** Proper Vehicle Damage keeps a frame of points for a few cars at a time. When a car leaves that list, its points are saved as fixed positions, and they are put back when the frame is built again, for example just before a hit. The undamaged points are measured from the car as it is at that moment, including open doors. If a door was closed at the save and open at the rebuild, or the other way round, the difference becomes a dent of up to 1.2 m, and the side of the car goes past the driver. We store the undamaged shape at every save and put back only the dents.

**Size limits.** Before each update of the body mesh, we keep every point inside the limits in the `.ini` file and outside the space of the people in the car. Points that are not numbers go back to their undamaged position.

### Files

- `guard.cpp` contains the calculations, without any game code.
- `plugin.cpp` contains the hooks and the log.
- `AppRecipes.DeformationGuard.log` is written next to the plugin. A line with "kept only the dents of a saved shape" means that we corrected a saved shape. A line with "LIMITED" means that a size limit applied.

### Build and install

Run `build.sh` with the `bin` folder of llvm-mingw (i686) in PATH. Put the `.asi` and `.ini` files in their own folder in `modloader`.

## Settings

`AppRecipes.DeformationGuard.ini` has the settings, each with an explanation.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
