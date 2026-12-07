#!/usr/bin/env python3
"""Generate maps/dungeon.png (1 pixel = 1 tile). `--placeholder-overworld` also writes the old invented town.

The real overworld (Khatezhino) comes from tools/osm_to_map.py."""
import math
import os
import random

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
MAPS = os.path.join(HERE, "..", "maps")

C = {
    "grass": (0x4C, 0xA0, 0x3C), "road": (0x5A, 0x5A, 0x5A), "path": (0xC8, 0xB4, 0x8C),
    "building": (0xB4, 0x3C, 0x32), "water": (0x28, 0x5A, 0xC8), "tree": (0x14, 0x5A, 0x1E),
    "field": (0xBE, 0xAA, 0x3C), "sand": (0xE6, 0xD2, 0x96), "bridge": (0x8C, 0x5A, 0x28),
    "fence": (0x64, 0x46, 0x28), "door": (0x3C, 0x1E, 0x0A), "flowers": (0xE6, 0x78, 0xC8),
    "rail": (0x78, 0x6E, 0x64), "rock": (0x8C, 0x82, 0x78), "dfloor": (0x46, 0x3C, 0x50),
    "dwall": (0x1E, 0x19, 0x28), "locked": (0xC8, 0xA0, 0x00), "cave": (0, 0, 0), "exit": (0xFF, 0xFF, 0x80),
    "spawn": (255, 255, 255), "slime": (255, 0, 0), "goblin": (255, 0, 255), "archer": (255, 128, 0),
    "boss": (128, 0, 128), "heart": (255, 160, 160), "coin": (255, 255, 0), "key": (0, 255, 255),
    "npc": (0, 0, 255), "oldman": (0, 128, 255),
}
WALKABLE = {"grass", "road", "path", "field", "sand", "bridge", "flowers", "rail", "dfloor"}


class Grid:
    def __init__(self, w, h, fill):
        self.w, self.h = w, h
        self.g = [[fill] * w for _ in range(h)]

    def set(self, x, y, v):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.g[y][x] = v

    def get(self, x, y):
        if 0 <= x < self.w and 0 <= y < self.h:
            return self.g[y][x]
        return None

    def rect(self, x, y, w, h, v):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                self.set(xx, yy, v)

    def save(self, path):
        img = Image.new("RGB", (self.w, self.h))
        img.putdata([C[v] for row in self.g for v in row])
        img.save(path)


def reachable(g, start):
    """Cells reachable on foot from start (markers count as walkable)."""
    ok = WALKABLE | {"spawn", "npc", "oldman"}
    seen = {start}
    todo = [start]
    while todo:
        x, y = todo.pop()
        for n in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if n not in seen and g.get(*n) in ok:
                seen.add(n)
                todo.append(n)
    return seen


def place_random(g, kind, n, x0, y0, x1, y1, rnd, on=WALKABLE, reach=None):
    placed = 0
    for _ in range(n * 50):
        if placed >= n:
            break
        x, y = rnd.randint(x0, x1), rnd.randint(y0, y1)
        if g.get(x, y) in on and (reach is None or (x, y) in reach):
            g.set(x, y, kind)
            placed += 1


