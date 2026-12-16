# Architecture

```text
FTXUI fullscreen (src/tui, default) ──┐
ASCII classic (src/terminal, --classic) ──┼── Game (src/game) ── manual DSA (include/genesis/dsa)
Save adapter (src/persistence) ───────┤
Tests (tests/, one genesis_tests) ────┘
```

The Raylib graphical edition is a separate frozen sibling kept outside this repository. It is not part of this repository or build.

| Module | Responsibility |
| --- | --- |
| `include/genesis/dsa/` | Reusable C++17 templates with no game, file or frontend dependencies. |
| `src/game/` | Owns terrain/resource layers, local graph snapshots, regional graph, quest and NPC flags, inventory, equipment, skills, events, history, recipe indexes and the economy. `regions.cpp` defines maps, sites and passages; `adventure.cpp` owns quest rules; `economy.cpp` owns merchants, offers, contracts, stock and trade rules; `progression.cpp` owns equipment and skill effects. |
| `src/persistence/save.cpp` | Reads and writes the size-bounded versioned save. It builds a candidate via `Game::restore` and gives ownership to the caller only after validation. |
| `src/terminal/` | Dependency-free ASCII input/render adapter for `Mode::Classic`. |
| `src/tui/` | Fullscreen FTXUI frontend for `Mode::Adventure`: layout, world view, panels, title screen, save/load, keyboard/mouse dispatch. `presentation.cpp` is FTXUI-free and tested independently. |
| `tests/` | One `genesis_tests` executable built from 19 suite files. `windows_tui_smoke.py` is an optional pseudo-console driver, not part of CTest. |
| `third_party/ftxui/` | Vendored official FTXUI v7.0.3 source archive, pinned by SHA-256. |

### Build targets

`CMakeLists.txt` builds `genesis` and `genesis_tests`. With the default `GENESIS_CLASSIC_ONLY=OFF`, `genesis` links FTXUI from the vendored archive. With `GENESIS_CLASSIC_ONLY=ON`, it builds only the classic frontend and needs no third-party library. CTest registers one test, `genesis`, which runs all 19 suites. There is no GUI target and no `GENESIS_BUILD_GUI` option in this repository.

### Turns and world topology

Each `World` holds two 20-row by 40-column native arrays. `(x, y)` maps to `[y][x]`. `Game` owns the stable Brackenvale map and optional `Adventure` with four separately owned world/graph pairs. The exterior maps combine handcrafted paths/obstacles and deterministic placement without replacement in named clearings. Initialization verifies the reachability of sites, passages and resource adjacency. A five-vertex undirected graph describes roads; a concrete passage defines the triggering tile, arrival and any gate condition. Depletion leaves tree/rock collision and the local graph unchanged.

Only successful movement, gathering, resting and crafting create a turn. A transition is one move, not a separate round advance; quest interactions and trading never spend time or ingredients. Regrowth entries identify a region and cell in the global FIFO scan. The queue bound is 41 Brackenvale nodes plus up to 24 in each of four outlying maps, plus one turn-event slot. Gathering/crafting keep their inventory preflight rules; completion is a persisted state and cannot repeatedly grant a reward.

### Economy

`economy.cpp` defines four merchants at existing sites, each with a live stock row and manual offer sorting. Buy/sell operations validate merchant, offer, quantity, stock, funds, equipment and inventory limits before committing; sales update coins, lifetime earnings and a 32-record circular trade ledger. Contracts consume delivered goods and award coins once. The Merchant's Seal is a one-unit, 1,000-coin Tamsin offer. Twenty-one recipes (IDs 130–330) use the same registry, and the recipe scrolls are ordinary offers that grant knowledge. Save version 3 serializes coins, lifetime earnings, contract flags, stock and trade records.

### Save version 3

`GENESIS 3` stores seed, turn, active map and position, discovered maps, quest/NPC/site flags, inventory/gear/XP, learned IDs, supplies, regional regrowth in FIFO order, and the economy block. Restore regenerates maps from the seed, validates quest and region consistency, deadline order/uniqueness, owned equipment and economy ranges, and accepts only a valid candidate. Runtime queue slot indices and action history start fresh. The parser still accepts versions 1 and 2; it supplies default economy state and translates the original empty gear sentinel. Import does not rewrite the older file.

### Ownership

Each frontend owns its `Game` for the session. The TUI uses `std::unique_ptr` so New Game and validated Continue replace the session without copying its structures. The inventory list, recipe BST and hash records own their nodes; a search returns a borrowed, read-only pointer whose lifetime is limited by the owner and entry. Equipment references, recipe IDs, site records and route positions do not own engine records. The snapshot has only values. Inspector callbacks run synchronously and borrow read-only data; they must not mutate the owning structure during traversal.


---

*Consolidation note (December 2026).* This repository's TUI lives in `TUI/`. The "graphical sibling" referred to in older documents is not part of this repository and is not `../GUI/`. Source paths in this document are unchanged and are relative to `TUI/`.
