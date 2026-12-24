#!/usr/bin/env python3
"""Optional check of the chart in the 896 x 504 preview JPEGs (Pillow)."""
from pathlib import Path
import sys
from PIL import Image

def height(path, bounds):
    image = Image.open(path).convert("RGB")
    assert image.size == (896, 504)
    x0,y0,x1,y1 = bounds
    rows=set()
    for y in range(y0,y1):
        for x in range(x0,x1):
            r,g,b=image.getpixel((x,y))
            if min(g,b)>220 and g-r>35:
                rows.add(y)
                break
    assert rows, path
    print(path.name, len(rows), "lit rows", min(rows), max(rows))
    return len(rows)

folder = Path(__file__).resolve().parents[1]/"Docs"/"Proof"/"031"
# Exclude the two wall emblems and the backlit edge of the bronze rim.
assert 0 < height(folder/"chart-old.jpg", (352,205,550,280)) < 40
overhead = (390,15,525,405)
assert height(folder/"chart-new.jpg",overhead) > 300
if len(sys.argv)>1:
    assert height(Path(sys.argv[1]),overhead) > 300
