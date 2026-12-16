# GUI architecture

This document describes the Raylib implementation as it exists in `GUI/src/`. It is based on reading the source; line counts are approximate and will drift.

## 1. Layering

```text
 ┌───────────────────────────────────────────────────────────────┐
 │ main.cpp   window, game loop, input, world rendering, HUD      │  uses Raylib
 │ screens.cpp   menus (bag, gear, craft, skills, journal, map,   │  uses Raylib
 │               trade, pause, settings), DSA Inspector           │
 │ ui/ui.hpp  immediate-mode widgets (buttons, panels, fonts)     │
 │ gfx/art.*  procedural pixel-art sprites drawn in code          │
 ├───────────────────────────────────────────────────────────────┤
 │ app.hpp    App: the one object tying UI state to the Game      │
 ├───────────────────────────────────────────────────────────────┤
 │ game/*     rules, world, items, saves   — NO graphics dependency│  library "genesis_core"
 ├───────────────────────────────────────────────────────────────┤
 │ ds/*       manual data structures and algorithms (headers only) │
 └───────────────────────────────────────────────────────────────┘
```

The important design decision is that everything under `game/` and `ds/` compiles into a static library, `genesis_core`, with no Raylib include. That is what allows `tests/test_main.cpp` to exercise the whole rules engine headlessly, and why the tests can be built with `-DGENESIS_BUILD_GAME=OFF` without Raylib or a network.

## 2. Modules

| Path | Lines (approx.) | Responsibility |
|---|---:|---|
| `src/ds/` | 9 headers, ~430 | `DynArray`, `Grid2D`, `LinkedList`, `Stack`, `Queue`, `HashTable`, `BST`, `Graph` (+BFS), `algo` (sorts and searches). See [DSA_GUIDE.md](DSA_GUIDE.md) |
| `src/game/common.hpp` | 39 | Skill enum, small shared types, deterministic noise helpers |
| `src/game/items.*` | ~310 | Item catalogue, recipe catalogue (BST by ID plus hash table by ingredient key), the linked-list `Inventory` |
| `src/game/world.*` | ~350 | Tile grid and object grid (both `Grid2D`), 13-landmark `Graph`, world generation, tile-level BFS pathfinding |
| `src/game/game.*` | ~1,140 | `gen::Game`: player, time/weather, gathering, crafting, experimentation, quests, merchant, combat, farming, cooking, fishing, travel, regeneration queues |
| `src/game/save.cpp` | 191 | Versioned plain-text save/load, validated before being applied |
| `src/game/savemgr.*` | ~130 | Multi-slot management: list, metadata, create, delete, import legacy file |
| `src/gfx/art.*` | ~875 | Software canvas on a Raylib `Image`; every sprite is drawn by code |
| `src/ui/ui.hpp` | 137 | Tiny immediate-mode UI toolkit (parchment style) |
| `src/main.cpp` | 746 | Entry point, argument parsing, loop, camera, rendering, HUD, title screen |
| `src/screens.cpp` | 699 | In-game menus and the DSA Inspector |
| `tests/test_main.cpp` | 455 | Headless test suite |

## 3. Game loop and data flow

1. `main()` parses `--seed`, `--selftest` and `--dev`, opens the Raylib window, loads the two OFL fonts from `assets/fonts/`, and builds the sprite set via `art::Sprites`.
2. Each frame, `main.cpp` reads input and turns it into **intents** on `gen::Game` (`setMove`, `walkTo`, `interactTile`, `attackAt`, `travelTo`, …). Input code never mutates game state directly.
3. `Game::update(dt)` advances time and weather, regeneration queues, enemy and fishing state, buffs and the walk path.
4. The renderer reads Game state through const queries, draws the tile and object layers, entities, particles and HUD, then `drawScreens` draws whichever menu is open.
5. Autosave runs every 120 seconds of play, and saves are also written on rest and quit.

The UI navigation history is a `ds::Stack<Scr>`: opening a menu pushes a screen and `Esc` pops it. Menu input is therefore a real use of a manual stack, in addition to the travel backtrack stack inside `Game`.

## 4. World model

* `kWorldW × kWorldH` = **100 × 80** tiles. Ground uses a `Tile` enum (Grass, Path, Water, Sand, Cobble, StoneGround, Jungle, Floor, Wall, Roof, Door) and a second grid holds `Obj` (trees, rocks, herbs, crops, stations, …).
* 13 landmarks (Square, Market, Workshop, Inn, Pine, Oak, Berry, Quarry, Meadow, Lake, Cliffs, Mahogany, Ruins) are nodes of an undirected graph. `travelTo` runs BFS on this graph to find the landmark route, then BFS on the tile grid to walk each leg.
* Generation is deterministic from a seed. The tests generate 12 seeds (1–12) and check landmark reachability, resource counts and determinism.

## 5. Items, recipes and inventory

* Items are declared in ascending ID order so they can be inserted into the recipe/item BST median-first, which keeps that tree balanced even though the `BST` class itself does not self-balance.
* The inventory is a singly linked list of `ItemStack{item, qty}`: at most 24 slots and 99 per stack, so one item type can occupy several nodes. `add`, `count` and room checks walk the list by pointer.
* Crafting and trading are transactional: the tests check that a failed craft or trade rolls back.
* Hidden recipes unlock by `Start`, `OnItem`, `OnSkill` or `Experiment`; the experiment path normalises the three chosen ingredients with insertion sort and looks them up in a hash table.

## 6. Persistence

Saves are plain text, versioned, and validated completely before they replace the running state, so a corrupt, truncated or incompatible file cannot damage a live game (this is covered by tests). Each adventure has its own slot under `saves/`; a `.bak` of the previous version is kept. A reference slot and settings file are in `docs/samples/`.

## 7. Build structure

`CMakeLists.txt` defines `genesis_core` (library), `genesis_tests` (always built, registered with CTest), and, when `GENESIS_BUILD_GAME=ON`, the `genesis` executable linked with Raylib. Raylib is taken from `find_package(raylib 5.0)` if present, otherwise fetched from GitHub tag 5.5. A post-build step copies `assets/` beside the executable. For MinGW on Windows, `libgcc` and `libstdc++` are linked statically.

## 8. Known limits

* The renderer, menus and DSA Inspector are not covered by automated assertions; they are exercised by `--selftest` screenshots only.
* No automated check of real-time input, audio (there is no audio) or gamepad.
* Windows behaviour has been reported by the authors but was not re-verified during consolidation ([../../FINAL_VERIFICATION.md](../../FINAL_VERIFICATION.md)).
