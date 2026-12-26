#!/bin/bash
# Builds linux/build/catcursor. The compiler lives in a distrobox, for systems that can't be changed
# (Bazzite, Silverblue). Make it once, with the same Fedora version as the computer:
#
#   distrobox create --name catcursor-dev --image registry.fedoraproject.org/fedora-toolbox:45
#   distrobox enter catcursor-dev -- sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtmultimedia-devel layer-shell-qt-devel wayland-devel wayland-protocols-devel
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
if [[ ! -f /run/.containerenv ]]; then
    exec distrobox enter --no-tty catcursor-dev -- "$here/build.sh"
fi
cmake -S "$here" -B "$here/build" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$here/build"
