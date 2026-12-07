#!/usr/bin/env python3
"""Build maps/overworld.png (1 px = 1 tile) and maps/overworld.json from OpenStreetMap data of Khatezhino.

Input: tools/osm/api.osm, downloaded with
  curl -o tools/osm/api.osm "https://api.openstreetmap.org/api/0.6/map?bbox=27.265,53.893,27.350,53.928"
"""
import json
import math
import os
import random
import xml.etree.ElementTree as ET

import numpy as np
from collections import deque

from scipy import ndimage
from scipy.spatial import ConvexHull

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
MAPS = os.path.join(HERE, "..", "maps")
OSM = os.path.join(HERE, "osm", "api.osm")

# 2 m per tile: Ivan is person-sized, a 10 m house is 5 tiles, a village street 3 tiles.
METERS_PER_TILE = 2.0
LON0, LON1 = 27.284, 27.322
LAT0, LAT1 = 53.899, 53.919
MX = 111320.0 * math.cos(math.radians((LAT0 + LAT1) / 2)) / METERS_PER_TILE
MY = 110574.0 / METERS_PER_TILE
W = int((LON1 - LON0) * MX)
H = int((LAT1 - LAT0) * MY)

GRASS, ROAD, PATH, BUILDING, WATER, TREE, FIELD, SAND, BRIDGE, FENCE, DOOR, FLOWERS, RAIL, ROCK = range(14)
COLORS = {
    GRASS: 0x4CA03C, ROAD: 0x5A5A5A, PATH: 0xC8B48C, BUILDING: 0xB43C32, WATER: 0x285AC8, TREE: 0x145A1E,
    FIELD: 0xBEAA3C, SAND: 0xE6D296, BRIDGE: 0x8C5A28, FENCE: 0x644628, DOOR: 0x3C1E0A, FLOWERS: 0xE678C8,
    RAIL: 0x786E64, ROCK: 0x8C8278,
}
MARKERS = {
    "spawn": 0xFFFFFF, "slime": 0xFF0000, "goblin": 0xFF00FF, "archer": 0xFF8000, "boss": 0x800080,
    "heart": 0xFFA0A0, "coin": 0xFFFF00, "npc": 0x0000FF, "oldman": 0x0080FF,
}
SOLID = {BUILDING, WATER, TREE, FENCE, DOOR, ROCK}

SPAWN_LL = (53.91255, 27.30786)  # сельсовет, ул. Центральная

ROAD_WIDTH = {
    "motorway": 8, "trunk": 7, "trunk_link": 3, "primary": 5, "secondary": 4, "secondary_link": 3,
    "tertiary": 4, "unclassified": 3, "residential": 3, "living_street": 3, "road": 3,
}
PATH_WIDTH = {"service": 2, "track": 2, "path": 1, "footway": 1, "pedestrian": 3, "cycleway": 1, "steps": 1}

