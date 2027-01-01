#!/usr/bin/env bash
# Accept a D master or rebuild A/C/D from the public sources.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
out=$(realpath -m "$2")
python3 "$root/Tools/FetchPatina.py"
if [[ $1 == --public ]]; then
    bash "$root/Tools/rebuild018.sh" --public "$out"
    input="$out/sea/SaltEcho_Master018.blend"
else
    input=$(realpath "$1")
    test -s "$input"
    mkdir "$out"
    q="$root/Plugins/SaltEcho/Source/SaltEcho"
    "${CXX:-g++}" -O2 -std=c++17 -I"$q/Public" -I"$q/Private" "$root/Tests/Harbor017.cpp" \
       "$q/Private/HarborScene.cpp" "$q/Private/Ferry.cpp" -o "$out/verify"
fi
cd "$out"
bl=("${BLENDER:-blender}" -b -t 8 --factory-startup --disable-autoexec --python-exit-code 1)
"${bl[@]}" "$input" -P "$root/Tools/Patina019.py" -- patina final
./verify patina/Harbor019
python3 "$root/Tests/Horizon019.py" patina/Harbor019
python3 "$root/Tests/West019.py" patina/Harbor019
"${bl[@]}" patina/SaltEcho_Master019.blend -P "$root/Tools/Export019.py" -- reopened
diff -qr patina/Harbor019 reopened
