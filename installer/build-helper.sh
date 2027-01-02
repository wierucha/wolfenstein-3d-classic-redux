#!/bin/bash
# Builds the helper of the Steam Deck installer on Linux: build-helper.sh BUILDFOLDER
# It is the code of the port that the Windows installer uses too, without a window and without any other libraries.
set -e
source=$(cd "$(dirname "$0")/.." && pwd)
off=()
for option in X11 WAYLAND GPU CAMERA HAPTIC HIDAPI POWER SENSOR OPENGL OPENGLES VULKAN KMSDRM PIPEWIRE PULSEAUDIO ALSA JACK \
              SNDIO OSS DBUS IBUS LIBUDEV SYSTEM_ICONV LIBICONV; do
    off+=("-DSDL_$option=OFF")
done
cmake -S "$source" -B "$1" -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel -DDECK_HELPER=ON -DBINARY=wolf3dport-helper \
    -DSDL_UNIX_CONSOLE_BUILD=ON "${off[@]}" "${@:2}"
cmake --build "$1"
