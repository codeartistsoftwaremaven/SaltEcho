#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p Saved/Stream
P=Plugins/SaltEcho/Source/SaltEcho
g++ -O3 -march=native -std=c++14 -fopenmp -I"$P/Public" -I"$P/Private" Stream/render.cpp "$P/Private/Ferry.cpp" "$P/Private/HarborScene.cpp" -ljpeg -o Saved/Stream/render.new
mv Saved/Stream/render.new Saved/Stream/render
