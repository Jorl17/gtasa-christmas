# Christmas

Switches the Christmas decorations of [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) off, and on again when you want them: the trees, lights, presents and snowmen. As installed, they are off.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) 1.0.8.2, the build of 22 December 2026.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.Christmas.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Christmas`, and copy `AppRecipes.Christmas.asi` and `AppRecipes.Christmas.ini` into it.
4. Start the game and load a save. Then open `AppRecipes.Christmas.log`, which is in the same folder. A line that starts with `1.0.0 on` means that the add-on works.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## Settings

`Enabled` in `AppRecipes.Christmas.ini` shows the decorations when it is 1 and hides them when it is 0. With [Settings Menu](https://github.com/Jorl17/gtasa-settings-menu) you can change it while you play.

## How it works

**The decorations.** They are ordinary buildings on the map, placed by the map files of [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html). To hide them, we clear two flags of each one, "visible" and "has collision". To show them, we set the flags back to what they were. The game creates and removes buildings while you move, so we search the lists again every 120 frames.

**The villa in Mulholland.** [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) also moves furniture there to make room for the tree, and a toy train drives around it with a sound. We put the furniture back and stop the train. For this we change data inside `OSAScripts.asi`, so we do it only in the build that is listed above. With another build, the decorations are still hidden, but the furniture and the train stay as they are.

A plugin that changes our settings while the game runs, such as [Settings Menu](https://github.com/Jorl17/gtasa-settings-menu), can call the exported function `AppRecipes_ReadSettings` afterwards.

### Addresses in gta_sa.exe 1.0 US

We read, call or change these addresses:

| Address | Name in the source | What it is |
|---|---|---|
| `0x4C5940` | `GET_MODEL_INFO` | CBaseModelInfo *__cdecl CModelInfo::GetModelInfo(const char *name, int *id) |
| `0x53E981` | `GAME_PROCESS_CALL` | in Idle: call CGame::Process |
| `0xB74498` | `BUILDING_POOL` | the list of buildings |
| `0xB744A0` | `DUMMY_POOL` | the list of dummies, the things on the map that can become objects |

### Offsets in OSAScripts.asi 1.0.8.2

The offsets count from the start of the loaded file:

| Address | Name in the source | What it is |
|---|---|---|
| `0x13AD58` | `OSA_STATES` | the list of states, one of which moves the furniture of the villa |
| `0x13BD08` | `OSA_SPINNERS` | the list of things that turn, such as the train |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test hides and shows decorations in small copies of the lists. No other files are necessary:

    test_christmas.exe

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
