
# Final verification

What was actually verified during the consolidation run, what was verified afterward, what was not, and where the evidence is. The distinction between the original consolidation run and later author testing is important. Anything not listed as verified should be treated as **unverified**.

## 1. How the verification was done

The finished repository was copied to a clean directory (as if freshly extracted from the source ZIP), and the consolidation checks below were run **from scratch in that copy**: configure, build, test, and run.

The Linux results and Windows cross-build results in this document refer to that consolidation run. The Windows release packages were also manually launched and tested by the authors afterward, on a Windows machine. That later testing is documented separately in Section 3.3. Section 8 is a later shortcut-update addendum with its own dated Windows checks.

| | |
|---|---|
| Consolidation run date | 10–13 December 2026 (container clock) |
| Later Windows testing | Performed by the authors after the consolidation run |
| Host | Linux x86-64 container, single CPU core, no GPU |
| Compiler | GCC 13.3.0 (native); MinGW-w64 GCC 13 `posix` (cross) |
| Build tools | CMake 4.5.1, Ninja 1.13.2 |
| Display | Xvfb with Mesa llvmpipe software OpenGL (GUI only) |
| Terminal | Python `pty` plus the `pyte` emulator (TUI only) |
| Source identity | TUI digest `31254eb9…cf33`, GUI digest `8401e673…c921` (full values: TUI `31254eb9e2fec48a70739f5db3da520efd94dc85a8e8a42194995cfc99adcf33`, GUI `8401e673e2eb88ccffe9a512b1dd0483f51552ab41cf17d38a236b5476b0c921`; method: sha256 over sorted `relative-path NUL file-sha256` records of `CMakeLists.txt`, `include`, `src`, `tests`, `third_party` for the TUI (computed before `third_party/ftxui/FTXUI-LICENSE.txt`, a verbatim copy of the licence inside the vendored archive, was added) and `CMakeLists.txt`, `src`, `tests`, `assets` for the GUI) |

## 2. Results at a glance

| | TUI | GUI |
|---|---|---|
| Source inspection | Done (all DSA headers, every call site, build files, tests, docs) | Done (same) |
| CMake configure (Linux) | **Pass**, offline | **Pass** (Raylib 5.5 downloaded from GitHub) |
| Compile (Linux) | **Pass**, 127 targets, 0 warnings, after one 3-statement portability fix | **Pass**, 43 targets, unmodified; 9 warning lines, all in fetched Raylib code |
| Automated tests (Linux) | **19 of 19 suites passed** | **371 checks passed, 0 failed** |
| Variant build | **Pass**: classic-only (`GENESIS_CLASSIC_ONLY=ON`), 43 targets, 0 warnings, tests pass | **Pass**: tests only (`GENESIS_BUILD_GAME=OFF`), no Raylib, no network |
| Runtime launch (Linux) | **Pass**: real full-screen binary in a pseudo-terminal, **21 of 21** scripted checks; classic mode with redirected input exits 0 | **Pass**: `--selftest` under Xvfb opened a window on llvmpipe, loaded both fonts, wrote 35 screenshots, exit 0 |
| Asset loading | n/a (no assets) | **Pass** (both fonts from `assets/fonts/`; seen in the log) |
| Save / load | **Pass**: F5 writes format 3 (file inspected: version, turn and coins correct); Continue restores 24 coins; F9 accepted; plus the persistence suite. (The shortcuts were later changed to K/L; see Section 8.) | **Pass** via the save/load and save-management test groups; not exercised through the UI during the consolidation run |
| Windows build (cross, MinGW-w64) | **Built**: 127 targets, 0 warnings; imports only `KERNEL32.dll`, `msvcrt.dll` | **Built**: 41 targets, 0 project warnings; imports `GDI32`, `KERNEL32`, `SHELL32`, `USER32`, `WINMM`, `msvcrt` |
| Windows release-package launch | **Pass**: authors later manually launched and tested the supplied Windows release package | **Pass**: authors later manually launched and tested the supplied Windows release package |
| Manual gameplay | **Briefly tested** by the authors after consolidation; not a complete campaign playthrough | **Briefly tested** by the authors after consolidation; not a complete campaign playthrough |

