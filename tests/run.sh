#!/bin/bash
# Checks how mouse buttons and the wheel are read. Given a copy of the original project, it also
# checks the port of the cat's behaviour against the original C#: both get the same scripted mouse
# and must produce the same bones, frame by frame. That part needs dotnet-sdk-10.0:
#
#   git clone https://github.com/brocketdesign/cat-cursor ../cat-cursor-original
#   UPSTREAM=../cat-cursor-original tests/run.sh
set -euo pipefail
tests="$(cd "$(dirname "$0")" && pwd)"
upstream="${UPSTREAM:+$(cd "$UPSTREAM" && pwd)}"
if [[ ! -f /run/.containerenv ]] && command -v distrobox >/dev/null && distrobox list | grep -w catcursor-dev >/dev/null; then
    exec distrobox enter --no-tty catcursor-dev -- env UPSTREAM="$upstream" "$tests/run.sh"
fi
root="$(dirname "$tests")"
"$root/build.sh" >/dev/null
"$root/build/ears_test"
if [[ -z $upstream ]]; then
    echo "Sem UPSTREAM: o comportamento não foi comparado com o original (veja o começo de tests/run.sh)."
    exit 0
fi
original="$upstream/windows"

work="$root/build/reference"
mkdir -p "$work"
cp "$tests"/reference/{Program.cs,Stubs.cs,Reference.csproj} "$work"
# The only change to the original: random numbers become the middle of their range.
sed 's|return a + (b - a) \* R.NextDouble();|return (a + b) / 2;|' "$original/Maths.cs" > "$work/Maths.cs"
grep -q 'return (a + b) / 2;' "$work/Maths.cs"
# Of the toys, only the behaviour: the drawings below that line need Windows' GDI+.
awk '/\/\/ ---- drawings/ { found = 1; exit } !/^using System\.(Drawing|IO)/ { print } END { print "}"; exit !found }' \
    "$original/Toys.cs" > "$work/Toys.cs"

python3 -I "$tests/compare.py" script "$work/mouse.txt"
export DOTNET_CLI_TELEMETRY_OPTOUT=1 DOTNET_NOLOGO=1 OriginalDir="$original"
dotnet build "$work" -c Release -v quiet >/dev/null || dotnet build "$work" -c Release
# The whole script again for every toy.
for toy in none yarn mouse feather fish any; do
    echo "Brinquedo: $toy"
    dotnet run --project "$work" -c Release --no-build -- "$work/mouse.txt" "$work/original.bin" "$toy"
    "$root/build/trace" "$work/mouse.txt" "$work/port.bin" "$toy"
    python3 -I "$tests/compare.py" check "$work/original.bin" "$work/port.bin"
done
