Ford Racing 3 (fr3-de) for Linux, 64-bit, with its own Vulkan renderer

You need
  - 64-bit Linux with glibc 2.43 or newer (Ubuntu 26.04)
  - a Vulkan driver. If the game says it can't start Vulkan, on Ubuntu:
        sudo apt install mesa-vulkan-drivers

Start
  Unpack the archive, open a terminal in the folder and type
        ./fr3_de
  Copy it to the computer's own disk first: shared folders and USB sticks often can't run programs.

Settings
  Resolution, window or full screen, frame rate, antialiasing and texture filtering are in the game's display options.
  If the picture doesn't work, delete display.txt and the game starts with its defaults.

In a virtual machine
  There is usually no real Vulkan there and the processor draws the picture: use a small window without antialiasing.

Not done yet
  Films are skipped, controllers have no force feedback.

If it crashes
  Send linuxcrash.log and debug.log from this folder.

Libraries
  SDL 3 (zlib licence), the Vulkan loader (Apache 2.0) and a part of FFmpeg 8.1.4 (LGPL 2.1 or later, built into the game). Their licences are in
  the folder licenses.
