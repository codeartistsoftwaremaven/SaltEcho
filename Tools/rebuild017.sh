#!/usr/bin/env bash
# Inputs are never overwritten. Use an unused output directory for each iteration.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
dest=$(realpath -m "$2")
if [[ $1 != --public ]]; then
    set -- "$(realpath "$1")"
    test -f "$1"
else
    set --
fi
mkdir "$dest"
cd "$dest"
q="$root/Plugins/SaltEcho/Source/SaltEcho"
"${CXX:-g++}" -O2 -std=c++17 -I"$q/Public" -I"$q/Private" \
    "$root/Tools/HarborSeed.cpp" "$q/Private/HarborScene.cpp" -o seed
./seed
"${BLENDER:-blender}" -b -t 8 --factory-startup --disable-autoexec --python-exit-code 1 \
    "$@" -P "$root/Tools/Harbor17.py" -- final detail save
"${CXX:-g++}" -O2 -std=c++17 -I"$q/Public" -I"$q/Private" \
    "$root/Tests/Harbor017.cpp" "$q/Private/HarborScene.cpp" "$q/Private/Ferry.cpp" -o verify
./verify final/Harbor017