## 3. Details and evidence

### 3.1 TUI

* **Build and tests:** the test executable reports "All 19 suites passed".
* **The one source change:** GCC 13 rejected `state = {};` for the `PanelState` aggregate in three places. They now read `PanelState{}` (see the compiler note in `docs/BUILD_GUIDE.md`). With the original code the build fails on GCC 13.3, so the unmodified archive is **not** verified buildable there. It is verified on the authors' GCC 16.2 only by their own report.
* **Interactive run:** `TUI/tests/linux_pty_capture.py` follows the key sequence of the authors' `windows_tui_smoke.py`. Result: 21 PASS lines and "ALL 21 CHECKS PASSED". It checks the live emulated screen, not accumulated output.
* **Classic run:** (redirected input `R w e e I . H Q`, seed 42, exit 0). The binary depends only on `libstdc++`, `libgcc_s`, `libc` and `libm`.

### 3.2 GUI

* **Build and tests:** the test executable reports "371 checks passed, 0 failed".
* **Launch:** the run log showed the llvmpipe renderer and both font files loading. The process exited 0 and wrote the 35 PNGs that appear in `GUI/docs/screenshots/run-2026-12-10/`.
* **What the launch does not prove:** that real-time input feels right, that performance is acceptable on real hardware, or anything about Windows during the consolidation run.

### 3.3 Windows executables

* **Consolidation cross-build:** both Windows executables were built with `tools/cross/mingw-w64-x86_64.cmake` (static C++ runtime and winpthread). Import tables were checked with `objdump -p`, so no MinGW runtime DLLs are required; the GUI loads `opengl32.dll` from the graphics driver at run time.
* **Execution during the consolidation run:** the cross-compiled executables were **not executed during that run**. There was no Windows host, and the Wine package in the container aborted at start-up, even for `cmd /c echo`, including its own `wineserver`. This was an environment fault and says nothing about the executables.
* **Later author testing on Windows:** after the consolidation run, the authors manually launched both supplied Windows release packages using their batch files. Both the TUI and GUI launched successfully and were briefly played. This confirms that the supplied release packages were runnable in the authors' Windows environment.
* **Scope of the later testing:** this was a manual check of the supplied release packages, not a repeat of the Linux consolidation procedure, a fresh Windows build of the repository, or an exhaustive compatibility test across different Windows machines and configurations. It also does not establish that every possible gameplay path or the full campaign was tested.
* The cross-builds used Ubuntu's `msvcrt`-based MinGW-w64, not the authors' MSYS2 UCRT64 toolchain.
* Release ZIPs include a `self_check` folder with the Windows test executable and a batch file, so the recipient can run the included check.

## 4. Historical claims vs. this run

