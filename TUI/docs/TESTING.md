# Testing and verification

Results below are for Academic Edition 2.0 on Windows on December 9, 2026. They cover the consolidated terminal edition after the approved build-output cleanup. The separate Raylib sibling was verified before extraction; see [Graphical sibling](#graphical-sibling).

| Run | Observed result |
| --- | --- |
| Clean Release terminal build, MSYS2 UCRT64 GCC 16.2.0 / CMake 4.4.3 / Ninja, `build/final-release-3` | Reconfigured from an empty directory with the vendored FTXUI v7.0.3 archive; all 127 targets built with no warnings or errors. CTest target `genesis`: **19/19 suites passed**, including the quit-wrapping, resource field-guide and save-catalogue checks. |
| Full interactive pseudo-console, `build/final-release-3/genesis.exe --seed 42` | `tests/windows_tui_smoke.py` passed. Title screen, campaign HUD (`Talk to Mira`, 30 coins), help, DSA Inspector opened with both **X** and **F2**, regional map, inventory, recipe journal, stepping beside Mira, market buy/sell (30 → 22 → 24 coins), dialogue, gathering Chamomile, journal **Tab** field guide with glyph/harvest/regrowth detail, F5 save version 3 with a `catalogue` line, wide/compact/minimum resizing, quit text visible at 120×35 and 60×24, quit cancellation, confirmed quit, relaunch with Continue and F9 reload with the field guide preserved all succeeded. |
| Classic-only Release build, `build/final-classic`, `GENESIS_CLASSIC_ONLY=ON` | Reconfigured from an empty directory; built without FTXUI and without warnings; **19/19 suites passed**. Redirected seed-42 sequence `R,w,e,e,I,.,H,Q` exited 0. |
| Full build classic path, `build/final-release-3/genesis.exe --classic --seed 42` | The same redirected sequence exited 0, confirming the shared engine and fallback command. |
| Pre-consolidation Windows Clang 22.1.8 Debug UBSan trap build | **19/19 suites passed** before the terminal consolidation. The installed Windows Clang lacks the ASan runtime needed to link. |

## One test target

`genesis_tests` links every suite and runs them in order. CTest registers it once as `genesis`. The 19 suites are:

- Manual DSA: singly linked list, `Array2D`, stack, circular queue, undirected graph, BFS, binary search tree, linear-probing hash table.
- Engine: game logic, world navigation, resources and world events, recipe registry, crafting and discovery.
- Presentation: terminal-independent layout/input/tile rules, and interactive panels. The panel suite also covers adventure-mode market open/refusal, buy/sell without a turn, contract failure, regional map, Inspector, dialogue, wrapped quit and panel text, the resource field guide, and the journal ↔ field guide **Tab** transition.
- Integration: academic gameplay on seeds `0`, `42` and `4294967295`; local persistence including invalid files and v1/v2 import; economy pricing, stock, contracts, sorting/searching and save version 3 with the optional resource-catalogue line; the five-region adventure, all four chapters, gated equipment, cross-region regrowth and mid-ruins save/continue.

## Reproduction

From the repository root:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
.\build\genesis.exe --seed 42
```

The interactive smoke test is optional and needs `pywinpty`:

```powershell
python -m pip install pywinpty
python tests/windows_tui_smoke.py build/genesis.exe
```

It launches a real pseudo-console, isolates saves under `build/tui-smoke/`, writes `terminal.log`, and never touches `saves/` in the repository root. The current script also gathers one adjacent resource, opens the journal's field guide, asserts the save's `catalogue` line and checks that the quit text wraps at narrow and wide sizes.

Classic fallback:

```powershell
cmake -S . -B build/classic -G Ninja -DCMAKE_BUILD_TYPE=Release -DGENESIS_CLASSIC_ONLY=ON
cmake --build build/classic --parallel
ctest --test-dir build/classic --output-on-failure
@('R','w','e','e','I','.','H','Q') | & .\build\classic\genesis.exe --classic --seed 42
```

## Graphical sibling

The separate frozen Raylib edition (outside this repository) was configured and built in its own `build/verify` directory with MSYS2 UCRT64. It passed **17/17** graphical and engine suites, and `genesis_gui.exe --seed 42` ran for four seconds without early exit before being stopped. The main terminal repository no longer contains `src/gui`, the GUI geometry suite or `GENESIS_BUILD_GUI`. Screenshots under `docs/screenshots/academic2/` are from that edition.

## Verification limits

- Automated gameplay does not establish first-time enjoyment, difficulty balance or the target 30–60 minute duration. Edition 1.0's reported human playthrough covered more than 925 turns. A human 2.0 session confirmed first playability and surfaced the quit-prompt overflow; the wrapping fix is verified, but no measured pacing result has been recorded.
- The pseudo-console confirms rendered text and key handling, not physical keyboard, mouse, font coverage or appearance on every terminal. Manual Windows Terminal play remains recommended.
- No independent reviewer has rebuilt the consolidated terminal edition or inspected the field-guide persistence and market code.
- Allocation-failure injection exists for crafting. Merchant allocation-failure paths were not independently fault-injected.
- Save v3 was verified through the in-game F5/F9 sequence and the persistence suite, including v1/v2 import. A separate long campaign save was not replayed after consolidation.
- The terminal edition was not tested on Linux or macOS in this pass.
- The zero-warning result refers to the Release configuration and warning flags enabled by this project's GCC build. It is not a claim about every compiler or every optional warning.


---

## Consolidation addendum (December 2026) — fresh verification

These are **new results from this consolidation run**, separate from the historical results above. Environment: Ubuntu 24.04 Linux, GCC 13.3.0, CMake 4.5.1, Ninja 1.13. Built from the consolidated layout.

| Check | Result |
| --- | --- |
| Full build (FTXUI from the vendored archive, offline) | Success, 127 targets, after a three-line portability change (`state = {};` → `PanelState{}`; GCC 13 rejected the original, the authors used GCC 16.2). `-Wall -Wextra -Wpedantic`: 0 warnings in the Windows cross build |
| `ctest` / `genesis_tests` | **19 of 19 suites passed** |
| Classic-only build (`-DGENESIS_CLASSIC_ONLY=ON`) | Success, 43 targets, 0 warnings, tests pass |
| Classic run, redirected input, seed 42 | Ran to completion, exit 0 |
| Interactive full-screen run via pseudo-terminal (`tests/linux_pty_capture.py`) | **21 of 21 checks passed**: title, HUD, help, Inspector (X and F2), map, inventory, journal, market buy (30→22) and sell (22→24), dialogue, gathering, field guide, F5 save (format 3, turn and coins verified in the file), 60×24 compact layout, quit prompt, 30×12 too-small message, Continue (24 coins), F9, clean exit status 0 |
| Windows cross-compile (MinGW-w64 GCC 13, static runtime) | Success, 127 targets, 0 warnings; imports only KERNEL32.dll and msvcrt.dll. **Not executed**: no Windows host, and Wine would not start in the sandbox |

**Test-quality note.** In `tests/windows_tui_smoke.py`, `wait_for` searches all output accumulated since the session started. Its check for the word "Wayfarer" after shrinking to 60×24 can therefore be satisfied by text drawn earlier at full width. "Wayfarer" is the title of the wide-layout sidebar only. The Linux driver checks the live screen instead and asserts the sidebar is absent in compact mode. The Windows script was left unchanged.

**Still unverified:** manual play, pacing, the Windows UCRT64 build on a real Windows host, and the physical Windows console.