# (lat, lon, name, lines)
NPCS = [
    (53.91272, 27.30786, "Председатель", ["Иван! Сельсовет на тебя надеется.", "Слизни уже до Минской улицы доползли. Разберись, а?"]),
    (53.91264, 27.30760, "Почтальонша", ["Посылок сегодня нет. Почту слизни обслюнявили.", "Король их, говорят, в лесу на юго-западе засел."]),
    (53.91225, 27.30830, "Аптекарша", ["Сердечки на дороге видел? Бери, они лечат.", "А от слизи на кроссовках у меня таблеток нет."]),
    (53.91228, 27.30868, "Фельдшер", ["Опять с синяками? Ну ты даёшь.", "Сердечко нашёл — считай, вылечился."]),
    (53.91344, 27.30865, "Библиотекарша", ["В летописи написано: слизни приходят раз в сто лет.", "И уходят, только когда их королю дадут микрофоном по голове."]),
    (53.91343, 27.30880, "Диджей из клуба", ["Классный у тебя микрофон.", "Петь не надо, ты им лучше бей."]),
    (53.90987, 27.30713, "Кассирша из Евроопта", ["Пакет нужен?", "Монеты по всей деревне валяются, собирай, пригодятся."]),
    (53.91134, 27.30974, "Продавщица из Копеечки", ["Хлеба нет. Молока нет. Слизни всё съели.", "Принеси хоть монет, что ли."]),
    (53.91129, 27.30740, "Продавец из Дароши", ["Ты тот самый Иван?", "Говорят, ты один можешь спасти Хатежино."]),
    (53.91252, 27.30548, "Воспитательница", ["Детей в садик не пускаем, во дворе слизни.", "Ты уж постарайся, Иван."]),
    (53.91137, 27.30400, "Шиномонтажник", ["Колёса слизни прокусили. Всем четырём машинам на улице.", "Гоблины в лесу ещё хуже. Не заходи туда без сердечек."]),
    (53.90964, 27.30600, "Тётка из ЖКХ", ["Трубу опять прорвало.", "А, это не труба. Это слизень. Уберёшь?"]),
    (53.91876, 27.30111, "Официантка из Ялинки", ["Столик на одного?", "За дорогой М-6 гуляют лучники, осторожно."]),
    (53.91555, 27.28029, "Повар из Будзьмы", ["Драники будут, когда победишь Короля.", "Сейчас некогда, все на нервах."]),
    (53.91642, 27.27607, "Заправщик", ["Белоруснефть, двадцатая.", "Бензин есть, а машин нет: все от слизней уехали."]),
    (53.90863, 27.28725, "Дед у дуба", ["Этому дубу сотни лет.", "Король Слизней ещё при моём деде тут шастал."]),
    (53.91189, 27.28805, "Парень в Кропке", ["Э, слышь, Иван, есть чё?", "Ладно, иди, герой. Только Короля этого завали."]),
    (53.90366, 27.33752, "Торговка с рынка", ["Новы Лебядзіны! Всё свежее!", "Кроме слизней. Слизни несвежие."]),
    (53.90358, 27.34215, "Продавщица из Сельмаркета", ["Далеко ты забрёл от сельсовета.", "Обратно иди по Минской, не заблудишься."]),
    (53.91362, 27.30624, "Девушка из Озона", ["Заказ на имя Иван? Микрофон уже выдали, вроде.", "Тогда иди воюй."]),
    (53.91339, 27.30763, "Бабушка Нина", ["Внучек, покушай перед подвигом!", "...Ладно, держи хотя бы совет: лучники стреляют, держись от них сбоку."]),
]


FLAT_BUILDINGS = {"apartments", "warehouse", "industrial", "retail", "commercial", "kindergarten", "school", "garages", "fire_station"}


def project(lat, lon):
    return ((lon - LON0) * MX, (LAT1 - lat) * MY)


def load():
    root = ET.parse(OSM).getroot()
    nodes = {n.get("id"): (float(n.get("lat")), float(n.get("lon"))) for n in root.iter("node")}
    ways = {}
    for wy in root.iter("way"):
        pts = [nodes[nd.get("ref")] for nd in wy.findall("nd") if nd.get("ref") in nodes]
        tags = {t.get("k"): t.get("v") for t in wy.findall("tag")}
        ways[wy.get("id")] = (pts, tags)
    rels = []
    for r in root.iter("relation"):
        tags = {t.get("k"): t.get("v") for t in r.findall("tag")}
        if tags.get("type") != "multipolygon":
            continue
        outer = [m.get("ref") for m in r.findall("member") if m.get("type") == "way" and m.get("role") != "inner"]
        inner = [m.get("ref") for m in r.findall("member") if m.get("type") == "way" and m.get("role") == "inner"]
        rels.append((tags, [ways[i][0] for i in outer if i in ways], [ways[i][0] for i in inner if i in ways]))
    return ways, rels


def join_rings(parts):
    """Join open way segments of a multipolygon into rings."""
    parts = [list(p) for p in parts if len(p) > 1]
    rings = []
    while parts:
        ring = parts.pop()
        changed = True
        while ring[0] != ring[-1] and changed:
            changed = False
            for i, p in enumerate(parts):
                if p[0] == ring[-1]:
                    ring += p[1:]
                elif p[-1] == ring[-1]:
                    ring += p[::-1][1:]
                elif p[-1] == ring[0]:
                    ring = p[:-1] + ring
                elif p[0] == ring[0]:
                    ring = p[::-1][:-1] + ring
                else:
                    continue
                parts.pop(i)
                changed = True
                break
        rings.append(ring)
    return rings


