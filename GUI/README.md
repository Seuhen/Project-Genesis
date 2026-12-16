# Genesis — GUI (Raylib) edition

A top-down 2D medieval fantasy sandbox RPG written in C++17 with [Raylib](https://www.raylib.com/). You gather, craft, farm, fish, cook, trade, fight and explore, with no character classes: skills improve through use.

This is **one of two independent implementations of Project Genesis**. It was developed primarily with Claude and has no code, build or asset dependency on the terminal (TUI) edition in `../TUI/`. See the [root README](../README.md) for the overall project and [../docs/VERSION_COMPARISON.md](../docs/VERSION_COMPARISON.md) for how the two differ.

![Village](docs/screenshots/run-2026-12-10/shot_02_village.png)

*Genuine screenshot produced by this build's own `--selftest` mode (see [Testing](#testing)).*

## What is implemented

Every item below was checked against the source, and the headless test suite (371 checks) exercises the logic marked ✔. Items marked ◐ are implemented but were only exercised through the scripted `--selftest` tour and screenshots, not by assertions.

| Area | Status | Notes |
|---|---|---|
| World | ✔ | 100 × 80 tile grid, 13 named landmarks connected by a graph, deterministic generation from a seed (tests cover 12 seeds) |
| Gathering and tools | ✔ | Trees, rocks, herbs; tool tiers gate materials (mahogany needs a hatchet, limestone a pickaxe); resources regrow |
| Inventory | ✔ | 24 slots, 99 per stack, linked-list based; sort by Name / Qty / Type |
| Crafting and experimentation | ✔ | Recipe catalogue, hidden recipes discovered by experiment, skill level or first obtaining an item |
| Skills (no classes) | ✔ | Woodcutting, Mining, Herbalism, Crafting, Combat, Exploration, Farming, Fishing |
| Economy | ✔ | Merchant with sorted stock, buy/sell; economy audit test checks every recipe is obtainable and discoverable |
| Quests | ✔ | 15-quest chain (collect, craft, kill, visit, sell, chest, fish) |
| Farming, cooking, fishing | ✔ | Growth by watering/rain, stove meals with timed buffs, bite-timing fishing |
| Combat | ◐ | Enemies, attack range/cooldown, armour, pelts |
| Travel | ✔ | Map tab auto-walks the shortest route using graph BFS plus tile BFS |
| Save / load | ✔ | Multi-slot saves, versioned text format, validated before applying; corrupt/truncated/incompatible files rejected |
| DSA Inspector (`F3`) | ◐ | Live view of the list, graph, BST, hash table and queues |
| Day/night, weather, minimap | ◐ | Visible in the self-test screenshots; the effect of rain on crops is covered by tests |

Everything graphical is generated in code (a software canvas on a Raylib image). The only external assets are two OFL fonts.

## Controls

See [docs/CONTROLS.md](docs/CONTROLS.md). Short version: `WASD` move, click to gather/attack/walk, `1`–`6` hotbar, `Tab` bag and menus, `C` craft, `K` skills, `J` journal, `M` map, `F3` DSA Inspector, `F11` fullscreen, `Esc` pause.

## Dependencies

* C++17 compiler, CMake ≥ 3.16.
* **Raylib 5.0+.** CMake first looks for an installed Raylib; otherwise it **downloads Raylib 5.5 from GitHub at configure time** (needs Git and an internet connection the first time).
* Linux only: OpenGL and X11 development packages (see below).
* No FTXUI, no other third-party libraries.

## Build

All commands run from this `GUI/` directory.

### Windows (MSYS2 UCRT64) — the authors' documented route

This route is the one the original authors describe. **It was not re-run in the consolidation environment** (Linux only); see [../FINAL_VERIFICATION.md](../FINAL_VERIFICATION.md).

```bash
pacman -S --needed base-devel mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake git
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/genesis.exe
```

CMake links `libgcc` and `libstdc++` statically for MinGW and copies `assets/` next to the executable. If you launch from another folder, the game also searches `../assets/fonts/` and `../../assets/fonts/`.

### Linux (verified on Ubuntu 24.04, GCC 13.3, CMake 4.5, Ninja)

```bash
sudo apt install build-essential cmake git libgl1-mesa-dev libx11-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/genesis
```

### Tests only (no Raylib, no network)

```bash
cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Release -DGENESIS_BUILD_GAME=OFF
cmake --build build-tests && ctest --test-dir build-tests --output-on-failure
```

### Cross-compile for Windows from Linux (optional)

```bash
cmake -S . -B build-win -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../tools/cross/mingw-w64-x86_64.cmake
cmake --build build-win
```

See [../docs/BUILD_GUIDE.md](../docs/BUILD_GUIDE.md) for details and caveats.

## Running

```text
genesis                 normal start (Title → New Game / Continue / Load Game / Settings / Controls / Exit)
genesis --seed 1234     fixed world seed for a new game
genesis --selftest      scripted tour that writes shot_*.png screenshots, then exits
genesis --dev           developer mode: logs notices and grants test items
```

The game looks for `assets/fonts/` next to the executable. It creates `saves/` and `genesis_settings.cfg` in the **current working directory**. Reference copies of a save slot and a settings file are kept in [docs/samples/](docs/samples/) for documentation only. The game does not read them from there. The executable is a console-subsystem program, so a console window appears alongside the game window on Windows.

## Testing

```bash
ctest --test-dir build --output-on-failure      # or: ./build/genesis_tests
```

The headless suite (`tests/test_main.cpp`) contains **371 checks** and needs no window. It covers the manual data structures, world generation, the economy audit, inventory and crafting transactions with rollback, equipment, merchant, regeneration queues, travel, experiments, save/load including damaged files, multi-slot save management, hotbar/consumable regressions, and farming, cooking and fishing. Details and the latest fresh results are in [docs/TESTING.md](docs/TESTING.md).

## Documentation

| Document | Contents |
|---|---|
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Module layout, game loop, data flow |
| [docs/DSA_GUIDE.md](docs/DSA_GUIDE.md) | Each manual structure/algorithm, where it is used, complexity |
| [docs/DSA_MAPPING.md](docs/DSA_MAPPING.md) | Original structure-to-gameplay table (with a verification note) |
| [docs/TESTING.md](docs/TESTING.md) | Test coverage and verification record |
| [docs/CONTROLS.md](docs/CONTROLS.md) | Full controls |
| [docs/ASSETS.md](docs/ASSETS.md) | Fonts, licences, procedural art |

## Licence

MIT, see [../LICENSE](../LICENSE) (one licence covers the whole repository). Third-party components keep their own licences: the fonts are SIL OFL 1.1 (texts in `assets/fonts/`), and Raylib (zlib/libpng) is downloaded at build time. See [docs/ASSETS.md](docs/ASSETS.md).
