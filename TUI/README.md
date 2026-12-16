# Genesis — TUI (terminal) edition

A single-player, turn-based medieval fantasy adventure in C++17 that runs in a terminal. A full-screen interface built with [FTXUI](https://github.com/ArthurSonzogni/FTXUI) carries a four-chapter, five-region campaign from Brackenvale to the Forgotten Ruins, with four merchants, four activities and a live **DSA Inspector** showing the game's own manual data structures. A dependency-free ASCII "classic" mode runs the original single-region Brackenvale sandbox.

This is **one of two independent implementations of Project Genesis**. It was developed primarily with OpenCode and has no code, build or asset dependency on the Raylib edition in `../GUI/`. See the [root README](../README.md) and [../docs/VERSION_COMPARISON.md](../docs/VERSION_COMPARISON.md).

> **Screenshots.** The images in `docs/screenshots/` are genuine terminal captures: the real executable was driven through a pseudo-terminal and its screen buffer was rendered to PNG (see [Testing](#testing)).

![Campaign HUD](docs/screenshots/02_campaign_hud.png)

![DSA Inspector](docs/screenshots/04_inspector_first.png)

## What is implemented

Status legend: ✔ covered by automated tests in this repository; ◐ implemented, exercised only by the interactive pseudo-terminal run; ○ described by the authors, not independently checked.

| Area | Status | Notes |
|---|---|---|
| Five-region campaign, four chapters | ✔ | Brackenvale, Elderwood Forest, Stonefall Quarry, Silvermere Lakeside, Forgotten Ruins; regional graph of 5 vertices and 4 edges |
| Gathering, crafting, equipment | ✔ | Known-recipe journal; Experiment Bench with up to four ingredient records |
| Economy | ✔ | Four merchants (Mira, Rowan, Tamsin, Elin), buy/sell/contracts, eight commissions, merchant titles up to Master Merchant |
| Skills and progression | ✔ | Four activity tracks; Crafting rank 2 adds a harvest charge |
| NPC dialogue, chapters, relic ending | ✔ | Wayfinder Lantern opens the ruins; the Heart of Bracken ends the adventure with a permanent bonus |
| Save / load | ✔ | Save format 3, **K**/**L**; versions 1 and 2 import without rewriting the original |
| Full-screen FTXUI interface | ◐ | Title screen, HUD, panels, resize handling, wrapped quit prompt |
| DSA Inspector (`X` / `F2`) | ◐ | Eight live views (Recipe BST, ingredient hash, inventory list, action stack, event queue, regional graph, tile graph + BFS, skills and economy) |
| Classic ASCII mode | ✔ | `--classic`; no FTXUI needed |
| Merchant price figures, 70 % / 40 % buy-back rates, long-term pacing | ○ | As documented by the authors; pacing was never measured |

## Controls

See [docs/CONTROLS.md](docs/CONTROLS.md). Short version: `WASD` move, `E` gather, `T` talk, `B` market, `I/J/H/C` inventory/journal/history/craft, `M` map, `X`/`F2` DSA Inspector, `K`/`L` save/load, `?` help, `Q` or `Esc` quit prompt.

## Dependencies

* C++17 compiler, **CMake ≥ 3.20**.
* **FTXUI 7.0.3**, vendored as a pinned source archive at `third_party/ftxui/ftxui-7.0.3-source.tar.gz` (SHA-256 `be506d64…8b8a`, enforced by CMake). **No network access is needed.**
* Nothing else. No Raylib.
* For the classic-only build (`-DGENESIS_CLASSIC_ONLY=ON`) FTXUI is not used at all.

> The classic fallback (`-DGENESIS_CLASSIC_ONLY=ON`) contains the same engine and the same manually implemented data structures without FTXUI.

## Build and run

All commands run from this `TUI/` directory.

### Windows (MSYS2 UCRT64) — the authors' verified route

Authors' toolchain: MSYS2 UCRT64 GCC 16.2.0, CMake 4.4.3, Ninja. **Not re-run during consolidation.**

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
.\build\genesis.exe --seed 42
```

### Linux (verified on Ubuntu 24.04, GCC 13.3)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/genesis --seed 42        # needs a real terminal of at least 60×24, 120×35 recommended
```

GCC 13 needed a small portability change during consolidation: three assignments of the form `state = {};` on the `PanelState` aggregate were written `PanelState{}` (identical meaning). See the compiler note in [../docs/BUILD_GUIDE.md](../docs/BUILD_GUIDE.md).

### Classic-only (no FTXUI)

```bash
cmake -S . -B build-classic -G Ninja -DCMAKE_BUILD_TYPE=Release -DGENESIS_CLASSIC_ONLY=ON
cmake --build build-classic
ctest --test-dir build-classic --output-on-failure
printf 'R\nw\ne\ne\nI\n.\nH\nQ\n' | ./build-classic/genesis --classic --seed 42
```

### Cross-compile for Windows from Linux (optional)

```bash
cmake -S . -B build-win -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../tools/cross/mingw-w64-x86_64.cmake
cmake --build build-win
```

See [../docs/BUILD_GUIDE.md](../docs/BUILD_GUIDE.md).

## Running

```text
genesis [--seed N] [--ascii] [--no-mouse] [--classic]
```

* `--seed` accepts 0–4294967295; without it the seed is clock-derived.
* `--ascii` uses ASCII glyphs and borders; `--no-mouse` disables mouse tracking; `--classic` selects the dependency-free ASCII interface (also the mode to use with redirected input).
* The full-screen edition needs a real interactive console. Saves go to `saves/genesis-terminal.genesis` **relative to the directory you launch from**.

## Testing

* **Unit/integration:** one executable, `genesis_tests`, registered with CTest as `genesis`, running **19 suites** (eight manual-DSA suites, game logic, world navigation, resources, recipe registry, crafting, presentation, interactive panels, academic gameplay, persistence, economy and the five-region adventure). Details: [docs/TESTING.md](docs/TESTING.md).
* **Windows pseudo-console smoke test:** `tests/windows_tui_smoke.py` (needs `pywinpty`; not part of CTest).
* **Linux pseudo-terminal run:** `tests/linux_pty_capture.py` (added in consolidation; needs `pyte` and `pillow`; not part of CTest). It reproduces the same key journey with 21 checks and writes the screenshots in `docs/screenshots/`.

Automated tests do not measure first-time enjoyment or the intended 30–60 minute session length.

## Documentation

| Document | Contents |
|---|---|
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Layers and module responsibilities |
| [docs/DSA_GUIDE.md](docs/DSA_GUIDE.md) | Manual structures and algorithms (with a verification addendum) |
| [docs/TESTING.md](docs/TESTING.md) | Test results and limits (with a consolidation addendum and the December 16 K/L shortcut update) |
| [docs/CONTROLS.md](docs/CONTROLS.md) | All keys and panels |
| [docs/WINDOWS_RELEASE.md](docs/WINDOWS_RELEASE.md) | Windows notes |
| [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) | FTXUI and other notices |

## The "Raylib sibling" mentioned in older documents

Older documents here refer to a separate graphical edition as a "frozen copy of the same 2.0 engine". That edition is **not** part of this repository, and it is **not** the Raylib project in `../GUI/`, which is an independent implementation with its own data structures.

## Licence

The TUI's own code is released under the MIT License; see [../LICENSE](../LICENSE) (one licence covers the whole repository). FTXUI, vendored in `third_party/`, keeps its own MIT licence; see `THIRD_PARTY_NOTICES.md` and `third_party/ftxui/FTXUI-LICENSE.txt`.
