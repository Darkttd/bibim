# Bibim

[한국어](README.ko.md)

Bibim is a 2D game engine written in C++, originally developed by Halak Shin (2010–2014).
It targets Windows (Direct3D 9) and Android / iOS (OpenGL ES 2.0), and comes with C# tools
for asset processing and debugging.

## Platforms

| Platform | Renderer | Build files | Status |
|---|---|---|---|
| Windows | Direct3D 9 | `build/vs2019` (Visual Studio 2019) | Main platform |
| Android | OpenGL ES 2.0 | `build/eclipse` (Java side only; native build files are not in this repository) | Previously supported |
| iOS | OpenGL ES 2.0 | `build/xcode6` | Previously supported |
| Linux | OpenGL ES 2.0 | – | Port in progress |
| Web | OpenGL ES 2.0 (WebGL 1) | – | Port in progress |

## Features

| Area | Modules (`src/`) |
|---|---|
| Core | `Foundation` (math, strings, reflection), `Module` (service tree), `Component`, `Time` (timelines), `Threading`, `Diagnostics` |
| Graphics | `Graphics` (Direct3D 9 / OpenGL ES 2.0), `GFX` (particles), `Typography` (FreeType fonts), `Animation` (sprites, easing) |
| UI | `UI` (widgets, layout, events, effects) |
| Gameplay | `Gameplay`, `Collision2D` |
| Scripting | Lua 5.2 via lua_tinker, plus Bibim's own `Scripting` VM |
| I/O | `Asset` (local files, MPQ archives, network asset server), `FileSystem`, `IO`, `Net` |
| Platform | `Framework` (game loop, window), `Input` (keyboard, mouse, IME), `Audio` |

## Repository layout

| Path | Contents |
|---|---|
| `include/Bibim/` | Public headers |
| `src/` | Engine sources, one directory per module |
| `extlibs/` | Bundled third-party libraries; some are git submodules |
| `build/` | IDE projects per toolchain, and `Doxyfile` |
| `lib/` | Build output and the property sheets that game projects import |
| `tools/` | C# tools (`Bibim.Toolkit`, `Bibim.Baaaaaab`) |
| `bin/` | Prebuilt tools |
| `docs/` | Notes |

Some libraries in `extlibs/` are git submodules pinned to upstream release tags. Clone with
`git clone --recursive`, or run `git submodule update --init` in an existing clone.

## Building on Windows

Requirements:

- Visual Studio (the instructions below use the VS2019 solution)
- Legacy DirectX SDK (June 2010) — the projects read `$(DXSDK_DIR)`, which its installer sets

Steps:

1. Run `BIBIM_DIR.bat` in the repository root once. It sets the `BIBIM_DIR` environment variable
   to this directory. Restart Visual Studio afterwards.
2. Open `build/vs2019/Bibim.sln` and build the Win32 `Debug` and/or `Release` configuration.
   The engine and the bundled libraries are written to `lib/vs2019/Win32/<Configuration>/`.
3. In your game project, import the property sheet `lib/vs2019/Win32/<Configuration>/Bibim.props`.
   It adds the include directories, library directories and libraries the engine needs.

`publish.py` regenerates those property sheets, the single-file source `src/Bibim.cpp` and
`include/Bibim/All.h`. Run it after adding source files or changing dependencies.

## Building with CMake (Linux, MinGW-w64, web)

The root `CMakeLists.txt` builds the engine and its unit tests on Linux, and for 64-bit Windows with
MinGW-w64 GCC. The Visual Studio build above is separate and unchanged. Use a build directory other
than `build/`, which holds the IDE projects.

On Linux (CMake 3.16+, GCC, SDL3 3.4+ and the OpenGL ES 2.0/EGL headers):

```
cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-linux
ctest --test-dir build-linux
```

For Windows, cross-compiled on Linux with MinGW-w64 (`mingw-w64-gcc` on Arch,
`g++-mingw-w64-x86-64` on Debian/Ubuntu). When Wine is installed, `ctest` runs the tests with it:

