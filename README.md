# Christmas

Switches the Christmas decorations of [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) off and on.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [Open San Andreas (OSA)](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) 1.0.8.2, the build of 22 December 2026.

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file and the `.ini` file into a new folder in `modloader`, for example `modloader/Christmas/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the files again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.Christmas.asi 1.0.0: hides the Christmas decorations of Open San Andreas in GTA San Andreas 1.0 US.

The decorations are ordinary buildings of the game, placed by the map files of Open San Andreas. When they are off, we clear
the flags for "visible" and "has collision" of each one, and we set the flags back when they are turned on again.
Open San Andreas also moves furniture out of the way of the tree in the Mulholland villa, and turns a toy train there with
a sound. We put the furniture back and stop the train, but only in the build of Open San Andreas that we know.

The setting is Enabled in AppRecipes.Christmas.ini. Call AppRecipes_ReadSettings after changing it while the game runs.

## Addresses

What we read, call or change in `gta_sa.exe` 1.0 US, with the names from the source:

| Address | Name | |
|---|---|---|
| `0x4C5940` | `GET_MODEL_INFO` | CBaseModelInfo *__cdecl CModelInfo::GetModelInfo(const char *name, int *id) |
| `0x53E981` | `GAME_PROCESS_CALL` | in Idle: call CGame::Process |

## Settings

`AppRecipes.Christmas.ini` has the settings, each with an explanation.

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_christmas.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
