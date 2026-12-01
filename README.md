# Checkers — C++ Board Game

A university C++ project that models and renders an 8×8 checkers board. The code separates board state, pieces, positions and moves, while a small SDL-based graphics layer handles the interactive window.

> **Project status:** playable two-player functionality is present in the source, but this repository is still a coursework prototype. The computer-opponent and replay options shown in the menu are not complete, and end-of-game detection is unfinished. The build and runtime setup should be revalidated before presenting this as a finished game.

## What is implemented

- An 8×8 board initialized from a text-based board description.
- Two-player, turn-based interaction using mouse selection and movement.
- Separate models for the board, pieces, positions and move sequences.
- Normal pieces that move diagonally forward, and crowned pieces with diagonal movement across unobstructed squares.
- Move generation, capture-sequence exploration and promotion when a piece reaches the opposite edge.
- Visual feedback for the currently selected piece and its generated destination squares.
- A text/terminal entry point alongside the graphical entry point.

The rules are implemented as a project-specific draughts variant. Full compliance with a named international ruleset has not been verified. In particular, the menu describes a maximum-capture rule, but the move-generation code should be reviewed and tested before claiming that the longest possible capture sequence is always enforced.

## Architecture

The game logic is split into a few focused components:

| Component | Responsibility |
| --- | --- |
| `Tauler` | Board state, loading positions, move generation and applying moves |
| `Fitxa` | Piece type, colour, position and valid moves |
| `Posicio` | Board coordinates and algebraic-style position notation |
| `Moviment` | A move represented as a sequence of positions, including capture metadata |
| `Joc` | Menu, turns, input handling and the main game loop |
| `GraphicManager` | Drawing sprites and text through the supplied graphics wrapper |

Main source files are under `0. C++ Code/Logic Game/`.

## Current limitations

The following items should not be advertised as finished features yet:

- **Computer opponent:** the menu exposes this mode, but no complete AI move-selection implementation was found.
- **Replay:** the menu asks for a saved game, but replay loading and playback are not implemented end to end.
- **End conditions:** the interactive update loop currently returns `false`, and `Joc::finalitza()` is empty, so win/loss detection is not complete.
- **Rule validation:** multi-capture and flying-king capture edge cases need dedicated tests. The code should be checked against the exact rules intended by the assignment.

## Build setup

The project builds with **CMake** (3.21+) and runs from **Visual Studio Code**, **Visual Studio 2026** (File > Open > Folder) or a terminal. Requirements: Windows and Visual Studio 2026 (or Build Tools) with the *Desktop development with C++* workload, which already includes CMake, Ninja and vcpkg.

| Preset | Platform | Dependencies |
| --- | --- | --- |
| `x86-debug` / `x86-release` | Win32 | SDL2, SDL2_image, SDL2_ttf and libpng bundled in `2. Platforms/0. Windows Desktop/extlibs/` (nothing to download) |
| `x64-vcpkg-debug` / `x64-vcpkg-release` | x64 | downloaded and built by vcpkg from `vcpkg.json` (the first build takes a few minutes; needs `VCPKG_ROOT`, which `build.ps1` and the Visual Studio developer shell set) |

**Terminal** (loads the Visual Studio environment automatically):

```powershell
.\build.ps1 -Run                      # x86-debug: build and play
.\build.ps1 -Test                     # build and run the unit tests (ctest)
.\build.ps1 -Preset x64-vcpkg-debug   # x64 build with vcpkg
.\check_setup.ps1                     # diagnose missing tools or files
```

**Linux / macOS** (one script per OS; each configures, builds and then launches the game; it needs CMake, Ninja, pkg-config and SDL2, SDL2_image, SDL2_ttf and libpng, and prints the install command if something is missing; the macOS script installs them with Homebrew):

```sh
./build-linux.sh            # or ./build-macos.sh   (debug)
./build-linux.sh release    # release build
./build-linux.sh --test     # run ctest before launching
./build-linux.sh --no-run   # build only; --clean wipes build/<preset> first
```

**Visual Studio Code**: install the recommended extensions (CMake Tools and C/C++), open the folder, pick the `x86-debug` preset, press `Ctrl+Shift+B` to build and `F5` to debug. The game reads the menu choice from the terminal, so the debug console is the integrated terminal.

**Visual Studio**: *File > Open > Folder*, choose a preset in the toolbar and run `Checkers.exe`.

The build copies `data/` and the SDL DLLs next to `Checkers.exe` (`build/<preset>/bin/`), and the game switches to that folder on start, so it runs from any working directory.

The legacy Visual Studio solution (`2. Platforms/0. Windows Desktop/MP_Practica.sln`, x86 only) is still kept for the course delivery and builds from the same sources.

## Repository layout

```text
0. C++ Code/
  Logic Game/       Board, piece, move and game-loop implementation
  Graphic Lib/      Graphics, input, sprite, font and audio wrappers
1. Resources/
  data/             Board, piece, GUI and font assets
2. Platforms/
  0. Windows Desktop/ Legacy Visual Studio solution and bundled x86 libraries
tests/                Unit tests (ctest)
CMakeLists.txt, CMakePresets.json, vcpkg.json, build.ps1, check_setup.ps1
```

## Suggested screenshots

Once the game is launched successfully, add genuine screenshots under `docs/images/`:

- `checkers-gameplay.png` — the full board during a normal two-player game.
- `checkers-valid-moves.png` — a selected piece with its legal destinations highlighted.
- `checkers-promotion.png` — a piece being promoted to a crowned piece.
- `checkers-capture.gif` — a short recording of a capture sequence, if that sequence works correctly.

Avoid using the bundled board texture as a substitute for a screenshot of the running game.

## Context

This project was developed as a collaborative programming assignment. The source comments identify both François Liraud and Jennifer Martínez as contributors to parts of the game logic. Contributions should be described accurately when this repository is used in a portfolio.
