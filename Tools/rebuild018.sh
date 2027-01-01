#!/usr/bin/env bash
# Pass --public to start from the repository, or pass the review master's .blend.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
out=$(realpath -m "$2")
if [[ $1 == --public ]]; then
    bash "$root/Tools/rebuild017.sh" --public "$out"
    input="$out/final/SaltEcho_Master017.blend"
else
    input=$(realpath "$1")
    test -f "$input"
    mkdir "$out"
    q="$root/Plugins/SaltEcho/Source/SaltEcho"
    flags=(-O2 -std=c++17 -I"$q/Public" -I"$q/Private")
    "${CXX:-g++}" "${flags[@]}" "$root/Tools/HarborSeed.cpp" "$q/Private/HarborScene.cpp" -o "$out/seed"
    (cd "$out" && ./seed)
    "${CXX:-g++}" "${flags[@]}" "$root/Tests/Harbor017.cpp" "$q/Private/HarborScene.cpp" "$q/Private/Ferry.cpp" -o "$out/verify"
fi
cd "$out"
"${BLENDER:-blender}" -b -t 8 --factory-startup --disable-autoexec --python-exit-code 1 \
    "$input" -P "$root/Tools/VanishedSea.py" -- sea final
./verify sea/Harbor018