def overworld():
    rnd = random.Random(7)
    W, H = 200, 150
    g = Grid(W, H, "grass")
    # forest border
    for y in range(H):
        for x in range(W):
            edge = min(x, y, W - 1 - x, H - 1 - y)
            if edge < 3 or (edge < 6 and rnd.random() < 0.5):
                g.set(x, y, "tree")
    # river
    for y in range(H):
        cx = int(132 + 6 * math.sin(y / 12.0))
        for x in range(cx - 2, cx + 3):
            g.set(x, y, "water")
        g.set(cx - 3, y, "sand")
        g.set(cx + 3, y, "sand")
    # town roads
    hroads = [40, 70, 100]
    vroads = [30, 65, 100]
    for y in hroads:
        g.rect(22, y - 1, 104, 3, "road")
    for x in vroads:
        g.rect(x - 1, 30, 3, 80, "road")
    g.rect(100, 69, 90, 3, "road")  # main road east across river
    for y in range(H):
        cx = int(132 + 6 * math.sin(y / 12.0))
        if 68 <= y <= 72:
            for x in range(cx - 3, cx + 4):
                g.set(x, y, "bridge")
    g.rect(170, 72, 3, 30, "path")  # path to cave
    # sidewalks
    for y in range(H):
        for x in range(W):
            if g.get(x, y) == "grass":
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    if g.get(x + dx, y + dy) == "road":
                        g.set(x, y, "path")
                        break
    # houses in blocks
    blocks = []
    for i in range(len(vroads) - 1):
        for j in range(len(hroads) - 1):
            blocks.append((vroads[i] + 3, hroads[j] + 3, vroads[i + 1] - 3, hroads[j + 1] - 3))
    blocks.append((24, hroads[0] - 14, 98, hroads[0] - 3))
    blocks.append((24, hroads[-1] + 3, 98, hroads[-1] + 12))
    park = blocks[3]
    for bi, (x0, y0, x1, y1) in enumerate(blocks):
        if bi == 3:
            continue
        x = x0 + 1
        while x + 6 < x1:
            bw = rnd.randint(6, 9)
            bh = rnd.randint(4, 6)
            if x + bw > x1:
                break
            y = y0 + 1
            g.rect(x, y, bw, bh, "building")
            g.set(x + bw // 2, y + bh - 1, "door")
            if rnd.random() < 0.5 and y + bh + 3 < y1:
                for xx in range(x - 1, x + bw + 1):
                    g.set(xx, y + bh + 2, "fence")
                g.set(x + bw // 2, y + bh + 2, "path")
                g.rect(x + bw // 2, y + bh, 1, 2, "path")
            x += bw + rnd.randint(2, 4)
    # park
    x0, y0, x1, y1 = park
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            r = rnd.random()
            if r < 0.12:
                g.set(x, y, "tree")
            elif r < 0.22:
                g.set(x, y, "flowers")
    g.rect(x0, (y0 + y1) // 2, x1 - x0 + 1, 1, "path")
    g.rect((x0 + x1) // 2, y0, 1, y1 - y0 + 1, "path")
    cx, cy = (x0 + x1) // 2, (y0 + y1) // 2
    g.rect(cx - 2, cy - 2, 5, 5, "water")
    g.rect(cx - 3, cy - 3, 7, 1, "path"); g.rect(cx - 3, cy + 3, 7, 1, "path")
    g.rect(cx - 3, cy - 3, 1, 7, "path"); g.rect(cx + 3, cy - 3, 1, 7, "path")
    # fields NE
    g.rect(142, 12, 46, 46, "field")
    for x in range(142, 188):
        g.set(x, 11, "fence")
    # railway
    for y in range(6, H - 6):
        g.set(14, y, "rail")
    # forest + cliff + cave SE
    for y in range(100, H - 4):
        for x in range(140, W - 4):
            if rnd.random() < 0.55 and not (169 <= x <= 173):
                g.set(x, y, "tree")
    g.rect(158, 104, 26, 8, "rock")
    g.rect(166, 112, 9, 5, "grass")
    g.rect(170, 100, 3, 12, "path")
    g.set(171, 111, "cave")
    # spawn + npcs
    g.set(48, 72, "spawn")
    g.set(52, 74, "oldman")
    g.set(45, 75, "path")
    npc_spots = [(34, 43), (70, 43), (85, 73), (60, 98), (110, 66), (40, 102), (120, 73), (92, 55)]
    for x, y in npc_spots:
        if g.get(x, y) not in WALKABLE:
            g.set(x, y, "path")
        g.set(x, y, "npc")
    # enemies & pickups
    reach = reachable(g, (48, 72))
    place_random(g, "slime", 10, 141, 14, 186, 56, rnd, reach=reach)
    place_random(g, "slime", 6, park[0], park[1], park[2], park[3], rnd, reach=reach)
    place_random(g, "slime", 6, 20, 110, 125, 140, rnd, reach=reach)
    place_random(g, "goblin", 6, 140, 75, 195, 98, rnd, reach=reach)
    place_random(g, "goblin", 5, 140, 112, 195, 145, rnd, reach=reach)
    place_random(g, "archer", 4, 150, 60, 195, 100, rnd, reach=reach)
    place_random(g, "coin", 25, 6, 6, 194, 144, rnd, reach=reach)
    place_random(g, "heart", 6, 6, 6, 194, 144, rnd, reach=reach)
    g.save(os.path.join(MAPS, "overworld.png"))


def dungeon():
    rnd = random.Random(3)
    g = Grid(80, 60, "dwall")
    def room(x0, y0, x1, y1):
        g.rect(x0, y0, x1 - x0 + 1, y1 - y0 + 1, "dfloor")
    room(30, 45, 49, 55)       # A start
    room(38, 36, 40, 44)       # corridor A-B
    room(28, 24, 51, 35)       # B hub
    room(23, 29, 27, 31)       # corridor B-C
    room(4, 22, 22, 37)        # C key room
    room(52, 29, 57, 31)       # corridor B-D
    room(58, 22, 76, 37)       # D
    room(38, 14, 40, 23)       # corridor B-boss
    room(22, 2, 57, 13)        # boss room
    g.rect(38, 18, 3, 1, "locked")
    g.set(39, 56, "exit")
    g.set(39, 52, "spawn")
    for x, y in ((34, 27), (45, 27), (33, 32), (46, 32)):
        g.rect(x, y, 2, 2, "dwall")
    place_random(g, "slime", 5, 28, 24, 51, 35, rnd, {"dfloor"})
    place_random(g, "goblin", 2, 28, 24, 51, 35, rnd, {"dfloor"})
    place_random(g, "archer", 3, 4, 22, 22, 37, rnd, {"dfloor"})
    place_random(g, "goblin", 2, 4, 22, 22, 37, rnd, {"dfloor"})
    g.set(7, 25, "key")
    place_random(g, "goblin", 3, 58, 22, 76, 37, rnd, {"dfloor"})
    place_random(g, "archer", 2, 58, 22, 76, 37, rnd, {"dfloor"})
    g.set(73, 34, "heart"); g.set(74, 34, "heart")
    place_random(g, "coin", 8, 58, 22, 76, 37, rnd, {"dfloor"})
    place_random(g, "slime", 2, 30, 46, 49, 51, rnd, {"dfloor"})
    g.set(39, 7, "boss")
    g.save(os.path.join(MAPS, "dungeon.png"))


if __name__ == "__main__":
    import sys
    os.makedirs(MAPS, exist_ok=True)
    if "--placeholder-overworld" in sys.argv:
        overworld()
    dungeon()
    print("maps written to", os.path.abspath(MAPS))
