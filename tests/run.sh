#!/bin/bash
# Checks how mouse buttons and the wheel are read, then the port of the cat's behaviour against the
# original C#: both get the same scripted mouse and must produce the same bones, frame by frame. Runs in the catcursor-dev container (see
# ../build.sh), which also needs dotnet-sdk-10.0 for this.
set -euo pipefail
tests="$(cd "$(dirname "$0")" && pwd)"
if [[ ! -f /run/.containerenv ]]; then
    exec distrobox enter --no-tty catcursor-dev -- "$tests/run.sh"
fi
linux="$(dirname "$tests")"
original="$(dirname "$linux")/windows"
"$linux/build.sh" >/dev/null
"$linux/build/ears_test"

work="$linux/build/reference"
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
    "$linux/build/trace" "$work/mouse.txt" "$work/port.bin" "$toy"
    python3 -I "$tests/compare.py" check "$work/original.bin" "$work/port.bin"
done