```
cmake -S . -B build-mingw -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake
cmake --build build-mingw
ctest --test-dir build-mingw
```

On Windows, build natively with MSYS2. Install the tools from an MSYS2 UCRT64 shell, then run the same
commands there without the toolchain file. `ctest` runs the tests directly:

```
pacman -S --needed git mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
cmake -S . -B build-mingw -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-mingw
ctest --test-dir build-mingw
```

The `GameTests` entry runs games that draw with Direct3D 9, so it needs a desktop (for Wine on a Linux
machine with no display, run `ctest` under `xvfb-run`). Where there is none, as over SSH on Windows, skip it
with `ctest -LE display`. The executables
link the MinGW runtime statically, so they need no MinGW DLLs.

For the web, with Emscripten (emsdk 7.0.5, after `source emsdk_env.sh`). `ctest` runs the tests with Node:

```
emcmake cmake -S . -B build-web -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-web
ctest --test-dir build-web
```

The web runs the platform-independent tests, except the ones that play audio.

`CMakePresets.json` (CMake 3.21+) holds the same builds: `debug` and `release` for the host (Linux,
macOS, MSYS2 UCRT64), `mingw-debug` and `mingw-release` for the Linux cross-compile, and `web-debug` and
`web-release` for Emscripten. Each builds in `build-<preset>`:

```
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

## Tools

Prebuilt tools are in `bin/`; their sources are in `tools/` (`tools/Bibim.Toolkit.sln`).
The sources target .NET Framework 4.8, which Windows 11 and Windows 10 version 1903 or later include. The
prebuilt tools in `bin/` were built for .NET Framework 4.0 and have not been rebuilt yet.

- **Bibim.Toolkit** — asset pipeline library (converts source assets into Bibim's `.ab` format).
- **Bibim.Baaaaaab** — desktop tool with a console, a UI inspector and an asset server.

Debug builds on Windows ask the asset server on localhost for each asset first and fall back to local
files. Start the server when you want the game to receive assets from their source files:

```
bin\Bibim.Baaaaaab.exe console /class:AssetServer
```

### Running the console programs on Linux (Mono)

`Bibim.Baaaaaab.Cli` runs the same console programs as `Bibim.Baaaaaab.exe console` without WPF, so it
also works on Linux with Mono. Each line on standard input is sent to the running program as a command
(for example `exit`). Closing standard input, or pressing Ctrl+C when it runs in a terminal, stops it the same
way as closing the window; a second Ctrl+C stops it immediately. Because closing standard input stops it, a
server started without a terminal (for example with `< /dev/null`, `nohup` or systemd) exits right away;
keep standard input open instead, for example `tail -f /dev/null | mono ...`.

```
xbuild /p:Configuration=Release tools/Bibim.Baaaaaab.Cli/Bibim.Baaaaaab.Cli.csproj
cd bin
mono ../tools/Bibim.Baaaaaab.Cli/bin/x86/Release/Bibim.Baaaaaab.Cli.exe console /class:AssetServer
```

CI builds the CLI this way on Ubuntu (`mono-devel`) and runs `.github/scripts/tools-smoke.sh`, which you can also
run locally after building. It also runs the unit tests in `tools/Bibim.Toolkit.Tests` (NUnitLite, so the test
executable runs itself; the texture tests need libgdiplus and FreeImage):

```
xbuild /p:Configuration=Release tools/Bibim.Toolkit.Tests/Bibim.Toolkit.Tests.csproj
mono tools/Bibim.Toolkit.Tests/bin/x86/Release/Bibim.Toolkit.Tests.exe --noresult
```

Mono's `xbuild` warns that its toolset does not support `v4.8`, but it builds against Mono's 4.8 reference
assemblies (`/usr/lib/mono/4.8-api`). Run it from `bin/` so that it loads `bin/Plugin/*.dll`, like the
Windows tool. Texture cooking needs the native FreeImage library (`freeimage` from the AUR on Arch,
`libfreeimage3` on Debian/Ubuntu); `tools/References/FreeImageNET.dll.config` maps it to
`libfreeimage.so.3`. Lua scripts are compiled with `bin/Plugin/luac52`, a 32-bit `luac` that
`tools/build-luac32.sh` builds from the bundled Lua (it needs `lib32-glibc` on Arch, `gcc-multilib` on
Debian/Ubuntu); it writes the same bytecode as the Windows `luac52.exe`. Some recipes do not work on Linux
yet (for example HLSL compilation); see [#27](https://github.com/Darkttd/bibim/issues/27).

## Projects using Bibim

- [Maple](https://github.com/Darkttd/Maple) — *Moemoe Nemologic*, a picross puzzle game

## Source conventions

- **Platform-specific code** lives in files named with a suffix, for example `GameFramework.Windows.cpp`,
  `GraphicsDevice.GLES2.cpp` or `Thread.Unix.cpp`. Each file is guarded by the matching
  `BIBIM_PLATFORM_*` / `BIBIM_USE_*` macro from `include/Bibim/Config.h`.
- **Line endings**: text files use LF, except `.bat`, `.cmd` and `.sln` files, which use CRLF.
  `.gitattributes` applies this on commit and checkout on every OS, whatever `core.autocrlf` is set to.
  Do not reformat whole files.
- **Final newline**: every text file ends with a newline (LF, or CRLF in the files above). CI checks this
  with `.github/scripts/check-final-newline.sh`, skipping `extlibs/`, `tools/References/` and `bin/`.
- **Encoding**: text files are UTF-8 *without* BOM. Without a BOM, MSVC reads a file in the system code
  page unless told otherwise, so `build/vs2019/Bibim.vcxproj` and the `Bibim.props` property sheets that
  game projects import pass `/utf-8`, and the C# projects in `tools/` set `<CodePage>65001</CodePage>`.
  `.editorconfig` sets `charset = utf-8` so that editors do not add a BOM. CI checks this with
  `.github/scripts/check-encoding.sh`, skipping `extlibs/`, `tools/References/` and `bin/`; Visual Studio
  adds a BOM when it saves `.sln` and project files, so remove it before committing.
- **No tabs**: sources in `src/` and `include/` use spaces only, 4 per indent level. This includes
  preprocessor indentation after `#` (`#    define`) and alignment in the middle of a line. CI checks this
  with `.github/scripts/check-no-tabs.sh`, skipping the Lua and LuaTinker headers copied into `include/`
  (`lua.h`, `luaconf.h`, `lauxlib.h`, `lualib.h`, `lua_tinker.h`).
- **Line length**: C/C++ lines in `src/`, `include/` and `tests/` are at most 120 characters, counted in
  characters, not bytes, with tab stops every 4 columns. CI checks only the lines a pull request adds or
  changes, with `.github/scripts/check-line-length.py`, skipping the Lua and LuaTinker headers; existing longer
  lines stay until they are changed. You can also run it locally; without an argument it compares with the
  merge base of `HEAD` and `origin/master`.
- **Language of new code**: new code and comments are written in English (the Latin alphabet) only.
  Existing Korean comments are kept as they are. The only exception is code that handles non-alphabet
  text (Korean, Japanese and so on) and its tests, for example test strings for fonts or text input.
- **Includes**: engine headers are included with angle brackets, `#include <Bibim/...>`, in sources and
  tests alike. Test-only headers under `tests/` use double quotes and a path relative to `tests/`, for
  example `#include "Platform/OffscreenVideo.h"`, never `../`. Existing quote includes stay: the generated
  `include/Bibim/All.h` and `src/Bibim.cpp`, the copied Lua headers, and `"AudioBridge-ObjectiveC.h"`.

## License

Bibim is being placed under the MIT License, as agreed with the original author. The pull request that
adds the `LICENSE` file is in progress upstream: [halak/bibim#2](https://github.com/halak/bibim/pull/2).

The third-party libraries in `extlibs/` keep their own licenses; see `LICENSE-BUNDLE`.
