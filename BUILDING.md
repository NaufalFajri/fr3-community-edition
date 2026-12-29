# Building

Everything is built on Windows, the Linux version too. You need [Python 3](https://www.python.org) and, for the scripts ending in `.sh`,
[Git for Windows](https://git-scm.com)'s Git Bash.

**First, for the 64-bit versions:** copy the contents of your installed game into `build64/run`. The build translates the game's shaders from there. Git
ignores this folder; never commit anything from it.

## Windows, 64-bit

1. Install Visual Studio with *Desktop development with C++*.
2. Install the [Vulkan SDK](https://vulkan.lunarg.com). Its installer sets `VULKAN_SDK`; open a new terminal afterwards.
3. `python tools/build64.py`

The result is `build64/fr3_de64.exe`.

## Windows, 32-bit

1. In Git Bash: `sh tools/get_watcom.sh` (downloads the Watcom C/C++ 11.0c compiler from openwatcom.org)
2. `python tools/build.py`

The result is `build/fr3.exe`.

## Linux, 64-bit

1. Install the Vulkan SDK, as above.
2. `pip install --no-deps --target 3rdparty/zig ziglang==0.17.1` (the compiler)
3. In Ubuntu 26.04, for example in WSL, in this folder: `sudo tools/linux_libraries.sh` (builds SDL 3 and FFmpeg's decoders for the music and the films, some 5 minutes)
4. `python tools/buildlinux.py`

The result is the folder `buildlinux/fr3_de-linux` with the program, its libraries and their licences. [How to play](README.md#linux) says how to go on.

## What is where

| Folder | |
| --- | --- |
| `src/modules5` | The engine: graphics, sound, input, files, user interface |
| `src/fr3` | The game: cars, physics, computer drivers, races, menus |
| `src/unnamed` | Smaller parts of both |
| `src/x64` | The Vulkan renderer and what the 64-bit Windows version needs |
| `src/linux` | The Linux version: window, input, sound, films, network |
| `src/zlib` | zlib 1.1.3, altered |
| `link`, `docs` | Lists of identifiers and functions of Windows and DirectX for the linker |
| `tools` | The build scripts |