def min_rect(xy):
    """Minimum-area bounding rectangle: (area, centre, (side along angle, other side), angle)."""
    P = np.array(xy, float)
    try:
        hull = P[ConvexHull(P).vertices]
    except Exception:
        return None
    best = None
    for i in range(len(hull)):
        e = hull[(i + 1) % len(hull)] - hull[i]
        a = math.atan2(e[1], e[0])
        R = np.array([[math.cos(a), math.sin(a)], [-math.sin(a), math.cos(a)]])
        Q = hull @ R.T
        mn, mx = Q.min(0), Q.max(0)
        area = float((mx - mn).prod())
        if best is None or area < best[0]:
            best = (area, ((mn + mx) / 2) @ R, mx - mn, a)
    return best


def poly_area(xy):
    return abs(sum(x0 * y1 - x1 * y0 for (x0, y0), (x1, y1) in zip(xy, xy[1:] + xy[:1]))) / 2


def is_flat(tags):
    lv = tags.get("building:levels", "1")
    return tags.get("building") in FLAT_BUILDINGS or (lv.isdigit() and int(lv) >= 3)


def split_buildings(ways, rels):
    """Box-shaped OSM buildings become axis-aligned rectangles (drawn as house sprites), the rest stay polygons."""
    bpolys = [(pts, tags) for pts, tags in ways.values() if tags.get("building") and len(pts) >= 4 and pts[0] == pts[-1]]
    for tags, outer, inner in rels:
        if tags.get("building"):
            bpolys += [(ring, tags) for ring in join_rings(outer) if len(ring) >= 4]
    rects, polys = [], []
    for pts, tags in bpolys:
        xy = [project(*ll) for ll in pts[:-1]]
        r = min_rect(xy)
        ar = poly_area(xy)
        if r is None or r[0] <= 0 or ar / r[0] < 0.72 or max(r[2]) > 40:
            polys.append(pts)
            continue
        _, ctr, dims, a = r
        if dims[1] > dims[0]:
            a += math.pi / 2
        horiz = abs(math.cos(a)) >= abs(math.sin(a))
        rects.append((ctr, max(dims), min(dims), horiz, is_flat(tags) or ar >= 100, ar, pts))
    rects.sort(key=lambda b: -b[5])
    return rects, polys


def place_houses(grid, rects, rnd):
    """[x0, y0, w, h, shed, flat, door_x] for each rectangle that fits with a free cell around it."""
    free = (GRASS, FLOWERS, FIELD, SAND, TREE)
    houses = []
    for ctr, L, S, horiz, flat, ar, pts in rects:
        shed = ar < 14
        lo = 2 if shed else 3
        wl, ws = max(lo + (0 if shed else 1), int(round(L))), max(lo, int(round(S)))
        w0, h0 = (wl, ws) if horiz else (ws, wl)
        for shrink, dx, dy in ((0, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1), (1, 0, 0), (2, 0, 0)):
            ww, hh = max(lo, w0 - shrink), max(lo, h0 - shrink)
            x0, y0 = int(round(ctr[0] - ww / 2)) + dx, int(round(ctr[1] - hh / 2)) + dy
            if x0 >= 4 and y0 >= 4 and x0 + ww < W - 4 and y0 + hh < H - 4 and all(
                    grid.get(x, y) in free for y in range(y0 - 1, y0 + hh + 1) for x in range(x0 - 1, x0 + ww + 1)):
                break
        else:
            # no room for a clean box: keep the real footprint on whatever ground is free
            for x, y in polygon_cells(pts):
                if grid.get(x, y) in free:
                    grid.set(x, y, BUILDING)
            continue
        for y in range(y0, y0 + hh):
            for x in range(x0, x0 + ww):
                grid.set(x, y, BUILDING)
        door = -1
        if not shed:
            door = x0 + ww // 2 if flat or ww < 4 else x0 + 1 + rnd.randrange(ww - 2)
        houses.append([x0, y0, ww, hh, int(shed), int(flat), door])
    return houses


def polygon_cells(pts):
    xy = [project(*ll) for ll in pts]
    bx, by = int(min(p[0] for p in xy)), int(min(p[1] for p in xy))
    mask = Image.new("L", (int(max(p[0] for p in xy)) - bx + 2, int(max(p[1] for p in xy)) - by + 2), 0)
    ImageDraw.Draw(mask).polygon([(x - bx, y - by) for x, y in xy], fill=1)
    ys, xs = np.nonzero(np.array(mask))
    return [(int(x) + bx, int(y) + by) for x, y in zip(xs, ys)]


