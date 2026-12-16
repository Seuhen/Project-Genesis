# Build guide

The two implementations are **independent CMake projects**. There is deliberately no top-level `CMakeLists.txt`. Build each from its own directory, with its own build folder, and do not assume that a compiler, generator or build directory that works for one will work for the other.

| | TUI | GUI |
|---|---|---|
| CMake minimum | 3.20 | 3.16 |
| C++ standard | 17 | 17 |
| Third-party code | FTXUI 7.0.3, vendored archive, offline | Raylib ≥ 5.0 installed, or 5.5 fetched from GitHub |
| Network at configure time | **Not needed** | **Needed the first time**, unless Raylib is installed (or you build tests only) |
| Warnings flags | `-Wall -Wextra -Wpedantic` on | None set |
| Runtime assets | None | `assets/fonts/` next to the executable (copied by CMake) |
| Executables | `genesis`, `genesis_tests` | `genesis`, `genesis_tests` |
| CTest name | `genesis` (runs all 19 suites) | `genesis_tests` (371 checks) |

What was actually run during consolidation is in [../FINAL_VERIFICATION.md](../FINAL_VERIFICATION.md): Ubuntu 24.04, GCC 13.3, CMake 4.5.1, Ninja 1.13, plus a MinGW-w64 GCC 13 cross-compile. **A native Windows build was not run here.** The Windows instructions below are the authors' own and were not re-verified.

---

## TUI

### Linux (verified)

```bash
cd TUI
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure      # expect: 100% tests passed (19 suites)
./build/genesis --seed 42                        # in a real terminal, ≥ 60×24
```

The first build compiles FTXUI from `third_party/ftxui/ftxui-7.0.3-source.tar.gz`; CMake checks its SHA-256 and stops with a clear message if the archive is missing. A full build is 127 targets and took about 1.5 minutes on one core.

### Windows, MSYS2 UCRT64 (authors' route; not re-run)

Install MSYS2 UCRT64 GCC, CMake and Ninja, then, with UCRT64 tools on `PATH`:

```powershell
cd TUI
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
.\build\genesis.exe --seed 42
```

The authors' recorded toolchain is GCC 16.2.0 with CMake 4.4.3. Use **Windows Terminal or another real console**; the full-screen edition does not run with redirected input.

### Classic-only build (no FTXUI at all) (verified on Linux)

```bash
cmake -S . -B build-classic -G Ninja -DCMAKE_BUILD_TYPE=Release -DGENESIS_CLASSIC_ONLY=ON
cmake --build build-classic          # 43 targets
ctest --test-dir build-classic --output-on-failure
printf 'R\nw\ne\ne\nI\n.\nH\nQ\n' | ./build-classic/genesis --classic --seed 42
```

### Compiler note

With **GCC 13**, the original `src/tui/panels.cpp` and `src/tui/main.cpp` failed to compile (`state = {};` on `PanelState` was rejected). Three statements were changed to `PanelState{}` in this repository (same meaning). The authors' GCC 16.2 accepted the original form; compilers between 13 and 16 were not tested.

### Runtime requirements

None beyond a terminal. The Linux binary needs only the system C++ runtime; the cross-built Windows binary is statically linked and imports `KERNEL32.dll` and `msvcrt.dll` only. Saves are written to `saves/genesis-terminal.genesis` relative to the **current directory**.

---

## GUI

### Linux (verified)

```bash
sudo apt install build-essential cmake git libgl1-mesa-dev libx11-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev
cd GUI
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release     # downloads Raylib 5.5 from GitHub on first run
cmake --build build
ctest --test-dir build --output-on-failure                  # expect: 371 checks
./build/genesis
```

A full build is 43 targets and took about one minute on one core.

### Windows, MSYS2 UCRT64 (authors' route; not re-run)

```bash
pacman -S --needed base-devel mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake git
cd GUI
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/genesis.exe
```

### Tests without Raylib or network (verified)

```bash
cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Release -DGENESIS_BUILD_GAME=OFF
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

### Offline builds of the game

Raylib is fetched with `FetchContent` (Git, tag `5.5`). If you have no network, install Raylib 5.0 or newer so `find_package(raylib)` succeeds. There is no vendored copy of Raylib in this repository.

### Runtime requirements

* `assets/fonts/` (two fonts and their OFL licence files) must sit next to the executable. CMake copies them after each build. The game also tries `../assets/fonts/` and `../../assets/fonts/`.
* A working OpenGL 3.3 driver.
* `saves/` and `genesis_settings.cfg` are created in the **current directory**.
* The Windows executable is a console-subsystem program, so a console window opens beside the game.

---

## Cross-compiling for Windows from Linux (optional, both)

`tools/cross/mingw-w64-x86_64.cmake` is a helper toolchain file. It is not referenced by either project and does not affect normal builds.

```bash
sudo apt install g++-mingw-w64-x86-64-posix
cmake -S TUI -B build-tui-win -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=$PWD/tools/cross/mingw-w64-x86_64.cmake
cmake --build build-tui-win
cmake -S GUI -B build-gui-win -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=$PWD/tools/cross/mingw-w64-x86_64.cmake
cmake --build build-gui-win
```

These produced `genesis.exe` and `genesis_tests.exe` for each project with no warnings in project code. They link the C++ runtime statically and use Ubuntu's `msvcrt`-based MinGW-w64, not UCRT, so they differ slightly from the authors' MSYS2 UCRT64 builds. The resulting executables could **not** be run in the verification environment.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| TUI configure says the vendored FTXUI archive is missing | `TUI/third_party/ftxui/ftxui-7.0.3-source.tar.gz` was not copied. Restore it or use `-DGENESIS_CLASSIC_ONLY=ON` |
| GUI configure fails while fetching Raylib | No network or no Git. Install Raylib ≥ 5.0, or use `-DGENESIS_BUILD_GAME=OFF` for tests only |
| GUI window opens but text is missing | `assets/fonts/` not next to the executable or the current directory |
| TUI shows "Resize to at least…" | The terminal is smaller than the minimum (about 60×24 works; 30×12 shows this message) |
| `error: no match for 'operator='` on `PanelState` | Original source with GCC 13 (tested: fails; the authors' GCC 16.2 passes; versions in between were not tested). Use this repository's version |
