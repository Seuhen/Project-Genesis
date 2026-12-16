# Third-party notices

This repository builds one terminal application from C++17 and the standard library. Its only bundled dependency is the official FTXUI v7.0.3 source archive, vendored at `third_party/ftxui/ftxui-7.0.3-source.tar.gz` and verified by SHA-256 during configuration. The archive is checked into this repository so builds are offline and reproducible. The dependency-free classic target (`GENESIS_CLASSIC_ONLY=ON`) uses no third-party presentation library.

| Dependency | Use | Pin and license |
| --- | --- | --- |
| [FTXUI v7.0.3](https://github.com/ArthurSonzogni/FTXUI/releases/tag/v7.0.3) | Fullscreen terminal rendering, keyboard/mouse events and alternate-screen handling | Vendored [official source archive](https://github.com/ArthurSonzogni/FTXUI/releases/download/v7.0.3/source.tar.gz), SHA-256 `be506d647bf6eed2e7927f99ea080bcccff0938d9a35617756161d5b76df8b8a`; [MIT](https://github.com/ArthurSonzogni/FTXUI/blob/v7.0.3/LICENSE). |

The terminal executable links FTXUI statically. A Windows build may still need MSYS2 UCRT64 runtime DLLs such as `libgcc_s_seh-1.dll`, `libstdc++-6.dll` and `libwinpthread-1.dll`, which are not part of this repository.

## Separate Raylib sibling

The separate graphical edition (not part of this repository) is not built by this repository. It uses [Raylib 5.5](https://github.com/raysan5/raylib/releases/tag/5.5), its bundled GLFW backend and installed system fonts. Its official source archive pin is SHA-256 `aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e` under the [zlib/libpng license](https://github.com/raysan5/raylib/blob/5.5/LICENSE); GLFW is covered by its [zlib/libpng notice](https://github.com/raysan5/raylib/blob/5.5/src/external/glfw/LICENSE.md). The main terminal repository does not contain `src/gui`, Raylib sources or GUI build options.

The project's own code is released under the MIT License; see the repository's root `LICENSE`. Screenshots produced by that Raylib sibling are not distributed in this repository.

## FTXUI MIT notice

Copyright (c) 2019 Arthur Sonzogni.

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the “Software”), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

## Raylib notice

This notice applies to the separate graphical sibling, not to this repository's build.

Copyright (c) 2013-2024 Ramon Santamaria (@raysan5)

This software is provided "as-is", without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.

Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