def door_path(grid, x, y, reach=30):
    """Footpath from the door step to the nearest road or path."""
    prev = {(x, y): None}
    q = deque([(x, y)])
    goal = None
    while q:
        c = q.popleft()
        if grid.get(*c) in (ROAD, PATH) and c != (x, y):
            goal = c
            break
        if abs(c[0] - x) + abs(c[1] - y) >= reach:
            continue
        for dx, dy in ((0, 1), (1, 0), (-1, 0), (0, -1)):
            n = (c[0] + dx, c[1] + dy)
            if n not in prev and grid.get(*n) in (GRASS, FLOWERS, FIELD, SAND, ROAD, PATH):
                prev[n] = c
                q.append(n)
    if goal is None:
        return
    c = prev[goal]
    while c is not None:
        grid.set(c[0], c[1], PATH)
        c = prev[c]


def area_kind(tags):
    if tags.get("building"):
        return BUILDING
    if tags.get("natural") == "water" or tags.get("landuse") in ("reservoir", "basin") or tags.get("waterway") == "riverbank":
        return WATER
    if tags.get("natural") in ("wood", "scrub") or tags.get("landuse") == "forest":
        return TREE
    if tags.get("landuse") in ("farmland", "orchard", "plant_nursery"):
        return FIELD
    if tags.get("landuse") in ("allotments",) or tags.get("leisure") == "garden":
        return FLOWERS
    if tags.get("landuse") in ("industrial", "commercial", "retail", "construction", "railway", "garages") or tags.get("amenity") in ("parking", "marketplace", "fuel"):
        return PATH
    if tags.get("leisure") in ("pitch", "playground", "sports_centre"):
        return SAND
    return None


