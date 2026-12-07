#!/usr/bin/env python3
"""Halves a pixelfx sheet (png + json) so critters match the 16 px tile scale."""
import json, sys
from PIL import Image

base = sys.argv[1]
im = Image.open(base + ".png").convert("RGBA")
im = im.resize((im.width // 2, im.height // 2), Image.BOX)
im.save(base + ".png")
d = json.load(open(base + ".json"))
for f in d["frames"]:
    for k in ("frame", "spriteSourceSize", "sourceSize"):
        for a in ("x", "y", "w", "h"):
            if a in f[k]:
                f[k][a] //= 2
m = d["meta"]
m["size"] = {"w": im.width, "h": im.height}
px = m["pixelfx"]
px["frameSize"] = [v // 2 for v in px["frameSize"]]
px["pivot"] = [v // 2 for v in px["pivot"]]
json.dump(d, open(base + ".json", "w"), indent=1)
