Ford Racing 3 (fr3-de) for Linux, 64-bit, with its own Vulkan renderer

You need
  - your own copy of Ford Racing 3, installed on Windows
  - 64-bit Linux with glibc 2.43 or newer (Ubuntu 26.04); see "Older systems" below
  - a Vulkan driver. If the game says it can't start Vulkan, on Ubuntu:
        sudo apt install mesa-vulkan-drivers

Start
  Unpack the archive. If there is no folder 3DDATA in it, copy all folders of your installed game (3DDATA, ANIMS, CONFIG and so on) into it.
  Open a terminal in the folder and type
        ./fr3_de
  Copy it to the computer's own disk first: shared folders and USB sticks often can't run programs.

Settings
  Resolution, window or full screen, frame rate, antialiasing and texture filtering are in the game's display options.
  If the picture doesn't work, delete display.txt and the game starts with its defaults.

Wayland
  The game uses XWayland there. To use Wayland directly:
        SDL_VIDEO_DRIVER=wayland ./fr3_de
  On GNOME the window then has no title bar.

NixOS
  Start it with
        ./nixos.sh
  The first start downloads SDL 3 and the Vulkan loader from Nixpkgs. It needs a <nixpkgs> channel or registry entry, as NixOS has by default.

Older systems (the game says that GLIBC_2.43 is not found)
  Delete libSDL3.so.0 and libvulkan.so.1 from this folder and install your distribution's packages of SDL 3 and the Vulkan loader.

In a virtual machine
  There is usually no real Vulkan there and the processor draws the picture: use a small window without antialiasing.

Not done yet
  Films are skipped, controllers have no force feedback.

If it crashes
  Send linuxcrash.log and debug.log from this folder.

Libraries
  SDL 3 (zlib licence), the Vulkan loader (Apache 2.0) and a part of FFmpeg 8.1.4 (LGPL 2.1 or later, built into the game). Their licences are in
  the folder licenses.