class Grid:
    def __init__(self):
        self.g = [[GRASS] * W for _ in range(H)]

    def get(self, x, y):
        if 0 <= x < W and 0 <= y < H:
            return self.g[y][x]
        return TREE

    def set(self, x, y, v):
        if 0 <= x < W and 0 <= y < H:
            self.g[y][x] = v

    def fill_polys(self, polys, kind, holes=()):
        mask = Image.new("L", (W, H), 0)
        d = ImageDraw.Draw(mask)
        for p in polys:
            if len(p) >= 3:
                d.polygon([project(*ll) for ll in p], fill=1)
        for p in holes:
            if len(p) >= 3:
                d.polygon([project(*ll) for ll in p], fill=0)
        px = mask.load()
        cells = []
        for y in range(H):
            row = self.g[y]
            for x in range(W):
                if px[x, y]:
                    row[x] = kind
                    cells.append((x, y))
        return cells

    def line(self, pts, kind, width, over_water=None):
        """4-connected thick polyline."""
        for x, y in self.cells_on(pts):
            self._brush(x, y, kind, width, over_water)

    @staticmethod
    def cells_on(pts):
        """4-connected cells along a polyline."""
        for a, b in zip(pts, pts[1:]):
            x0, y0 = project(*a)
            x1, y1 = project(*b)
            x, y = int(math.floor(x0)), int(math.floor(y0))
            xe, ye = int(math.floor(x1)), int(math.floor(y1))
            dx, dy = abs(xe - x), abs(ye - y)
            sx, sy = (1 if xe > x else -1), (1 if ye > y else -1)
            err = dx - dy
            yield x, y
            while (x, y) != (xe, ye):
                if 2 * err > -dy and (x != xe):
                    err -= dy
                    x += sx
                else:
                    err += dx
                    y += sy
                yield x, y

    def _brush(self, x, y, kind, width, over_water):
        o = -(width // 2)
        for yy in range(y + o, y + o + width):
            for xx in range(x + o, x + o + width):
                if 0 <= xx < W and 0 <= yy < H:
                    cur = self.g[yy][xx]
                    if over_water is not None and cur in (WATER, BRIDGE):
                        self.g[yy][xx] = over_water
                    else:
                        self.g[yy][xx] = kind


def is_walk(k):
    return k not in SOLID


def reachable(grid, start, extra_block=()):
    seen = {start}
    todo = [start]
    while todo:
        x, y = todo.pop()
        for n in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if n not in seen and 0 <= n[0] < W and 0 <= n[1] < H and is_walk(grid.g[n[1]][n[0]]) and n not in extra_block:
                seen.add(n)
                todo.append(n)
    return seen


def nearest(cells_set, x, y, max_r=160):
    for r in range(max_r):
        for dy in range(-r, r + 1):
            for dx in range(-r, r + 1):
                if max(abs(dx), abs(dy)) == r and (x + dx, y + dy) in cells_set:
                    return (x + dx, y + dy)
    return None


def main():
    rnd = random.Random(7)
    ways, rels = load()
    grid = Grid()

    areas = {k: [] for k in (FIELD, FLOWERS, PATH, SAND, TREE, WATER, BUILDING)}
    holes = {k: [] for k in areas}
    for pts, tags in ways.values():
        k = area_kind(tags)
        if k is not None and len(pts) >= 3 and pts[0] == pts[-1]:
            areas[k].append(pts)
    for tags, outer, inner in rels:
        k = area_kind(tags)
        if k is not None:
            areas[k] += join_rings(outer)
            holes[k] += join_rings(inner)

    for k in (FIELD, FLOWERS, PATH, SAND, TREE):
        grid.fill_polys(areas[k], k, holes[k])
    # wetlands: grass with puddles
    for pts, tags in ways.values():
        if tags.get("natural") == "wetland" and len(pts) >= 3:
            for x, y in grid.fill_polys([pts], GRASS):
                if rnd.random() < 0.12:
                    grid.set(x, y, WATER)
    grid.fill_polys(areas[WATER], WATER, holes[WATER])
    for pts, tags in ways.values():
        ww = tags.get("waterway")
        if ww == "river":
            grid.line(pts, WATER, 5)
        elif ww in ("stream", "canal"):
            grid.line(pts, WATER, 2)
        elif ww in ("drain", "ditch"):
            grid.line(pts, WATER, 1)

    # thin out forests into walkable woods
    for y in range(H):
        for x in range(W):
            if grid.g[y][x] == TREE and rnd.random() < 0.22:
                grid.g[y][x] = GRASS

    rect_b, buildings = split_buildings(ways, rels)
    grid.fill_polys(buildings, BUILDING)

    for pts, tags in ways.values():
        if tags.get("railway") in ("rail", "light_rail") and tags.get("service") not in ("siding", "yard", "spur"):
            grid.line(pts, RAIL, 3, over_water=BRIDGE)
        elif tags.get("railway") == "rail":
            grid.line(pts, RAIL, 2, over_water=BRIDGE)
    for order in (PATH_WIDTH, ROAD_WIDTH):
        for pts, tags in ways.values():
            hw = tags.get("highway")
            if hw in order and tags.get("area") != "yes":
                grid.line(pts, ROAD if order is ROAD_WIDTH else PATH, order[hw], over_water=BRIDGE)

    houses = place_houses(grid, rect_b, rnd)

    # yard fences with a 4 m gate every 28 m, only within 12 m of a house (the long
    # garden-strip fences out in the fields are left out); never over roads or houses
    house_d = ndimage.distance_transform_edt(np.array(grid.g, dtype=np.uint8) != BUILDING)
    for pts, tags in ways.values():
        if tags.get("barrier") in ("fence", "wall"):
            cells = []
            for c in Grid.cells_on(pts):
                if not cells or cells[-1] != c:
                    cells.append(c)
            for i, (x, y) in enumerate(cells):
                if 0 <= x < W and 0 <= y < H and house_d[y, x] <= 6 and i % 14 not in (6, 7) and grid.get(x, y) in (GRASS, FLOWERS, FIELD, SAND):
                    grid.set(x, y, FENCE)

    # doors on the south side of bigger buildings
    for pts in buildings:
        xy = [project(*ll) for ll in pts]
        x0, x1 = int(min(p[0] for p in xy)), int(max(p[0] for p in xy))
        y1 = int(max(p[1] for p in xy))
        if x1 - x0 < 3:
            continue
        xc = (x0 + x1) // 2
        for y in range(y1, y1 - 4, -1):
            if grid.get(xc, y) == BUILDING and grid.get(xc, y - 1) == BUILDING and is_walk(grid.get(xc, y + 1)):
                grid.set(xc, y, DOOR)
                break

    for x0, y0, ww, hh, shed, flat, door in houses:
        if door < 0:
            continue
        grid.set(door, y0 + hh - 1, DOOR)
        if grid.get(door, y0 + hh) == FENCE:
            grid.set(door, y0 + hh, GRASS)
        door_path(grid, door, y0 + hh)
        if not flat:
            for x in range(x0, x0 + ww):
                if abs(x - door) > 1 and grid.get(x, y0 + hh) == GRASS and rnd.random() < 0.55:
                    grid.set(x, y0 + hh, FLOWERS)

    # world border
    for y in range(H):
        for x in range(W):
            if x < 2 or y < 2 or x >= W - 2 or y >= H - 2:
                grid.g[y][x] = TREE

    sx, sy = (int(v) for v in project(*SPAWN_LL))
    reach0 = reachable(grid, (sx, sy)) if is_walk(grid.get(sx, sy)) else set()
    if len(reach0) < 4000:
        roads = {(x, y) for y in range(H) for x in range(W) if grid.g[y][x] == ROAD}
        sx, sy = nearest(roads, sx, sy)
        reach0 = reachable(grid, (sx, sy))
    spawn = (sx, sy)

    # Boss clearing in the forest south-west of the village
    boss_c = pick_boss_spot(grid, spawn)
    bx, by = boss_c
    R = 12
    clearing = set()
    for y in range(by - R - 5, by + R + 6):
        for x in range(bx - R - 5, bx + R + 6):
            d = math.hypot(x - bx, y - by)
            if d <= R:
                grid.set(x, y, FLOWERS if rnd.random() < 0.08 else GRASS)
                clearing.add((x, y))
            elif d <= R + 4:
                grid.set(x, y, TREE)
    reach_out = reachable(grid, spawn)
    # path from clearing towards the village until it meets reachable ground
    ang = math.atan2(spawn[1] - by, spawn[0] - bx)
    t = 0.0
    while True:
        x = int(round(bx + math.cos(ang) * t))
        y = int(round(by + math.sin(ang) * t))
        if t > R + 5 and (x, y) in reach_out:
            break
        for c in ((x, y), (x + 1, y), (x, y + 1)):
            if c not in clearing:
                grid.set(c[0], c[1], PATH)
        t += 0.5
        if t > 1600:
            break

    reach = reachable(grid, spawn)
    assert (bx, by) in reach, "boss clearing unreachable"

    out = Image.new("RGB", (W, H))
    px = out.load()
    for y in range(H):
        for x in range(W):
            c = COLORS[grid.g[y][x]]
            px[x, y] = ((c >> 16) & 255, (c >> 8) & 255, c & 255)

    used = set()

    def mark(cell, kind):
        c = MARKERS[kind]
        px[cell[0], cell[1]] = ((c >> 16) & 255, (c >> 8) & 255, c & 255)
        used.add(cell)

    mark(spawn, "spawn")
    old = nearest(reach - {spawn}, spawn[0] + 2, spawn[1] + 2)
    mark(old, "oldman")
    mark((bx, by), "boss")

    npc_meta = []
    for lat, lon, name, lines in NPCS:
        x, y = (int(v) for v in project(lat, lon))
        if not (0 <= x < W and 0 <= y < H):
            continue
        c = nearest(reach - used - clearing, x, y)
        if c is None:
            continue
        mark(c, "npc")
        npc_meta.append({"x": c[0], "y": c[1], "name": name, "lines": lines})

    def far_from_spawn(c, r):
        return (c[0] - spawn[0]) ** 2 + (c[1] - spawn[1]) ** 2 > r * r

    def near_kind(c, kinds, r=2):
        return any(grid.get(c[0] + dx, c[1] + dy) in kinds for dx in range(-r, r + 1) for dy in range(-r, r + 1))

    pool = sorted(reach - used - clearing)
    rnd.shuffle(pool)
    placed = []

    def spaced(c, d):
        return all((c[0] - p[0]) ** 2 + (c[1] - p[1]) ** 2 >= d * d for p in placed)

    def place(kind, n, ok, spacing):
        k = 0
        for c in pool:
            if k >= n:
                break
            if c in used or not ok(c) or not spaced(c, spacing):
                continue
            mark(c, kind)
            placed.append(c)
            k += 1
        return k

    walk_open = lambda c: grid.get(*c) in (GRASS, FIELD, FLOWERS, PATH, SAND)
    counts = {
        "goblin": place("goblin", 90, lambda c: far_from_spawn(c, 140) and walk_open(c) and near_kind(c, {TREE}), 26),
        "archer": place("archer", 60, lambda c: far_from_spawn(c, 160) and grid.get(*c) in (FIELD, PATH, SAND), 28),
        "slime": place("slime", 150, lambda c: far_from_spawn(c, 45) and walk_open(c), 22),
    }
    placed.clear()
    counts["heart"] = place("heart", 70, lambda c: far_from_spawn(c, 30), 50)
    counts["coin"] = place("coin", 220, lambda c: far_from_spawn(c, 10), 20)

    # flat-roofed blocks: apartments, warehouses, shops, schools, anything 3+ floors
    flat = []
    for pts, tags in ways.values():
        b = tags.get("building")
        if not b or len(pts) < 3:
            continue
        lv = tags.get("building:levels", "1")
        if b in FLAT_BUILDINGS or (lv.isdigit() and int(lv) >= 3):
            xy = [project(*ll) for ll in pts]
            c = (int(sum(p[0] for p in xy) / len(xy)), int(sum(p[1] for p in xy) / len(xy)))
            if grid.get(*c) in (BUILDING, DOOR):
                flat.append(list(c))
    flat += [[x0 + ww // 2, y0 + hh // 2] for x0, y0, ww, hh, shed, fl, door in houses if fl]
    power = []
    for pts, tags in ways.values():
        if tags.get("power") in ("line", "minor_line"):
            cells = [[int(v) for v in project(*ll)] for ll in pts]
            cells = [c for c in cells if 2 <= c[0] < W - 2 and 2 <= c[1] < H - 2]
            if len(cells) >= 2:
                power.append({"kind": tags["power"], "pts": cells})

    props, gardens = place_props(grid, used | clearing, houses)

    out.save(os.path.join(MAPS, "overworld.png"))
    meta = {
        "source": "OpenStreetMap contributors, ODbL",
        "meters_per_tile": METERS_PER_TILE,
        "size": [W, H],
        "npcs": npc_meta,
        "flat_roofs": flat,
        "power": power,
        "props": props,
        "houses": houses,
        "gardens": gardens,
    }
    with open(os.path.join(MAPS, "overworld.json"), "w", encoding="utf-8") as f:
        json.dump(meta, f, ensure_ascii=False, indent=1)
    pc = {}
    for p in props:
        pc[p[0]] = pc.get(p[0], 0) + 1
    print("map %dx%d spawn=%s boss=%s reachable=%d npcs=%d %s props=%s houses=%d gardens=%d" % (W, H, spawn, boss_c, len(reach), len(npc_meta), counts, pc, len(houses), len(gardens)))


# minimum spacing (tiles) between two props of the same kind
PROP_SPACING = {"apple_tree": 5, "birch": 6, "well": 40, "stork_nest": 180, "haystack": 14, "bench": 1,
                "woodpile": 1, "barrel": 1, "doghouse": 1, "clothesline": 1,
                "bush": 1, "flower_clump": 1, "tall_grass": 1, "stump": 1, "sunflower": 1}
SOLID_PROPS = {"apple_tree", "birch", "well", "stork_nest", "haystack", "woodpile", "barrel", "doghouse", "bush", "stump"}
# ground clutter picked per grass cell: (name, weight); sunflowers only next to houses
DECOR = (("tall_grass", 40), ("flower_clump", 30), ("bush", 18), ("stump", 4), ("sunflower", 8))


def place_props(grid, avoid, houses):
    """Fruit trees in the yards, birches along the streets, wells, stork nests, haystacks, benches by doors."""
    rnd = random.Random(11)
    G = np.array(grid.g, dtype=np.uint8)
    house_d = ndimage.distance_transform_edt(~np.isin(G, (BUILDING, DOOR)))
    road_d = ndimage.distance_transform_edt(G != ROAD)
    near_block = ndimage.binary_dilation(np.isin(G, (ROAD, PATH, FENCE, BUILDING, DOOR, WATER, TREE, RAIL, BRIDGE, ROCK)))
    foot = np.zeros(G.shape, bool)
    occ = set()
    props = []

    blocking = np.isin(G, list(SOLID))

    def put(name, x, y):
        s = PROP_SPACING[name]
        key = (name, x // s, y // s)
        if not (2 <= x < W - 2 and 2 <= y < H - 2) or G[y, x] not in (GRASS, FLOWERS, FIELD):
            return False
        if key in occ or (x, y) in avoid or foot[max(0, y - 1):y + 2, max(0, x - 1):x + 2].any():
            return False
        # a solid prop never touches another obstacle, so it can't close a passage
        if name in SOLID_PROPS and blocking[y - 1:y + 2, x - 1:x + 2].any():
            return False
        occ.add(key)
        foot[max(0, y - 1):y + 2, max(0, x - 1):x + 2] = True
        props.append([name, x, y])
        return True

    gardens = []
    for x0, y0, ww, hh, shed, flat, door in houses:
        if shed or flat:
            continue
        if rnd.random() < 0.7:
            bw, bh = min(max(ww - 1, 3) + rnd.randrange(3), 10), rnd.choice((3, 4, 5, 6))
            for gx, gy in ((x0 + (ww - bw) // 2, y0 - 1 - bh), (x0 - 1 - bw, y0), (x0 + ww + 1, y0)):
                sl = (slice(gy - 1, gy + bh + 1), slice(gx - 1, gx + bw + 1))
                if gx < 2 or gy < 2 or gx + bw >= W - 2 or gy + bh >= H - 2:
                    continue
                if np.isin(G[gy:gy + bh, gx:gx + bw], (GRASS, FLOWERS)).all() and not foot[sl].any() and not blocking[sl].any():
                    foot[gy:gy + bh, gx:gx + bw] = True
                    gardens.append([gx, gy, bw, bh])
                    break
        side = (x0 - 2, x0 + ww + 1)
        for name, x, y in (("woodpile", side[rnd.random() < 0.5], y0 + hh - 1), ("barrel", side[rnd.random() < 0.5], y0),
                           ("doghouse", side[rnd.random() < 0.5], y0 + hh + 1), ("clothesline", x0 + ww // 2, y0 - 2)):
            if rnd.random() < 0.4:
                put(name, x, y)

    for y in range(2, H - 2):
        for x in range(2, W - 2):
            if G[y, x] == DOOR and G[y + 1, x] in (GRASS, PATH) and rnd.random() < 0.3 and G[y + 1, x + 2] == GRASS:
                put("bench", x + 2, y + 1)
    ys, xs = np.nonzero(np.isin(G, (GRASS, FLOWERS)) & ~near_block)
    order = list(range(len(xs)))
    rnd.shuffle(order)
    for i in order:
        x, y = int(xs[i]), int(ys[i])
        hd, rd, v = house_d[y, x], road_d[y, x], rnd.random()
        if 3 <= hd <= 8 and v < 0.0006:
            put("stork_nest", x, y)
        elif 3 <= hd <= 10 and v < 0.03:
            put("apple_tree", x, y)
        elif 2 <= rd <= 3 and hd > 2 and v < 0.03:
            put("birch", x, y)
        elif 2 <= hd <= 6 and v < 0.002:
            put("well", x, y)
    ys, xs = np.nonzero((G == FIELD) & ~near_block)
    for i in range(len(xs)):
        if rnd.random() < 0.002:
            put("haystack", int(xs[i]), int(ys[i]))
    names = [n for n, _ in DECOR]
    weights = [wt for _, wt in DECOR]
    ys, xs = np.nonzero(G == GRASS)
    order = list(range(len(xs)))
    rnd.shuffle(order)
    for i in order:
        x, y = int(xs[i]), int(ys[i])
        hd = house_d[y, x]
        if rnd.random() < (0.25 if hd <= 16 else 0.04):
            name = rnd.choices(names, weights)[0]
            if name == "sunflower" and hd > 6:
                name = "flower_clump"
            put(name, x, y)
    return props, gardens


def pick_boss_spot(grid, spawn):
    """Densest forest cell south-west of the spawn, not too far."""
    best, best_s = None, -1
    for y in range(spawn[1], H - 24, 8):
        for x in range(24, spawn[0], 8):
            d = math.hypot(x - spawn[0], y - spawn[1])
            if d < 200 or d > 900:
                continue
            s = sum(1 for dy in range(-20, 21, 5) for dx in range(-20, 21, 5) if grid.get(x + dx, y + dy) == TREE)
            if s > best_s:
                best, best_s = (x, y), s
    return best


if __name__ == "__main__":
    main()
