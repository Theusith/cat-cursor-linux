#!/bin/bash
# Removes what install.sh put in ~/.local, and gives the normal arrow back. Your settings and your
# own characters stay in ~/.config/catcursor.
set -euo pipefail
prefix="$HOME/.local"
bin="$prefix/bin/catcursor"
config="${XDG_CONFIG_HOME:-$HOME/.config}"

# It puts the arrow back as it quits.
if pkill -x -u "$USER" catcursor; then
    sleep 2
fi
if [[ -x $bin ]]; then
    "$bin" --restore-pointer
fi
rm -f "$bin" "$prefix/share/applications/catcursor.desktop" "$prefix"/share/icons/hicolor/*/apps/catcursor.png \
    "$config/autostart/catcursor.desktop"
if command -v kbuildsycoca6 >/dev/null; then
    kbuildsycoca6 >/dev/null 2>&1 || true
fi
echo "Removido. As configurações e os seus personagens ficaram em $config/catcursor."
