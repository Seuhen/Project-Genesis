# Project Genesis

A classless fantasy sandbox RPG, built twice.

**Repository:** `https://github.com/Seuhen/Project-Genesis`

Project Genesis is the final lab project for **CSC211 — Data Structures and Algorithms**. This repository holds **two independent implementations** of the same game concept, kept side by side and deliberately not merged:

| | [`TUI/`](TUI/) — terminal edition | [`GUI/`](GUI/) — Raylib edition |
|---|---|---|
| What it is | Full-screen terminal game (FTXUI) with an ASCII classic mode | 2D top-down graphical game (Raylib) |
| Developed primarily with | OpenCode | Claude |
| Language / build | C++17, CMake ≥ 3.20 | C++17, CMake ≥ 3.16 |
| Shape | Turn-based, five-region campaign in four chapters, four merchants, an economy | Real-time open world, 15-quest chain, farming, fishing, cooking, combat, day/night and weather |
| Manual DSA | 8 structures, fixed capacity | 9 structures, growable |
| Tests | 19 suites | 371 checks |
| README | [TUI/README.md](TUI/README.md) | [GUI/README.md](GUI/README.md) |

![TUI](TUI/docs/screenshots/02_campaign_hud.png)
![GUI](GUI/docs/screenshots/run-2026-12-10/shot_02_village.png)

*Both screenshots are genuine captures of the programs built from this repository (see each README).*

## The vision

Genesis is meant to be a world in which the player is not locked into a class. They can explore, gather, craft, experiment with recipes, trade, develop skills, talk to NPCs, undertake quests, farm, fish, cook and, if they wish, fight, and discover their own reasons to explore. That is the design vision. **Neither implementation delivers all of it**: for example, neither has housing. [docs/VERSION_COMPARISON.md](docs/VERSION_COMPARISON.md) states what each actually implements.

## Why two implementations?

They are two different ways of realising the same idea, built with different AI-assisted workflows. Neither is a frontend for the other, and they share no code, build files, assets or dependencies. The TUI favours an inspectable engine, an economy and a story campaign; the GUI favours a playable graphical world and a wider set of activities. The comparison is itself useful for a DSA course because the same problems were solved with different data structures and trade-offs.

## Repository structure

```text
Project_Genesis/
├── README.md              this file
├── LICENSE                MIT licence for the project's own code (covers TUI and GUI)
├── FINAL_VERIFICATION.md  what was and was not verified
├── .gitignore
├── TUI/                   terminal implementation (own CMake, tests, third_party, docs)
├── GUI/                   Raylib implementation (own CMake, tests, assets, docs)
├── docs/                  shared documentation
└── tools/                 cross/ (optional MinGW-w64 toolchain file, used by neither project)
```

## Start here

* **Build and run:** [docs/BUILD_GUIDE.md](docs/BUILD_GUIDE.md), then the README in `TUI/` or `GUI/`.
* **Overview and comparison:** [docs/PROJECT_OVERVIEW.md](docs/PROJECT_OVERVIEW.md), [docs/VERSION_COMPARISON.md](docs/VERSION_COMPARISON.md).
* **Data structures and algorithms:** [docs/DSA_OVERVIEW.md](docs/DSA_OVERVIEW.md), with detailed guides in [TUI](TUI/docs/DSA_GUIDE.md) and [GUI](GUI/docs/DSA_GUIDE.md).
* **How it was developed:** [docs/DEVELOPMENT_OVERVIEW.md](docs/DEVELOPMENT_OVERVIEW.md).
* **Verification record:** [FINAL_VERIFICATION.md](FINAL_VERIFICATION.md).

## Quick build

Run these commands from the **repository root** (`Project_Genesis/`). They assume the required compiler, CMake and build tools are installed; see the [build guide](docs/BUILD_GUIDE.md) for setup instructions.

```bash
# Build TUI
cmake -S TUI -B TUI/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build TUI/build --parallel
ctest --test-dir TUI/build --output-on-failure
.\TUI\build\genesis.exe --seed 42

# Build GUI
cmake -S GUI -B GUI/build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build GUI/build --parallel
ctest --test-dir GUI/build --output-on-failure
.\GUI\build\genesis.exe
```

There is intentionally no top-level CMake project. Each implementation builds on its own.

## Status and open items

Both implementations have been built and tested on Linux during consolidation. The TUI passed 19/19 test suites and a 21-check scripted run of the real terminal program; the GUI passed 371/371 checks and launched under a virtual display. The authors also manually launched and tested both Windows release packages. Details and verification limits are recorded in [FINAL_VERIFICATION.md](FINAL_VERIFICATION.md).

## Licence

The original code of both implementations (everything under `TUI/` and `GUI/` written for this project) is released under the **MIT License**. See [LICENSE](LICENSE). Copyright (c) 2026 Genesis project authors (CSC211 group). One licence covers the whole repository; the TUI and GUI do not have separate licence files.

### Third-party components

Third-party code and assets are **not** covered by the project's MIT licence. They keep their own licences, which are unchanged:

| Component | Where | Licence |
|---|---|---|
| FTXUI 7.0.3 | Vendored in `TUI/third_party/ftxui/`; the licence text is also provided as `FTXUI-LICENSE.txt` next to the archive | MIT (Copyright (c) 2019 Arthur Sonzogni). See [TUI/THIRD_PARTY_NOTICES.md](TUI/THIRD_PARTY_NOTICES.md) |
| Raylib 5.5 (with its bundled GLFW) | Not stored in this repository; downloaded by the GUI build | zlib/libpng. See [GUI/docs/ASSETS.md](GUI/docs/ASSETS.md) |
| Press Start 2P and VT323 fonts | `GUI/assets/fonts/`, with their licence texts beside them | SIL Open Font License 1.1. See [GUI/docs/ASSETS.md](GUI/docs/ASSETS.md) |
