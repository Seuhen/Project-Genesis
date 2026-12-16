# Build guide

The two implementations are **independent CMake projects**. There is deliberately no top-level `CMakeLists.txt`. Build each from its own source directory, but run the commands below from the **repository root** (`Project_Genesis/`).

The instructions below use Windows with MSYS2 UCRT64, the setup used by the authors. Linux instructions are included afterwards.

| | TUI | GUI |
|---|---|---|
| CMake minimum | 3.20 | 3.16 |
| C++ standard | 17 | 17 |
| Third-party code | FTXUI 7.0.3, included in the repository | Raylib 5.5, downloaded during the first game build |
| Network needed to configure/build | No | Yes, unless Raylib is already installed |
| Runtime assets | None | `GUI/assets/fonts/` (copied by CMake) |

---

## Windows (MSYS2 UCRT64)

### 1. Install the tools

Install [MSYS2](https://www.msys2.org/) and open the **MSYS2 UCRT64** terminal. Update the package database, then install the compiler and build tools:

```bash
pacman -Syu
```

If MSYS2 asks you to close the terminal, close it, reopen **MSYS2 UCRT64**, and run the update command again. Then install:

```bash
pacman -S --needed base-devel mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja git
```

Make sure you run CMake commands from the MSYS2 UCRT64 terminal, where the compiler and build tools are available on `PATH`.

### 2. Build and run the TUI

Run these commands from the repository root:

```bash
cmake -S TUI -B TUI/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build TUI/build --parallel
ctest --test-dir TUI/build --output-on-failure
./TUI/build/genesis.exe --seed 42
```

The TUI uses the included FTXUI 7.0.3 source archive, so no network connection is needed for this build. Run it in a real terminal such as the MSYS2 UCRT64 terminal, Windows Terminal, or the VS Code integrated terminal. The full-screen interface needs an interactive terminal; it does not work with redirected input.

### 3. Build and run the GUI

Run these commands from the repository root:

```bash
cmake -S GUI -B GUI/build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build GUI/build --parallel
ctest --test-dir GUI/build --output-on-failure
./GUI/build/genesis.exe
```

The first game build downloads Raylib 5.5 from GitHub, so an internet connection and Git are needed. The game opens in its own graphical window. Its Windows executable may also open a console window.

---

## Linux

Install a C++17 compiler, CMake, Ninja and Git. The GUI also needs the usual OpenGL and X11 development libraries for your distribution. On Ubuntu, for example:

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build git libgl1-mesa-dev libx11-dev libxrandr-dev libxi-dev libxcursor-dev libxinerama-dev
```

Run the following commands from the repository root.

### TUI

```bash
cmake -S TUI -B TUI/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build TUI/build --parallel
ctest --test-dir TUI/build --output-on-failure
./TUI/build/genesis --seed 42
```

### GUI

```bash
cmake -S GUI -B GUI/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build GUI/build --parallel
ctest --test-dir GUI/build --output-on-failure
./GUI/build/genesis
```

The first GUI build downloads Raylib 5.5 from GitHub. If you need to build offline, install Raylib 5.0 or newer so that CMake can find it on your system.

---

## Troubleshooting

| Symptom | Likely cause / solution |
|---|---|
| TUI configure says the FTXUI archive is missing | Check that `TUI/third_party/ftxui/ftxui-7.0.3-source.tar.gz` is present in the cloned repository. |
| GUI configure fails while fetching Raylib | Check your internet connection and Git installation, or install Raylib 5.0 or newer on your system. |
| GUI window opens but text is missing | Make sure the `assets/fonts/` folder is present beside the executable. CMake normally copies it during the build. |
| TUI shows "Resize to at least…" | Enlarge the terminal. The full-screen interface needs a terminal of approximately 60×24 characters or larger. |
| TUI does not behave correctly in a terminal | Run it in an interactive terminal, not with redirected input. |

For controls and gameplay instructions, see [TUI/README.md](../TUI/README.md) and [GUI/README.md](../GUI/README.md). For the project's testing history and verification limits, see [../FINAL_VERIFICATION.md](../FINAL_VERIFICATION.md).
