#!/bin/bash
# Installs Cat Cursor, or updates it, for this user only: everything goes into ~/.local, and no
# root is needed. It is then in the application menu. uninstall.sh takes it away again.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
prefix="$HOME/.local"
bin="$prefix/bin/catcursor"

# A program that is running cannot be written over, but it can be taken off the name.
rm -f "$bin"
"$here/build.sh" "$prefix"

# It may have been built in a container: see that this system has what it needs to run.
if missing="$(ldd "$bin" | grep 'not found')"; then
    printf 'Faltam bibliotecas neste sistema:\n%s\n' "$missing" >&2
    exit 1
fi
"$bin" --icons "$prefix/share/icons/hicolor"

# Starting at login may have been switched on for a copy elsewhere: point it here.
autostart="${XDG_CONFIG_HOME:-$HOME/.config}/autostart/catcursor.desktop"
if [[ -f $autostart ]]; then
    sed -i "s|^Exec=.*|Exec=\"$(readlink -f "$bin")\"|" "$autostart"
fi
if command -v kbuildsycoca6 >/dev/null; then
    kbuildsycoca6 >/dev/null 2>&1 || true       # so that the menu shows it at once
fi

echo "Instalado. Procure por \"Cat Cursor\" no menu de aplicativos, ou rode: catcursor"
if pgrep -x catcursor >/dev/null; then
    echo "A versão anterior ainda está rodando: saia pelo ícone perto do relógio e abra de novo."
fi
