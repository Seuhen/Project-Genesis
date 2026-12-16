# Optional helper: cross-compile either Genesis implementation for 64-bit Windows
# from Linux with MinGW-w64 (Ubuntu package g++-mingw-w64-x86-64-posix).
#
#   cmake -S TUI -B build/win -G Ninja -DCMAKE_BUILD_TYPE=Release \
#         -DCMAKE_TOOLCHAIN_FILE=tools/cross/mingw-w64-x86_64.cmake
#
# This file is not used by the normal Windows (MSYS2) or Linux builds and neither
# project's CMakeLists.txt refers to it. The resulting executables use the msvcrt
# runtime of Ubuntu's MinGW-w64, whereas the MSYS2 UCRT64 builds described in the
# project READMEs use UCRT.
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER   x86_64-w64-mingw32-gcc-posix)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++-posix)
set(CMAKE_RC_COMPILER  x86_64-w64-mingw32-windres)
set(CMAKE_FIND_ROOT_PATH /usr/x86_64-w64-mingw32)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
# Link the C++ runtime and winpthread statically so no MinGW DLLs have to ship.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static -static-libgcc -static-libstdc++")
