#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
P=Plugins/SaltEcho/Source/SaltEcho
mkdir -p Saved/Proof
"${CXX:-g++}" -std=c++14 -Wall -Wextra -O3 -fopenmp -I"$P/Public" -I"$P/Private" Tools/Sightline.cpp "$P/Private/HarborScene.cpp" "$P/Private/Ferry.cpp" -o Saved/sight
for i in 0 1 2 3; do Saved/sight "$i" > "Saved/Proof/$i.ppm"; done
python3 - <<'PY'
from PIL import Image
out=Image.new("RGB",(1928,1088),(14,19,24))
for i in range(4):
    im=Image.open('Saved/Proof/%d.ppm'%i)
    im.save('Saved/Proof/%d.png'%i)
    out.paste(im.resize((960,540),Image.LANCZOS),(i%2*968,i//2*548))
out.save('Saved/Proof/Contact.jpg',quality=92)
PY
