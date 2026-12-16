# GUI — Testing

## 1. What the automated suite covers

`tests/test_main.cpp` (455 lines) is a single headless executable, `genesis_tests`, registered with CTest. It needs no window and no Raylib. It prints nine groups and a total:

| Group | Covers |
|---|---|
| DSA structures | The manual structures and algorithms in `src/ds/` |
| World generation | 12 seeds (1–12): all landmarks reachable, resource counts, determinism |
| Economy audit | Every recipe ingredient is obtainable; every recipe is discoverable |
| Inventory & crafting | Add/remove, stack limits, craft transactions including rollback |
| Gameplay | Gathering, equipment, merchant, regeneration queues, travel, experiments |
| Save/load | Round trips; corrupted, truncated and incompatible files rejected |
| Playtest regressions | Fixes for bugs found while playing (hotbar and consumables among them) |
| Save management | Multi-slot list, create, delete, legacy import |
| Farming, cooking, fishing | Growth by watering and rain, harvest, meals and buffs, fishing |

The suite uses a small expectation helper rather than a third-party framework, and CTest sees it as one test (`genesis_tests`).

## 2. Fresh results (consolidation run, 10 December 2026)

Environment: Ubuntu 24.04 (Linux), GCC 13.3.0, CMake 4.5.1, Ninja 1.13, single core. Built from the consolidated layout, with **no source changes** to the GUI.

| Step | Result |
|---|---|
| CMake configure (Release) | Success. Raylib 5.5 was downloaded from GitHub |
| Compile | Success, 43 targets. 9 compiler warnings, **all in fetched Raylib code, none in project sources** (project targets do not enable `-Wall`) |
| `ctest` | 1 of 1 passed (0.15 s) |
| `./genesis_tests` | **371 checks passed, 0 failed**, matching the count documented by the authors |
| Tests-only build (`-DGENESIS_BUILD_GAME=OFF`) | Success with no Raylib and no network; 371 checks passed |
| Windows cross-compile (MinGW-w64 GCC 13, static runtime) | Builds; 0 warnings in project sources. Imports only GDI32, KERNEL32, SHELL32, USER32, WINMM, msvcrt. **Not executed** (no Windows or working Wine here) |

## 3. Runtime launch and screenshots

`genesis --selftest --seed 42` was run under Xvfb with Mesa software OpenGL (llvmpipe). It opened a window, loaded `VT323-Regular.ttf` and `PressStart2P-Regular.ttf` from `assets/fonts/`, ran its scripted tour, wrote 35 PNGs and exited 0. Those images are in `docs/screenshots/run-2026-12-10/` and are used in the project report. The older nine screenshots in `docs/screenshots/` came with the supplied archive and are kept.

This confirms that the executable starts, the assets load and the renderer draws every screen in the tour. It is **not** a manual playthrough: nobody played this build interactively during consolidation, and real-time input, feel and performance were not assessed.

## 4. Not covered

* No automated assertions for rendering, menus or the DSA Inspector.
* No automated input test in the repository. The original README mentions that `--dev` supports one, but no such script is in the supplied archive.
* Behaviour on Windows with MSYS2 UCRT64 is as reported by the authors; it was not re-run.
* No performance measurements were taken.

## 5. How to reproduce

```bash
cmake -S GUI -B build-gui -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-gui
ctest --test-dir build-gui --output-on-failure
cd build-gui && xvfb-run -a -s "-screen 0 1280x800x24 +extension GLX" ./genesis --selftest --seed 42   # Linux, needs Xvfb and Mesa
```