| Historical claim (authors' documents) | Status |
|---|---|
| TUI Release build with GCC 16.2.0 | Not reproduced during consolidation (different compiler). A GCC 13.3 build works after one fix |
| TUI: 19 test suites pass | **Re-verified** (19/19) |
| TUI: Windows terminal smoke test | Not re-run during consolidation. A Linux pseudo-terminal equivalent passes 21/21. The supplied Windows TUI release package was launched and briefly tested by the authors afterward |
| TUI: separate classic-only build, save/load verified | **Re-verified** on Linux |
| TUI: 127 targets (full), 43 (classic) | **Matches** |
| GUI: 371 checks pass | **Re-verified** (371/371) |
| GUI: builds and runs on Windows MSYS2 UCRT64 | Not reproduced as part of the consolidation run. The supplied Windows GUI release package was launched and briefly tested by the authors afterward |
| GUI: graphical features (art, menus, DSA Inspector) | Shown working in the screenshot tour; not asserted by automated tests |

## 5. Known weaknesses and test-quality notes

* The GUI has no automated tests for rendering, menus, the Inspector or combat.
* The original Windows smoke test's layout check can pass on stale text (see the audit). The Linux driver is stricter.
* No timing, memory or performance measurements exist for either version.
* The TUI's binary search over offers is tested but not reachable from gameplay.
* The figures visible in screenshots (33 of 53 hash slots, 42 BST nodes, and so on) are from seed 42 at the start of a new game and will differ in other states.
* The later Windows checks were manual launch and brief gameplay checks. They were not exhaustive compatibility, performance, or full-campaign tests.

## 6. Reproducing this

The following commands reproduce the Linux consolidation checks. They do not reproduce the later manual Windows release-package testing.

```bash
# TUI
cmake -S TUI -B build-tui -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build-tui
ctest --test-dir build-tui --output-on-failure
python3 -m pip install pyte pillow && python3 TUI/tests/linux_pty_capture.py build-tui/genesis out-tui   # 21 checks

# GUI
cmake -S GUI -B build-gui -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build-gui
ctest --test-dir build-gui --output-on-failure
mkdir run && cp build-gui/genesis run/ && cp -r GUI/assets run/ && cd run \
  && LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1280x800x24 +extension GLX" ./genesis --selftest --seed 42

# Windows cross-builds (optional)
cmake -S TUI -B build-tui-win -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=$PWD/tools/cross/mingw-w64-x86_64.cmake && cmake --build build-tui-win
```

## 7. What a reader may and may not conclude

You **may** say:

* Both implementations build from the consolidated repository on Linux.
* The TUI passes 19 automated test suites and a 21-check scripted run of the real program in a Linux pseudo-terminal.
* The GUI passes 371 automated checks and launches and renders under a virtual display.
* Windows executables for both implementations were cross-compiled and import-checked during consolidation.
* The supplied Windows release packages for both implementations were subsequently launched and briefly tested by the authors on Windows.

You **may not** say:

* That Windows compatibility has been verified across different machines, Windows versions, or configurations.
* That the repository was freshly built and fully tested on Windows as part of the consolidation run.
* That either game was played through from beginning to end.
* That performance or game balance was comprehensively tested.
* That the original, unmodified TUI source builds with GCC 13.

## 8. Addendum: K/L save/load shortcut update (December 16, 2026)

After the consolidation run, the full-screen TUI's conflicting F5/F9 save/load shortcuts were replaced by **K** (save) and **L** (load), case-insensitive. The save path (the single `saves/genesis-terminal.genesis` slot), format 3 and v1/v2 import behavior are unchanged. This addendum is separate from the historical consolidation results above.

Checked on this Windows host (MSYS2 UCRT64 GCC 16.2.0, CMake 4.4.3, Ninja 1.13.2; Release configuration in `TUI/build`):

* Fresh Release build succeeded (127 targets).
* `ctest --test-dir TUI/build --output-on-failure` passed; `genesis_tests.exe` reports "All 19 suites passed", including new presentation/panel checks for K/L mapping, non-collision with existing commands, help text and the quit prompt.
* `python TUI/tests/windows_tui_smoke.py TUI/build/genesis.exe` passed through a real Windows pseudo-console: help listed the K/L bindings; K saved format 3 with a `catalogue` line; after a second session loaded Turn 2, moved to Turn 3 and pressed L, it restored Turn 2.
* VS Code 1.151.0 integrated terminal on Windows (isolated temporary profile and workspace, PowerShell integrated terminal, panel maximized to at least 42×20, renderer-level key events sent through the Chrome DevTools Protocol): K saved at turn 0 and at turn 1 after W; after S, L restored the turn-1 save (confirmed by a following K save); help showed `K: save | L: load | ?: help`; the quit prompt showed `Save with K first`; the save header remained `GENESIS 3` with its `catalogue` line. This exercised VS Code's keybinding layer and integrated terminal, though not a physical keyboard.

Not verified by this update: the updated `TUI/tests/linux_pty_capture.py` was not executed (no Linux environment or WSL is installed on this host); physical-keyboard use in VS Code or standalone terminals (including user keybindings/extensions), other terminals/platforms, the physical Windows console, and a long campaign save/load remain unverified. The changed help and quit-prompt screenshots (`TUI/docs/screenshots/03_help.*` and `18_quit_prompt_60x24.*`) were re-captured from the updated Windows executable using `pywinpty` with a `pyte` screen buffer.
