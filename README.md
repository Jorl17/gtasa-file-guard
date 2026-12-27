# File Guard

Prevents a crash that happens when the game cannot open one of its files for a moment, for example because another program is using it. We try to open the file again instead of letting the game crash.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.FileGuard.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/File Guard`, and copy `AppRecipes.FileGuard.asi` into it.
4. Start the game. Then open `AppRecipes.FileGuard.log`, which is in the same folder. The line `1.0.0 on.` means that the add-on works.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## How it works

**The problem.** The game changes to a folder, for example `data`, and then opens the files there by their short names. There is no check whether that worked, so the game crashes when it reads from a file that was not opened. Opening fails when another mod has just changed the current folder, or when another program has the file open for itself.

**The fix.** When a file could not be opened for reading although it exists, we open it with its full path. We try up to 25 times, with 20 milliseconds between the tries. The log has the reason for each failure, up to 40 lines.

We do nothing for files that do not exist, because the game opens some files only to see whether they are there.

### Addresses in gta_sa.exe 1.0 US

We read, call or change these addresses:

| Address | Name in the source | What it is |
|---|---|---|
| `0x538900` | `OPEN_FILE` | CFileMgr::OpenFile: jmp fopen |
| `0xB71A60` | `GAME_FOLDER` | CFileMgr::ms_dirName, the folder that the game has changed to |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test uses files that it writes itself, with a wrong current folder and with a file that is locked for a moment:

    test_file_guard.exe

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
