#!/bin/bash
# The libraries of the Linux version, into 3rdparty/linux: SDL 3, the Vulkan loader and the WMA and WMV 7 decoders of FFmpeg.
# Run it as root in Ubuntu 26.04 (WSL will do): sudo tools/linux_libraries.sh
# ponytail: they need this Ubuntu's glibc; build them on an older system to support older ones
set -e
cd "$(dirname "$0")/.."
SDL=3.4.22
FFMPEG=8.1.4
OUT=$PWD/3rdparty/linux
WORK=$(mktemp -d)
mkdir -p "$OUT/lib" "$OUT/ffmpeg"

apt-get install -y -qq --no-install-recommends build-essential cmake ninja-build pkg-config curl xz-utils libvulkan1 \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxtst-dev libwayland-dev wayland-protocols \
  libxkbcommon-dev libdecor-0-dev libdbus-1-dev libudev-dev libasound2-dev libpulse-dev libpipewire-0.3-dev libegl-dev

[ -f "$OUT/SDL3-$SDL.tar.gz" ] || curl -sfL -o "$OUT/SDL3-$SDL.tar.gz" "https://github.com/libsdl-org/SDL/releases/download/release-$SDL/SDL3-$SDL.tar.gz"
[ -f "$OUT/ffmpeg-$FFMPEG.tar.xz" ] || curl -sfL -o "$OUT/ffmpeg-$FFMPEG.tar.xz" "https://ffmpeg.org/releases/ffmpeg-$FFMPEG.tar.xz"
tar xzf "$OUT/SDL3-$SDL.tar.gz" -C "$OUT"          # its headers are used on Windows
tar xzf "$OUT/SDL3-$SDL.tar.gz" -C "$WORK"
tar xJf "$OUT/ffmpeg-$FFMPEG.tar.xz" -C "$WORK"

cmake -S "$WORK/SDL3-$SDL" -B "$WORK/sdl" -G Ninja -DCMAKE_BUILD_TYPE=Release -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF
cmake --build "$WORK/sdl"
strip -o "$OUT/lib/libSDL3.so.0" "$WORK/sdl/libSDL3.so.0"

cd "$WORK/ffmpeg-$FFMPEG"
./configure --prefix="$WORK/ffmpeg" --disable-everything --disable-autodetect --disable-programs --disable-doc --disable-avdevice --disable-avfilter \
  --disable-swscale --disable-swresample --disable-network --disable-x86asm --disable-debug --enable-demuxer=asf --enable-decoder=wmav1,wmav2,wmv1 \
  --enable-protocol=file --extra-cflags="-fno-pie -ffunction-sections" --extra-ldflags=-no-pie
make -j"$(nproc)" install
cp -r "$WORK/ffmpeg/include" "$WORK/ffmpeg/lib" COPYING.LGPLv2.1 "$OUT/ffmpeg/"

cp -L /usr/lib/x86_64-linux-gnu/libvulkan.so.1 "$OUT/lib/"
cp /usr/share/doc/libvulkan1/copyright "$OUT/lib/libvulkan-license.txt"
rm -rf "$WORK"
echo "The libraries are in $OUT"
