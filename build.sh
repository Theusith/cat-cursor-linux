#!/bin/bash
# Builds linux/build/catcursor, and with a folder as argument installs into it (see install.sh).
# The compiler lives in a distrobox, for systems that can't be changed
# (Bazzite, Silverblue). Make it once, with the same Fedora version as the computer:
#
#   distrobox create --name catcursor-dev --image registry.fedoraproject.org/fedora-toolbox:45
#   distrobox enter catcursor-dev -- sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtmultimedia-devel layer-shell-qt-devel wayland-devel wayland-protocols-devel
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
# Without that container, the compiler is taken to be on the system itself.
if [[ ! -f /run/.containerenv ]] && command -v distrobox >/dev/null && distrobox list | grep -w catcursor-dev >/dev/null; then
    exec distrobox enter --no-tty catcursor-dev -- "$here/build.sh" "$@"
fi
cmake -S "$here" -B "$here/build" -G Ninja -DCMAKE_BUILD_TYPE=Release ${1:+-DCMAKE_INSTALL_PREFIX="$1"}
cmake --build "$here/build"
if [[ -n ${1:-} ]]; then
    cmake --install "$here/build"
fi
