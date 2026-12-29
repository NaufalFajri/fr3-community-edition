# FR3 Community Edition

*Ford Racing 3* (2004) for today's computers: 64-bit, with a Vulkan renderer, widescreen, high frame rates and a native Linux version.

This is an unofficial fan project. It isn't made, endorsed or supported by Ford, Razorworks, Empire Interactive or anyone who holds rights to the game.
**It has no game files. You need your own copy of *Ford Racing 3*.** Please read [the legal part](#legal) before you use, share or build on it.

## Versions

| Version | Graphics | State |
| --- | --- | --- |
| Windows, 64-bit | Our own Vulkan renderer | Playable, without films |
| Windows, 32-bit | Direct3D 9 | Playable |
| Linux, 64-bit | The same Vulkan renderer, with SDL 3 | New: menus, races, sound, speech and music work; tested in Ubuntu 26.04 without a real graphics card, on X11 and Wayland |

Made with the files of the Czech retail version. On Linux those of the international release have been tried in a race and those of the Steam release in the
menus; they work too, without Czech and Russian, because only the Czech version has the fonts for them.

## Done

**Picture**
- A Vulkan renderer written for this game, with no translation layer in between
- Any resolution, in full screen, borderless or a window, chosen in the game's options
- Real widescreen: wider screens see more of the track, and menus, texts and the HUD keep their proportions
- Anti-aliasing (2x, 4x, 8x or supersampling) and anisotropic texture filtering up to 16x
- Finer car shadows

**Game**
- A frame rate limit up to 240 fps that doesn't speed the game up on fast screens
- The language can be changed in the options: English, French, German, Italian, Spanish, Czech or Russian, as far as your copy has the files
- No administrator rights needed

**Linux**
- A native program, no Wine
- Keyboard and mouse, sound effects, speech and music; support for controllers is written but not tested yet

## Planned

- Films (intro and menu) in both 64-bit versions
- Linux: older distributions, force feedback, tests with real graphics cards, controllers and the Steam Deck
- Sharper menu text at high resolutions
- A current zlib

No dates, and the order may change.

## Build

Everything is built on Windows, the Linux version too. You need [Python 3](https://www.python.org) and, for the scripts ending in `.sh`,
[Git for Windows](https://git-scm.com)'s Git Bash.

**First, for the 64-bit versions:** copy the contents of your installed game into `build64/run`. The build translates the game's shaders from there. Git
ignores this folder; never commit anything from it.

### Windows, 64-bit

1. Install Visual Studio with *Desktop development with C++*.
2. Install the [Vulkan SDK](https://vulkan.lunarg.com). Its installer sets `VULKAN_SDK`; open a new terminal afterwards.
3. `python tools/build64.py`

The result is `build64/fr3_de64.exe`. Copy it into the game's folder and start it there.

### Windows, 32-bit

1. In Git Bash: `sh tools/get_watcom.sh` (downloads the Watcom C/C++ 11.0c compiler from openwatcom.org)
2. `python tools/build.py`

The result is `build/fr3.exe`. Copy it into the game's folder under another name, such as `fr3_de.exe`, so that your original stays.

### Linux, 64-bit

1. Install the Vulkan SDK, as above.
2. `pip install --no-deps --target 3rdparty/zig ziglang==0.17.1` (the compiler)
3. In Ubuntu 26.04, for example in WSL, in this folder: `sudo tools/linux_libraries.sh` (builds SDL 3 and FFmpeg's WMA decoder, some 5 minutes)
4. `python tools/buildlinux.py`

The result is `buildlinux/fr3_de`. To get it onto a Linux computer:

- `python tools/buildlinux.py pack` makes `buildlinux/fr3_de-linux.tar.gz` with the program, its libraries and their licences, **without the game's files**.
  Everybody adds those from their own copy, as described below.
- `python tools/buildlinux.py packgame` makes `buildlinux/fr3_de-linux-with-game.tar.gz`, which also has the game data from `build64/run`. It is only for
  your own computers: don't share it.

### Install on Linux

1. Unpack the archive: `tar xzf fr3_de-linux.tar.gz`
2. Copy all folders of your installed game (`3DDATA`, `ANIMS`, `CONFIG` and so on) into the new folder `fr3_de-linux`. The Windows programs aren't needed.
3. Install a Vulkan driver if there is none (`mesa-vulkan-drivers` on Ubuntu).
4. In that folder: `./fr3_de`

It runs on X11 and on Wayland desktops, there through XWayland. `SDL_VIDEO_DRIVER=wayland ./fr3_de` uses Wayland directly; on GNOME the window then has no
title bar.

On NixOS start it with `./nixos.sh`, which gets SDL 3 and the Vulkan loader from Nixpkgs. I might change it to Nix Flakes in the future.

The included libraries need glibc 2.43 or newer, as in Ubuntu 26.04 (`ldd --version` shows yours). On an older system with glibc 2.29 or newer, delete
`libSDL3.so.0` and `libvulkan.so.1` from the folder and install SDL 3 and the Vulkan loader from the distribution.

## What is where

| Folder | |
| --- | --- |
| `src/modules5` | The engine: graphics, sound, input, files, user interface |
| `src/fr3` | The game: cars, physics, computer drivers, races, menus |
| `src/unnamed` | Smaller parts of both |
| `src/x64` | The Vulkan renderer and what the 64-bit Windows version needs |
| `src/linux` | The Linux version: window, input, sound, network |
| `src/zlib` | zlib 1.1.3, altered |
| `link`, `docs` | Lists of identifiers and functions of Windows and DirectX for the linker |
| `tools` | The build scripts |

## Contributing

Bug reports and pull requests are welcome. Please say which version of the game and which system you use, and attach `debug.log`. Never attach or commit
files of the game: no executables, models, textures, sounds, music, films or keys.

## Legal

**The game isn't ours.** *Ford Racing 3* was developed by Razorworks and published by Empire Interactive in 2004. The rights to the game belong to its
rights holders. Ford and the names and shapes of its cars are trademarks of the Ford Motor Company. They are named here only to say which game this is for.

**The code.** The source is based on the original game's program, and the rights to those parts stay with their holders. This project isn't affiliated with
or authorised by them. That's why the repository has no open source licence.

**No game files.** There are no models, textures, sounds, music, films, executables or keys here. Use the files of a copy you own, and don't ask for them or
share them here.

**No money.** The project is free, for keeping the game playable. It isn't for sale and takes no donations.

**For rights holders:** if you want something changed or removed, please open an issue, and it will be dealt with promptly.

**Parts by others**, under their own licences:

| | |
| --- | --- |
| [zlib](https://zlib.net) 1.1.3 by Jean-loup Gailly and Mark Adler, altered | zlib licence, see `src/zlib` |
| [SDL 3](https://libsdl.org) (Linux; not in this repository) | zlib licence |
| [FFmpeg](https://ffmpeg.org) (Linux; not in this repository) | LGPL 2.1 or later |
| [Vulkan loader](https://github.com/KhronosGroup/Vulkan-Loader) (Linux; not in this repository) | Apache 2.0 |

The software comes as it is, without any warranty. Use it at your own risk.
