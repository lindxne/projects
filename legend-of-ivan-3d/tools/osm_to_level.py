#!/usr/bin/env python3
"""OpenStreetMap -> levels/khatezhino.json (+ khatezhino.bin) for «Легенда об Иване» (3D).

1 unit = 1 metre. X points east, Z points south, (0, 0) is the north-west corner of the bbox.

Input: tools/osm/api.osm, downloaded with
  curl -o tools/osm/api.osm "https://api.openstreetmap.org/api/0.6/map?bbox=27.265,53.893,27.350,53.928"

Output:
  levels/khatezhino.json  vector data: buildings, roads, fences, power lines, props, NPCs, enemies, pickups
  levels/khatezhino.bin   zlib(ground plane + deco plane + solid plane), one byte per square metre each, row by row
  levels/land.png, road.png, mask.png  ground colours and edge masks for the ground shader, 1 px = 1 m

Needs: numpy, scipy, pillow.
"""
import json
import math
import os
import random
import xml.etree.ElementTree as ET
import zlib

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage
from scipy.spatial import ConvexHull

HERE = os.path.dirname(os.path.abspath(__file__))
OSM = os.path.join(HERE, "osm", "api.osm")
OUT = os.path.join(HERE, "..", "levels")

LON0, LON1 = 27.284, 27.322
LAT0, LAT1 = 53.899, 53.919
MX = 111320.0 * math.cos(math.radians((LAT0 + LAT1) / 2))
MZ = 110574.0
W = int((LON1 - LON0) * MX)
H = int((LAT1 - LAT0) * MZ)
BORDER = 6

# ground plane
G_GRASS, G_FOREST, G_FIELD, G_SOIL, G_SAND, G_PAVED, G_WATER, G_MARSH, G_ASPHALT, G_DIRT, G_RAIL = range(11)
# deco plane
D_NONE, D_TREE, D_PINE, D_BUSH, D_TALL, D_FLOWER, D_ROCK, D_STUMP, D_REED, D_BIRCH, D_APPLE, D_OAK, D_SUNFLOWER, D_BERRY = range(14)

SPAWN_LL = (53.91255, 27.30786)  # сельсовет, ул. Центральная

ROADS = {  # highway -> (kind, width in metres)
    "trunk": ("m6", 9.0), "motorway": ("m6", 9.0), "trunk_link": ("asph", 6.0), "primary": ("asph", 7.5),
    "secondary": ("asph", 7.0), "secondary_link": ("asph", 5.0), "tertiary": ("asph", 6.5),
    "unclassified": ("asph", 6.0), "residential": ("asph", 6.0), "living_street": ("asph", 5.0), "road": ("asph", 5.0),
    "service": ("dirt", 3.6), "track": ("dirt", 3.0), "pedestrian": ("path", 3.0),
    "footway": ("path", 1.6), "path": ("path", 1.4), "cycleway": ("path", 1.6), "steps": ("path", 1.4),
}
UNPAVED = {"unpaved", "dirt", "ground", "gravel", "sand", "compacted", "fine_gravel", "earth", "grass", "mud"}
PAVED = {"asphalt", "paved", "concrete", "paving_stones", "sett", "concrete:plates"}
FLAT_BUILDINGS = {"apartments", "warehouse", "industrial", "retail", "commercial", "kindergarten", "school", "garages",
                  "fire_station", "church", "construction"}

# (lat, lon, name, lines)
NPCS = [
    (53.91272, 27.30786, "Председатель", ["Иван! Сельсовет на тебя надеется.", "Слизни уже до Минской улицы доползли. Разберись, а?"]),
    (53.91264, 27.30760, "Почтальонша", ["Посылок сегодня нет. Почту слизни обслюнявили.", "Король их, говорят, в лесу на юго-западе засел."]),
    (53.91225, 27.30830, "Аптекарша", ["Сердечки на дороге видел? Бери, они лечат.", "А от слизи на кроссовках у меня таблеток нет."]),
    (53.91228, 27.30868, "Фельдшер", ["Опять с синяками? Ну ты даёшь.", "Сердечко нашёл — считай, вылечился."]),
    (53.91344, 27.30865, "Библиотекарша", ["В летописи написано: слизни приходят раз в сто лет.", "И уходят, только когда их королю дадут микрофоном по голове."]),
    (53.91343, 27.30880, "Диджей из клуба", ["Классный у тебя микрофон.", "Давай, покажи им, как он звучит. По голове."]),
    (53.90987, 27.30713, "Кассирша из Евроопта", ["Пакет нужен?", "Монеты по всей деревне валяются, собирай, пригодятся."]),
    (53.91134, 27.30974, "Продавщица из Копеечки", ["Хлеба нет. Молока нет. Слизни всё съели.", "Принеси хоть монет, что ли."]),
    (53.91129, 27.30740, "Продавец из Дароши", ["Ты тот самый Иван?", "Говорят, ты один можешь спасти Хатежино."]),
    (53.91252, 27.30548, "Воспитательница", ["Детей в садик не пускаем, во дворе слизни.", "Ты уж постарайся, Иван."]),
    (53.91137, 27.30400, "Шиномонтажник", ["Колёса слизни прокусили. Всем четырём машинам на улице.", "Гоблины в лесу ещё хуже. Не заходи туда без сердечек."]),
    (53.90964, 27.30600, "Тётка из ЖКХ", ["Трубу опять прорвало.", "А, это не труба. Это слизень. Уберёшь?"]),
    (53.91876, 27.30111, "Официантка из Ялинки", ["Столик на одного?", "За дорогой М-6 гуляют лучники, осторожно."]),
    (53.90863, 27.28725, "Дед у дуба", ["Этому дубу сотни лет.", "Король Слизней ещё при моём деде тут шастал."]),
    (53.91189, 27.28805, "Парень в Кропке", ["Э, слышь, Иван, есть чё?", "Ладно, иди, герой. Только Короля этого завали."]),
    (53.91362, 27.30624, "Девушка из Озона", ["Заказ на имя Иван? Микрофон уже выдали, вроде.", "Тогда иди воюй."]),
    (53.91339, 27.30763, "Бабушка Нина", ["Внучек, покушай перед подвигом!", "...Ладно, держи хотя бы совет: лучники стреляют, держись от них сбоку."]),
    (53.91235, 27.30830, "Бариста из Varka", ["Капучино на овсяном? У нас в Хатежино всё есть.", "Высокую траву коси микрофоном, в ней монеты бывают."]),
    (53.91180, 27.30790, "Дядя Коля", ["Я горшки у калитки поставил, а ты их не кидай!", "...Ну ладно, кидай. В слизней только. Кнопка E."]),
    (53.91290, 27.30900, "Баба Валя", ["Куры у меня третий день не несутся. Слизней боятся.", "Перекатывайся от них, внучек. На K. Я в молодости так делала."]),
]
# villagers placed by what is on the map: (anchor, name, lines)
NPCS_AUTO = [
    ("church", "Батюшка", ["Мир тебе, Иван.", "Слизь — она не от лукавого. Она от Короля. Иди с Богом."]),
    ("pond", "Рыбак", ["Тс-с! Клюёт.", "А, нет, это слизень. Третий за утро."]),
    ("rail", "Дежурная по переезду", ["Электричка на Минск ушла. Следующая завтра.", "Через пути переходи аккуратно, там скелеты шастают."]),
    ("field", "Тракторист", ["Трактор заглох. Слизь в карбюраторе.", "В полях лучники. Щит подними — кнопка K, когда стоишь."]),
]
OLDMAN_LINES = ["Опасно идти одному! Возьми это.", "Это микрофон. Бей им слизней: J или Пробел. Подержи кнопку — ударишь по кругу.",
                "Король Слизней сидит на поляне в лесу, на юго-западе. Туда ведёт тропа."]
OLDMAN_AFTER = ["Микрофон не потеряй. И петь в него не обязательно.", "Иди на юго-запад, в лес. Король там."]

# POI -> short sign on the building
SIGNS = [
    (("amenity", "townhall"), "Сельсовет"), (("amenity", "post_office"), "Почта"), (("amenity", "pharmacy"), "Аптека"),
    (("amenity", "doctors"), "Амбулатория"), (("amenity", "library"), "Библиотека"), (("amenity", "arts_centre"), "Клуб"),
    (("amenity", "kindergarten"), "Детский сад"), (("amenity", "place_of_worship"), "Храм"), (("shop", "car_repair"), "Шиномонтаж"),
    (("shop", "tyres"), "Шины"), (("amenity", "police"), "Милиция"),
]
SIGN_NAMES = {"Евроопт Market": "Евроопт", "Копеечка": "Копеечка", "Дароша": "Дароша", "Ялинка": "Ялинка", "Varka": "Varka",
              "Ozon outpost": "Ozon", "Wildberries outpost": "Wildberries", "Торговая сеть ТехноНИКОЛЬ": "ТехноНИКОЛЬ",
              "Коттедж-сауна \"Grand Chill\"": "Сауна"}


LAND_PAL = {G_GRASS: (98, 176, 58), G_FOREST: (66, 148, 58), G_FIELD: (232, 200, 92), G_SOIL: (150, 104, 70),
            G_SAND: (240, 220, 150), G_MARSH: (104, 150, 84)}
ROAD_PAL = {G_ASPHALT: (150, 150, 158), G_DIRT: (238, 190, 108), G_RAIL: (150, 132, 116), G_PAVED: (206, 200, 190)}


def sdf(mask, scale=24.0):
    """Signed distance to the mask edge in metres -> 0..255 (128 = edge, brighter inside)."""
    d = ndimage.distance_transform_edt(mask) - ndimage.distance_transform_edt(~mask)
    d = np.where(d > 0, d - 0.5, d + 0.5)
    d = ndimage.gaussian_filter(d.astype(np.float32), 0.7)
    return np.clip(128 + d * scale, 0, 255).astype(np.uint8)


def write_textures(ground, nrnd):
    """Ground look for the shader, 1 px = 1 m: land.png (soft colours), road.png (road colours), mask.png (R grass, G water, B road)."""
    road = np.isin(ground, list(ROAD_PAL))
    water = ground == G_WATER
    land_ok = ~road & ~water
    idx = ndimage.distance_transform_edt(~land_ok, return_indices=True)[1]
    gl = ground[idx[0], idx[1]]
    land = np.zeros((H, W, 3), np.float32)
    for g, c in LAND_PAL.items():
        land[gl == g] = c
    n = ndimage.gaussian_filter(nrnd.random((H, W)).astype(np.float32), 5)
    n = (n - n.mean()) / n.std()
    land *= (1.0 + 0.05 * np.clip(n, -2, 2))[:, :, None]
    land = ndimage.gaussian_filter(land, (0.8, 0.8, 0))
    Image.fromarray(np.clip(land, 0, 255).astype(np.uint8)).save(os.path.join(OUT, "land.png"), optimize=True)
    idx = ndimage.distance_transform_edt(~road, return_indices=True)[1]
    gr = ground[idx[0], idx[1]]
    rimg = np.zeros((H, W, 3), np.uint8)
    for g, c in ROAD_PAL.items():
        rimg[gr == g] = c
    rimg = ndimage.gaussian_filter(rimg.astype(np.float32), (1.0, 1.0, 0)).astype(np.uint8)
    Image.fromarray(rimg).save(os.path.join(OUT, "road.png"), optimize=True)
    mask = np.dstack([sdf(gl == G_GRASS, 60.0), sdf(water), sdf(road)])
    Image.fromarray(mask).save(os.path.join(OUT, "mask.png"), optimize=True)


def project(lat, lon):
    return ((lon - LON0) * MX, (LAT1 - lat) * MZ)


def load():
    root = ET.parse(OSM).getroot()
    nodes, node_tags = {}, []
    for n in root.iter("node"):
        p = project(float(n.get("lat")), float(n.get("lon")))
        nodes[n.get("id")] = p
        tags = {t.get("k"): t.get("v") for t in n.findall("tag")}
        if tags:
            node_tags.append((p, tags))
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
        rels.append((tags, join_rings([ways[i][0] for i in outer if i in ways]), join_rings([ways[i][0] for i in inner if i in ways])))
    return ways, rels, node_tags


def join_rings(parts):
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


def in_box(pts, m=30):
    return any(-m <= x <= W + m and -m <= z <= H + m for x, z in pts)


def poly_area(xy):
    return abs(sum(x0 * y1 - x1 * y0 for (x0, y0), (x1, y1) in zip(xy, xy[1:] + xy[:1]))) / 2


def centroid(xy):
    return (sum(p[0] for p in xy) / len(xy), sum(p[1] for p in xy) / len(xy))


def min_rect(xy):
    """Minimum-area bounding rectangle: (area, centre, (len along angle, other side), angle)."""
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


class Raster:
    """Draws vector shapes into boolean masks of the map size."""

    @staticmethod
    def polys(rings, holes=()):
        im = Image.new("L", (W, H), 0)
        d = ImageDraw.Draw(im)
        for r in rings:
            if len(r) >= 3:
                d.polygon([(x, z) for x, z in r], fill=1, outline=1)
        for r in holes:
            if len(r) >= 3:
                d.polygon([(x, z) for x, z in r], fill=0)
        return np.array(im, dtype=bool)

    @staticmethod
    def lines(lines):
        """lines: [(pts, width)]"""
        im = Image.new("L", (W, H), 0)
        d = ImageDraw.Draw(im)
        for pts, w in lines:
            if len(pts) < 2:
                continue
            wi = max(1, int(round(w)))
            d.line([(x, z) for x, z in pts], fill=1, width=wi)
            if wi > 2:
                r = wi / 2
                for x, z in pts:
                    d.ellipse((x - r, z - r, x + r, z + r), fill=1)
        return np.array(im, dtype=bool)


def rect_corners(cx, cz, w, d, a):
    ca, sa = math.cos(a), math.sin(a)
    return [(cx + ca * lx - sa * lz, cz + sa * lx + ca * lz) for lx, lz in ((-w / 2, -d / 2), (w / 2, -d / 2), (w / 2, d / 2), (-w / 2, d / 2))]


def rect_cells(cx, cz, w, d, a, grow=0.0):
    """Cells touched by a rotated rectangle (conservative)."""
    cs = rect_corners(cx, cz, w + 2 * grow, d + 2 * grow, a)
    x0, x1 = int(math.floor(min(p[0] for p in cs))), int(math.floor(max(p[0] for p in cs)))
    z0, z1 = int(math.floor(min(p[1] for p in cs))), int(math.floor(max(p[1] for p in cs)))
    ca, sa = math.cos(a), math.sin(a)
    out = []
    for z in range(z0, z1 + 1):
        for x in range(x0, x1 + 1):
            dx, dz = x + 0.5 - cx, z + 0.5 - cz
            lx, lz = ca * dx + sa * dz, -sa * dx + ca * dz
            if abs(lx) <= w / 2 + grow + 0.71 and abs(lz) <= d / 2 + grow + 0.71:
                out.append((x, z))
    return out


def simplify(pts, eps):
    """Douglas-Peucker."""
    if len(pts) < 3:
        return list(pts)
    a, b = np.array(pts[0]), np.array(pts[-1])
    ab = b - a
    n = np.hypot(*ab)
    best, bi = -1.0, 0
    for i in range(1, len(pts) - 1):
        p = np.array(pts[i]) - a
        d = abs(ab[0] * p[1] - ab[1] * p[0]) / n if n > 1e-9 else np.hypot(*p)
        if d > best:
            best, bi = d, i
    if best <= eps:
        return [pts[0], pts[-1]]
    return simplify(pts[:bi + 1], eps)[:-1] + simplify(pts[bi:], eps)


def resample(pts, step):
    """Points every `step` metres along a polyline, with the distance from its start."""
    out, acc = [], 0.0
    for (x0, z0), (x1, z1) in zip(pts, pts[1:]):
        L = math.hypot(x1 - x0, z1 - z0)
        if L < 1e-6:
            continue
        n = max(1, int(L / step))
        for i in range(n):
            t = i / n
            out.append((x0 + (x1 - x0) * t, z0 + (z1 - z0) * t, acc + L * t))
        acc += L
    if pts:
        out.append((pts[-1][0], pts[-1][1], acc))
    return out


def clip_line(pts, m=2.0):
    """Split a polyline into runs that stay inside the map."""
    runs, cur = [], []
    for x, z, _ in resample(pts, 4.0):
        if m <= x <= W - m and m <= z <= H - m:
            cur.append((x, z))
        else:
            if len(cur) > 1:
                runs.append(cur)
            cur = []
    if len(cur) > 1:
        runs.append(cur)
    return [simplify(r, 0.25) for r in runs]


def r1(v):
    return round(float(v), 1)


def rp(pts):
    return [[r1(x), r1(z)] for x, z in pts]


def main():
    rnd = random.Random(7)
    nrnd = np.random.default_rng(7)
    ways, rels, node_tags = load()
    inside = lambda x, z: 0 <= int(x) < W and 0 <= int(z) < H

    # ------------------------------------------------------------------ ground
    ground = np.zeros((H, W), np.uint8)
    area_sets = {G_FOREST: ([], []), G_FIELD: ([], []), G_SAND: ([], []), G_PAVED: ([], []), G_WATER: ([], []), G_MARSH: ([], [])}

    def area_kind(t):
        if t.get("natural") == "water" or t.get("landuse") in ("reservoir", "basin"):
            return G_WATER
        if t.get("natural") in ("wood",) or t.get("landuse") == "forest":
            return G_FOREST
        if t.get("natural") == "wetland":
            return G_MARSH
        if t.get("landuse") in ("farmland", "orchard"):
            return G_FIELD
        if t.get("landuse") in ("industrial", "commercial", "retail", "garages", "railway") or t.get("amenity") in ("parking", "marketplace", "fuel"):
            return G_PAVED
        if t.get("leisure") in ("pitch", "playground"):
            return G_SAND
        return None

    for pts, tags in ways.values():
        k = area_kind(tags)
        if k is not None and len(pts) >= 4 and pts[0] == pts[-1] and in_box(pts, 0):
            area_sets[k][0].append(pts)
    for tags, outer, inner in rels:
        k = area_kind(tags)
        if k is not None:
            area_sets[k][0].extend(outer)
            area_sets[k][1].extend(inner)
    for k in (G_FIELD, G_PAVED, G_SAND, G_FOREST, G_MARSH, G_WATER):
        ground[Raster.polys(*area_sets[k])] = k
    scrub = Raster.polys([pts for pts, t in ways.values() if t.get("natural") in ("scrub", "heath") and len(pts) >= 4])

    # drains and ditches
    drains = [(pts, 2.0) for pts, t in ways.values() if t.get("waterway") in ("drain", "ditch", "stream", "canal") and in_box(pts, 0)]
    ground[Raster.lines(drains)] = G_WATER
    # marsh puddles
    marsh = ground == G_MARSH
    blobs = ndimage.gaussian_filter(nrnd.random((H, W)).astype(np.float32), 2.5)
    ground[marsh & (blobs > 0.535)] = G_WATER

    # ------------------------------------------------------------------ roads
    roads = []  # {"k", "w", "p"}
    rail_pts = []
    for pts, tags in ways.values():
        if not in_box(pts, 0) or tags.get("area") == "yes":
            continue
        hw = tags.get("highway")
        if hw in ROADS:
            kind, w = ROADS[hw]
            surf = tags.get("surface", "")
            if kind == "asph" and surf in UNPAVED:
                kind = "dirt"
            elif kind == "dirt" and surf in PAVED:
                kind = "asph"
            for run in clip_line(pts):
                roads.append({"k": kind, "w": w, "p": run})
        elif tags.get("railway") == "rail":
            for run in clip_line(pts):
                roads.append({"k": "rail", "w": 3.4, "p": run})
                rail_pts.extend(run)
    order = {"path": 0, "dirt": 1, "rail": 2, "asph": 3, "m6": 4}
    gcode = {"path": G_DIRT, "dirt": G_DIRT, "rail": G_RAIL, "asph": G_ASPHALT, "m6": G_ASPHALT}
    for kind in sorted(order, key=order.get):
        m = Raster.lines([(r["p"], r["w"] + (1.5 if kind == "rail" else 0)) for r in roads if r["k"] == kind])
        ground[m] = gcode[kind]
    road_mask = np.isin(ground, (G_ASPHALT, G_DIRT, G_RAIL))
    car_road = Raster.lines([(r["p"], r["w"]) for r in roads if r["k"] in ("asph", "m6", "dirt")])
    road_d, road_idx = ndimage.distance_transform_edt(~car_road, return_indices=True)

    # ------------------------------------------------------------------ buildings
    bpolys = [(pts[:-1], tags) for pts, tags in ways.values()
              if tags.get("building") and len(pts) >= 4 and pts[0] == pts[-1] and in_box(pts, -8)]
    for tags, outer, inner in rels:
        if tags.get("building"):
            bpolys += [(ring[:-1], tags) for ring in outer if len(ring) >= 4 and in_box(ring, -8)]
    bpolys = [(xy, t) for xy, t in bpolys if all(BORDER + 2 < x < W - BORDER - 2 and BORDER + 2 < z < H - BORDER - 2 for x, z in xy)]

    # shop / amenity signs: POI nodes and named building ways
    pois = []
    for p, t in node_tags:
        s = SIGN_NAMES.get(t.get("name", ""))
        for (k, v), text in SIGNS:
            if t.get(k) == v:
                s = s or text
        if s and inside(*p):
            pois.append((p, s))

    buildings = []
    bmask = np.zeros((H, W), bool)
    for bi, (xy, tags) in enumerate(bpolys):
        ar = poly_area(xy)
        if ar < 4:
            continue
        lv = tags.get("building:levels", "")
        levels = int(lv) if lv.isdigit() else 0
        kind = tags.get("building")
        r = min_rect(xy)
        boxy = r is not None and r[0] > 0 and ar / r[0] >= 0.78 and max(r[2]) <= 46
        flat = kind in FLAT_BUILDINGS or levels >= 3 or ar >= 260 or tags.get("shop") or tags.get("amenity")
        b = {"st": rnd.randrange(1 << 16)}
        if boxy:
            _, ctr, dims, a = r
            b["c"] = [r1(ctr[0]), r1(ctr[1])]
            b["s"] = [r1(dims[0]), r1(dims[1])]
            b["r"] = round(a, 3)
        else:
            b["p"] = rp(xy)
            flat = True
        if flat:
            b["t"] = "block"
            b["lv"] = levels if levels else (2 if kind == "apartments" else 1)
        elif ar < 56:
            b["t"] = "shed"
        else:
            b["t"] = "house"
            b["lv"] = 2 if levels >= 2 else 1
        signs = []
        s = SIGN_NAMES.get(tags.get("name", ""))
        for (k, v), text in SIGNS:
            if tags.get(k) == v:
                s = s or text
        if s:
            signs.append(s)
        cx, cz = centroid(xy)
        for p, text in pois:
            if math.hypot(p[0] - cx, p[1] - cz) < max(8.0, math.sqrt(ar) * 0.75) and text not in signs:
                signs.append(text)
        if signs:
            b["sign"] = signs[:3]
            if b["t"] != "block":
                b["t"] = "block"
                b["lv"] = 1
        b["_xy"] = xy
        b["_ar"] = ar
        buildings.append(b)
    for b in buildings:
        foot = rect_corners(b["c"][0], b["c"][1], b["s"][0], b["s"][1], b["r"]) if "c" in b else b["_xy"]
        b["_foot"] = foot
    bmask = Raster.polys([b["_foot"] for b in buildings])
    home_mask = Raster.polys([b["_foot"] for b in buildings if b["t"] != "block"])
    ground[bmask & np.isin(ground, (G_WATER, G_FOREST, G_MARSH))] = G_GRASS
    bsolid = ndimage.binary_dilation(bmask, iterations=1)
    home_d = ndimage.distance_transform_edt(~home_mask)
    build_d = ndimage.distance_transform_edt(~bmask)

    # occupancy (nothing new may be placed here) and solid (blocks walking)
    solid = bsolid | (ground == G_WATER)
    solid[:BORDER, :] = solid[-BORDER:, :] = True
    solid[:, :BORDER] = solid[:, -BORDER:] = True
    occ = solid | road_mask

    # doors: the wall that looks at the nearest street; a path from the porch to the road
    door_paths = []

    def free_line(x0, z0, x1, z1):
        n = int(math.hypot(x1 - x0, z1 - z0) * 2) + 1
        for i in range(n + 1):
            x, z = x0 + (x1 - x0) * i / n, z0 + (z1 - z0) * i / n
            if not inside(x, z) or solid[int(z), int(x)]:
                return False
        return True

    def bfs_path(sx, sz, reach=60):
        from collections import deque
        s = (int(sx), int(sz))
        prev = {s: None}
        q = deque([s])
        while q:
            c = q.popleft()
            if car_road[c[1], c[0]]:
                out = []
                while c is not None:
                    out.append((c[0] + 0.5, c[1] + 0.5))
                    c = prev[c]
                return out[::-1]
            if abs(c[0] - s[0]) + abs(c[1] - s[1]) > reach:
                continue
            for dx, dz in ((0, 1), (1, 0), (-1, 0), (0, -1)):
                n = (c[0] + dx, c[1] + dz)
                if n not in prev and inside(*n) and not solid[n[1], n[0]]:
                    prev[n] = c
                    q.append(n)
        return None

    for b in buildings:
        if b["t"] == "shed" and b["_ar"] < 16:
            continue
        foot = b["_foot"]
        cx, cz = centroid(foot)
        best = None
        for i in range(len(foot)):
            (x0, z0), (x1, z1) = foot[i], foot[(i + 1) % len(foot)]
            L = math.hypot(x1 - x0, z1 - z0)
            if L < 2.4:
                continue
            nx, nz = (z1 - z0) / L, -(x1 - x0) / L
            mx_, mz_ = (x0 + x1) / 2, (z0 + z1) / 2
            if (mx_ - cx) * nx + (mz_ - cz) * nz < 0:
                nx, nz = -nx, -nz
            t = 0.5
            if b["t"] == "house" and L > 6:
                t = 0.5 + (((b["st"] >> 3) % 100) / 100.0 - 0.5) * 0.5
            dx_, dz_ = x0 + (x1 - x0) * t, z0 + (z1 - z0) * t
            fx, fz = dx_ + nx * 2.2, dz_ + nz * 2.2
            if not inside(fx, fz) or solid[int(fz), int(fx)]:
                continue
            score = road_d[int(fz), int(fx)] - min(L, 12) * 0.3
            if best is None or score < best[0]:
                best = (score, dx_, dz_, nx, nz, fx, fz)
        if best is None:
            continue
        _, dx_, dz_, nx, nz, fx, fz = best
        b["door"] = [r1(dx_), r1(dz_), round(nx, 3), round(nz, 3)]
        if road_d[int(fz), int(fx)] > 70:
            continue
        tz, tx = road_idx[:, int(fz), int(fx)]
        ex, ez = tx + 0.5, tz + 0.5
        if free_line(fx, fz, ex, ez):
            path = [(dx_ + nx * 0.6, dz_ + nz * 0.6), (fx, fz), (ex, ez)]
        else:
            p = bfs_path(fx, fz)
            if p is None:
                continue
            path = [(dx_ + nx * 0.6, dz_ + nz * 0.6)] + simplify(p, 0.8)
        door_paths.append(path)
        roads.append({"k": "path", "w": 1.3, "p": path})
    pm = Raster.lines([(p, 2) for p in door_paths])
    ground[pm & ~road_mask & ~bmask] = G_DIRT
    walk_mask = road_mask | pm
    occ |= pm

    # ------------------------------------------------------------------ fences
    gate_nodes = [p for p, t in node_tags if t.get("barrier") in ("gate", "lift_gate", "entrance") and inside(*p)]
    walk_wide = ndimage.binary_dilation(walk_mask, iterations=1)
    fences = []
    fence_lines = []
    for pts, tags in ways.values():
        if tags.get("barrier") not in ("fence", "wall") or not in_box(pts, 0):
            continue
        rs = resample(pts, 0.5)
        total = rs[-1][2] if rs else 0
        if total < 3:
            continue
        seed = rnd.randrange(1 << 16)
        gate_at = [total * (0.3 + 0.4 * rnd.random())] if total > 14 else []
        k = 1
        while total > 40 * k:
            gate_at.append(gate_at[0] + 34 * k if gate_at[0] + 34 * k < total - 3 else gate_at[0] - 34 * k)
            k += 1
        cur = []
        runs = []
        for x, z, s in rs:
            ok = BORDER < x < W - BORDER and BORDER < z < H - BORDER
            if ok:
                ix, iz = int(x), int(z)
                ok = home_d[iz, ix] <= 16 and not walk_wide[iz, ix] and not bmask[iz, ix] and ground[iz, ix] != G_WATER
                ok = ok and all(abs(s - g) > 1.4 for g in gate_at)
                ok = ok and all(math.hypot(x - gx, z - gz) > 1.6 for gx, gz in gate_nodes)
            if ok:
                cur.append((x, z))
            else:
                if len(cur) >= 5:
                    runs.append(cur)
                cur = []
        if len(cur) >= 5:
            runs.append(cur)
        style = seed % 10
        style = 0 if style < 3 else (1 if style < 7 else (2 if style < 9 else 3))  # stone / picket / hedge / rail
        for run in runs:
            sp = simplify(run, 0.15)
            fences.append({"s": style, "c": seed % 7, "p": rp(sp)})
            fence_lines.append((sp, 2))
    fmask = Raster.lines(fence_lines)
    solid |= fmask
    occ |= fmask

    # ------------------------------------------------------------------ deco plane, props
    deco = np.zeros((H, W), np.uint8)
    props = []
    pots = []

    def cells_free(cells, need_ground=(G_GRASS,)):
        for x, z in cells:
            if not (BORDER <= x < W - BORDER and BORDER <= z < H - BORDER) or occ[z, x] or ground[z, x] not in need_ground:
                return False
        return True

    def put_rect(kind, cx, cz, w, d, a, is_solid, extra=(), margin=0.6, need=(G_GRASS,)):
        cells = rect_cells(cx, cz, w, d, a, margin)
        if not cells_free(cells, need):
            return False
        for x, z in cells:
            occ[z, x] = True
        if is_solid:
            for x, z in rect_cells(cx, cz, w, d, a, 0.0):
                solid[z, x] = True
        props.append([kind, r1(cx), r1(cz), int(round(math.degrees(a))) % 360] + list(extra))
        return True

    def put_deco(code, x, z, is_solid, spread=1):
        x, z = int(x), int(z)
        if not (BORDER + 1 <= x < W - BORDER - 1 and BORDER + 1 <= z < H - BORDER - 1):
            return False
        sl = (slice(z - spread, z + spread + 1), slice(x - spread, x + spread + 1))
        if occ[sl].any() or ground[z, x] not in (G_GRASS, G_FIELD):
            return False
        occ[sl] = True
        deco[z, x] = code
        if is_solid:
            solid[z, x] = True
        return True

    spawn_xy = project(*SPAWN_LL)
    # keep the start area tidy
    sx0, sz0 = int(spawn_xy[0]), int(spawn_xy[1])

    yard_n = 0
    for b in buildings:
        if b["t"] != "house" or "c" not in b:
            continue
        cx, cz = b["c"]
        w, d = b["s"]
        a = b["r"]
        ca, sa = math.cos(a), math.sin(a)

        def loc(lx, lz):
            return cx + ca * lx - sa * lz, cz + sa * lx + ca * lz

        def ring_pos(gap_lo, gap_hi, pw, pd):
            """Random spot beside the house, `gap` metres from a wall, aligned with it."""
            side = rnd.randrange(4)
            gap = rnd.uniform(gap_lo, gap_hi)
            if side < 2:
                lx = (w / 2 + gap + pd / 2) * (1 if side == 0 else -1)
                lz = rnd.uniform(-d / 2 - 3, d / 2 + 3)
                return loc(lx, lz) + (a + math.pi / 2,)
            lz = (d / 2 + gap + pd / 2) * (1 if side == 2 else -1)
            lx = rnd.uniform(-w / 2 - 3, w / 2 + 3)
            return loc(lx, lz) + (a,)

        def attempt(kind, pw, pd, is_solid, prob, extra=(), gap=(1.2, 9.0), tries=10, margin=0.6):
            if rnd.random() > prob:
                return False
            for _ in range(tries):
                x, z, ang = ring_pos(gap[0], gap[1], pw, pd)
                if put_rect(kind, x, z, pw, pd, ang, is_solid, extra, margin):
                    return True
            return False

        for _ in range(rnd.choice((1, 2, 2, 3))):
            bw, bd = rnd.choice((3, 4, 5, 6)), rnd.choice((4, 5, 6, 8))
            attempt("bed", bw, bd, False, 1.0, (bw, bd, rnd.randrange(3)), (2.0, 10.0))
        attempt("greenhouse", 3.0, 6.0, True, 0.3)
        attempt("woodpile", 2.6, 1.0, True, 0.55, gap=(1.1, 3.0), margin=0.1, tries=16)
        attempt("barrel", 0.9, 0.9, True, 0.5, gap=(1.1, 1.6), margin=0.0, tries=16)
        attempt("doghouse", 1.2, 1.4, True, 0.35, gap=(1.0, 5.0))
        attempt("clothesline", 4.0, 0.6, False, 0.45, gap=(2.0, 7.0))
        attempt("well", 1.6, 1.6, True, 0.16, gap=(2.5, 8.0))
        attempt("coop", 2.2, 1.8, True, 0.22, gap=(3.0, 9.0))
        attempt("flowerbed", 2.4, 1.0, False, 0.7, (rnd.randrange(4),), gap=(1.0, 1.5), margin=0.0, tries=16)
        attempt("flowerbed", 2.4, 1.0, False, 0.4, (rnd.randrange(4),), gap=(1.0, 1.5), margin=0.0, tries=16)
        if "door" in b:
            dx_, dz_, nx, nz = b["door"]
            tx_, tz_ = -nz, nx
            if rnd.random() < 0.5:
                s = rnd.choice((-1, 1))
                put_rect("bench", dx_ + nx * 0.9 + tx_ * 2.3 * s, dz_ + nz * 0.9 + tz_ * 2.3 * s, 1.6, 0.6, math.atan2(tz_, tx_), True)
            for s in (-1, 1):
                if rnd.random() < 0.3:
                    px, pz = dx_ + nx * 1.0 + tx_ * 1.3 * s, dz_ + nz * 1.0 + tz_ * 1.3 * s
                    if inside(px, pz) and not occ[int(pz), int(px)]:
                        occ[int(pz), int(px)] = True
                        pots.append(["pot", r1(px), r1(pz)])
        for code, n, lo, hi in ((D_APPLE, rnd.randrange(1, 4), 3, 12), (D_BERRY, rnd.randrange(0, 3), 2, 9), (D_SUNFLOWER, rnd.randrange(0, 4), 1, 6)):
            for _ in range(n):
                for _try in range(6):
                    x, z, _a = ring_pos(lo, hi, 1, 1)
                    if put_deco(code, x, z, code == D_APPLE, 1 if code != D_SUNFLOWER else 0):
                        break
        yard_n += 1

    # birches along the streets and OSM tree rows, big oaks on mapped single trees
    for r in roads:
        if r["k"] != "asph":
            continue
        side = 1
        for i, (x, z, s) in enumerate(resample(r["p"], 11.0)[1:-1]):
            j = min(range(len(r["p"]) - 1), key=lambda k: abs((r["p"][k][0] + r["p"][k + 1][0]) / 2 - x) + abs((r["p"][k][1] + r["p"][k + 1][1]) / 2 - z))
            (x0, z0), (x1, z1) = r["p"][j], r["p"][j + 1]
            L = math.hypot(x1 - x0, z1 - z0) or 1
            nx, nz = -(z1 - z0) / L, (x1 - x0) / L
            off = r["w"] / 2 + 2.6
            put_deco(D_BIRCH, x + nx * off * side, z + nz * off * side, True)
            side = -side
    for pts, t in ways.values():
        if t.get("natural") == "tree_row":
            for x, z, _ in resample(pts, 6.0):
                if inside(x, z):
                    put_deco(D_BIRCH, x, z, True)
    for p, t in node_tags:
        if t.get("natural") == "tree" and inside(*p):
            put_deco(D_OAK, p[0], p[1], True)

    # street poles with wires and stork nests; OSM power lines
    power = []
    for pts, t in ways.values():
        if t.get("power") in ("line", "minor_line") and in_box(pts, 0):
            step = 90.0 if t["power"] == "line" else 45.0
            chain = []
            for x, z, _ in resample(pts, step):
                if BORDER + 3 < x < W - BORDER - 3 and BORDER + 3 < z < H - BORDER - 3:
                    ix, iz = int(x), int(z)
                    if not bsolid[iz, ix] and ground[iz, ix] != G_WATER and not road_mask[iz, ix]:
                        solid[iz, ix] = True
                        occ[iz - 1:iz + 2, ix - 1:ix + 2] = True
                        chain.append([r1(x), r1(z), 0])
            if len(chain) > 1:
                power.append({"k": "tower" if t["power"] == "line" else "pole", "p": chain})
    n_stork = 0
    for r in roads:
        if r["k"] != "asph" or r["w"] > 7.0:
            continue
        chain = []
        rs = resample(r["p"], 38.0)
        for i, (x, z, s) in enumerate(rs):
            j = min(i, len(rs) - 2)
            dx_, dz_ = rs[j + 1][0] - rs[j][0], rs[j + 1][1] - rs[j][1]
            L = math.hypot(dx_, dz_) or 1
            px, pz = x + dz_ / L * (r["w"] / 2 + 1.4), z - dx_ / L * (r["w"] / 2 + 1.4)
            ix, iz = int(px), int(pz)
            if not (BORDER + 3 < px < W - BORDER - 3 and BORDER + 3 < pz < H - BORDER - 3) or occ[iz, ix] or deco[iz, ix]:
                continue
            stork = 1 if rnd.random() < 0.09 else 0
            n_stork += stork
            solid[iz, ix] = True
            occ[iz - 1:iz + 2, ix - 1:ix + 2] = True
            chain.append([r1(ix + 0.5), r1(iz + 0.5), stork])
        if len(chain) > 1:
            power.append({"k": "pole", "p": chain})

    # ------------------------------------------------------------------ boss clearing in the south-west forest
    spawn_c = (int(spawn_xy[0]), int(spawn_xy[1]))
    walk_d0 = ndimage.distance_transform_edt(~walk_mask)
    forest = ground == G_FOREST
    dens = ndimage.uniform_filter(forest.astype(np.float32), 90)
    best, best_s = None, -1
    for z in range(spawn_c[1] + 100, H - 70, 12):
        for x in range(70, spawn_c[0] - 100, 12):
            dd = math.hypot(x - spawn_c[0], z - spawn_c[1])
            if dd < 500 or walk_d0[z, x] < 110 or build_d[z, x] < 60:
                continue
            s = dens[z, x] - dd * 0.00012
            if s > best_s:
                best, best_s = (x, z), s
    bx, bz = best
    BOSS_R = 15
    yy, xx = np.ogrid[:H, :W]
    bd = np.hypot(xx - bx, yy - bz)
    clearing = bd <= BOSS_R
    ground[bd <= BOSS_R + 7] = G_FOREST
    ground[clearing] = G_GRASS

    # ------------------------------------------------------------------ forest trees
    walk_d = ndimage.distance_transform_edt(~walk_mask)
    forest = ground == G_FOREST
    forest_in = ndimage.distance_transform_edt(forest)
    STEP = 2.7
    gx, gz = np.meshgrid(np.arange(BORDER, W - BORDER, STEP), np.arange(BORDER, H - BORDER, STEP))
    gx = gx + (np.arange(gx.shape[0])[:, None] % 2) * STEP / 2
    jx = (gx + nrnd.uniform(-0.7, 0.7, gx.shape)).astype(int).clip(BORDER + 1, W - BORDER - 2)
    jz = (gz + nrnd.uniform(-0.7, 0.7, gz.shape)).astype(int).clip(BORDER + 1, H - BORDER - 2)
    pine_noise = ndimage.gaussian_filter(nrnd.random((H, W)).astype(np.float32), 30)
    pine_noise = (pine_noise - pine_noise.mean()) / pine_noise.std()

    def plant_forest(trail_mask):
        n = 0
        edge_r = nrnd.random(jx.shape)
        for x, z, er in zip(jx.ravel(), jz.ravel(), edge_r.ravel()):
            if not forest[z, x] or walk_d[z, x] < 3.2 or trail_mask[z, x] or occ[z - 1:z + 2, x - 1:x + 2].any() or deco[z - 1:z + 2, x - 1:x + 2].any():
                continue
            if forest_in[z, x] < 7 and er < 0.45:
                continue
            deco[z, x] = D_PINE if pine_noise[z, x] > 0.55 else D_TREE
            n += 1
        return n

    # world border: a wall of trees
    border_band = np.zeros((H, W), bool)
    border_band[:BORDER + 5, :] = border_band[-BORDER - 5:, :] = True
    border_band[:, :BORDER + 5] = border_band[:, -BORDER - 5:] = True
    forest |= border_band & ~road_mask & ~bsolid & (ground != G_WATER)

    # trail from the clearing towards the village until it meets ground that is open already
    tree_solid = np.zeros((H, W), bool)
    n_trees = plant_forest(clearing)
    tree_solid = ndimage.binary_dilation(np.isin(deco, (D_TREE, D_PINE)), structure=np.ones((3, 3), bool))
    lab, _ = ndimage.label(~(solid | tree_solid))
    start = spawn_c
    if lab[start[1], start[0]] == 0:
        zz, xx_ = np.nonzero(car_road & (lab > 0))
        i = np.argmin((xx_ - start[0]) ** 2 + (zz - start[1]) ** 2)
        start = (int(xx_[i]), int(zz[i]))
    reach = lab == lab[start[1], start[0]]
    reach_d, reach_idx = ndimage.distance_transform_edt(~(reach & (walk_d < 1.5)), return_indices=True)
    tz, tx = reach_idx[:, bz, bx]
    ang = math.atan2(tz - bz, tx - bx)
    trail = [(bx + math.cos(ang) * (BOSS_R - 1), bz + math.sin(ang) * (BOSS_R - 1))]
    # wobble a little so the trail is not a ruler line
    dist = math.hypot(tx - bx, tz - bz)
    nseg = max(2, int(dist / 28))
    for i in range(1, nseg):
        t = i / nseg
        wob = math.sin(t * math.pi) * math.sin(i * 1.7) * 9
        trail.append((bx + (tx - bx) * t - math.sin(ang) * wob, bz + (tz - bz) * t + math.cos(ang) * wob))
    trail.append((float(tx) + 0.5, float(tz) + 0.5))
    trail_mask = Raster.lines([(trail, 5)])
    clear = ndimage.binary_dilation(trail_mask, iterations=2)
    deco[clear & np.isin(deco, (D_TREE, D_PINE))] = D_NONE
    water_on_trail = trail_mask & (ground == G_WATER)
    ground[trail_mask & ~bmask] = G_DIRT
    solid[trail_mask & ~bsolid & ~fmask] = False
    roads.append({"k": "dirt", "w": 3.0, "p": trail})
    walk_mask |= trail_mask
    occ |= trail_mask
    # thick stone wall around the boss arena with a gate where the trail enters
    GATE = 0.3
    dang = np.abs((np.arctan2(yy - bz, xx - bx) - ang + np.pi) % (2 * np.pi) - np.pi)
    ring = (bd >= BOSS_R) & (bd < BOSS_R + 2.4)
    deco[(bd >= BOSS_R - 1) & (bd < BOSS_R + 3.4)] = D_NONE
    solid[(bd >= BOSS_R - 1) & (bd < BOSS_R + 3.4) & ~bsolid] = False
    solid[ring & (dang > GATE)] = True
    occ |= (bd >= BOSS_R - 1) & (bd < BOSS_R + 3.4)
    # sandy patch in the middle of the arena
    ground[(bd < 6 + 2 * np.sin(np.arctan2(yy - bz, xx - bx) * 3))] = G_SAND
    tree_cells = np.isin(deco, (D_TREE, D_PINE))
    tree_solid = ndimage.binary_dilation(tree_cells, structure=np.ones((3, 3), bool))
    solid |= tree_solid
    occ |= tree_solid | clearing

    # ------------------------------------------------------------------ wild decoration: no empty ground
    grass = (ground == G_GRASS) & ~occ
    n1 = ndimage.gaussian_filter(nrnd.random((H, W)).astype(np.float32), 6)
    n1 = (n1 - n1.mean()) / n1.std()
    n2 = ndimage.gaussian_filter(nrnd.random((H, W)).astype(np.float32), 3)
    n2 = (n2 - n2.mean()) / n2.std()
    u = nrnd.random((H, W))
    near_home = home_d < 22
    spawn_d = np.hypot(xx - spawn_c[0], yy - spawn_c[1])
    # tall grass patches (cuttable)
    tall = grass & (n1 > 0.15) & (u < 0.95) & (walk_d > 1.2)
    deco[tall] = D_TALL
    fl = grass & ~tall & (n2 > 1.0) & (u < 0.35)
    deco[fl] = D_FLOWER
    deco[grass & ~tall & ~fl & near_home & (u > 0.985)] = D_FLOWER
    bush = grass & (deco == 0) & ((u > 0.982) | (scrub & (u > 0.9))) & (walk_d > 1.5)
    deco[bush] = D_BUSH
    rock = grass & (deco == 0) & (u < 0.0012) & (walk_d > 1.5)
    deco[rock] = D_ROCK
    # reeds along the water
    water = ground == G_WATER
    shore = ndimage.binary_dilation(water, iterations=2) & ~water & ~occ & np.isin(ground, (G_GRASS, G_MARSH))
    deco[shore & (u < 0.3)] = D_REED
    deco[(ground == G_MARSH) & ~occ & (u > 0.86)] = D_REED
    deco[(ground == G_MARSH) & ~occ & (deco == 0) & (u < 0.08)] = D_TALL
    # lone trees and stumps in the meadows, haystacks in the fields
    zz, xx_ = np.nonzero(grass & (deco == 0) & ~near_home & (walk_d > 4) & (nrnd.random((H, W)) < 0.0016))
    for x, z in zip(xx_, zz):
        code = rnd.choice((D_BIRCH, D_BIRCH, D_STUMP, D_OAK if rnd.random() < 0.15 else D_BIRCH))
        if not occ[z - 1:z + 2, x - 1:x + 2].any():
            deco[z, x] = code
            solid[z, x] = True
            occ[z - 1:z + 2, x - 1:x + 2] = True
    zz, xx_ = np.nonzero((ground == G_FIELD) & ~occ & (nrnd.random((H, W)) < 0.0007))
    for x, z in zip(xx_, zz):
        put_rect("haystack", x + 0.5, z + 0.5, 2.6, 2.6, rnd.random() * 3.14, True, need=(G_FIELD,))
    # liftable rocks and a few pots in the open
    zz, xx_ = np.nonzero(grass & (deco == 0) & (walk_d > 1.0) & (walk_d < 14) & (spawn_d > 10) & (nrnd.random((H, W)) < 0.00045))
    for x, z in zip(xx_, zz):
        if not occ[z, x]:
            occ[z, x] = True
            pots.append(["rock" if rnd.random() < 0.7 else "pot", r1(x + 0.5), r1(z + 0.5)])
    # tidy start: no tall grass right at the spawn, a few pots to try lifting
    deco[(spawn_d < 5) & np.isin(deco, (D_TALL, D_BUSH))] = D_NONE

    # ------------------------------------------------------------------ reachability
    lab, _ = ndimage.label(~solid)
    reach = lab == lab[start[1], start[0]]
    assert reach[bz, bx], "boss clearing unreachable"
    # cells with free neighbours all around: nothing spawns squeezed against a wall
    roomy = reach & ~ndimage.binary_dilation(solid, structure=np.ones((3, 3), bool))

    def nearest_roomy(x, z, avoid=None, maxd=60):
        m = roomy if avoid is None else roomy & ~avoid
        x0, x1 = max(0, int(x) - maxd), min(W, int(x) + maxd)
        z0, z1 = max(0, int(z) - maxd), min(H, int(z) + maxd)
        zz, xx_ = np.nonzero(m[z0:z1, x0:x1])
        if len(xx_) == 0:
            return None
        i = np.argmin((xx_ + x0 - x) ** 2 + (zz + z0 - z) ** 2)
        return (int(xx_[i]) + x0, int(zz[i]) + z0)

    used = np.zeros((H, W), bool)

    def take(c, r=1):
        used[c[1] - r:c[1] + r + 1, c[0] - r:c[0] + r + 1] = True

    spawn = nearest_roomy(spawn_c[0], spawn_c[1] + 4, ~road_mask)
    take(spawn, 2)
    oldman = nearest_roomy(spawn[0] + 6, spawn[1] + 2, used)
    take(oldman, 2)

    npcs = []
    anchors = {}
    for b in buildings:
        if "Храм" in b.get("sign", []):
            anchors["church"] = (b["door"][0] + b["door"][2] * 4, b["door"][1] + b["door"][3] * 4) if "door" in b else centroid(b["_foot"])
    wl, wn = ndimage.label(water & (spawn_d < 900))
    if wn:
        sizes = ndimage.sum(water, wl, range(1, wn + 1))
        com = ndimage.center_of_mass(water, wl, int(np.argmax(sizes)) + 1)
        anchors["pond"] = (com[1], com[0])
    if rail_pts:
        cross = [(x, z) for x, z in rail_pts if inside(x, z) and road_d[int(z), int(x)] < 14]
        anchors["rail"] = min(cross or rail_pts, key=lambda p: math.hypot(p[0] - spawn_c[0], p[1] - spawn_c[1]))
    zz, xx_ = np.nonzero((ground == G_FIELD) & roomy)
    if len(xx_):
        i = np.argmin((xx_ - spawn_c[0]) ** 2 + (zz - spawn_c[1]) ** 2)
        anchors["field"] = (xx_[i], zz[i])
    todo = [(project(lat, lon), name, lines) for lat, lon, name, lines in NPCS]
    todo += [(anchors[a], name, lines) for a, name, lines in NPCS_AUTO if a in anchors]
    for (x, z), name, lines in todo:
        if not (BORDER < x < W - BORDER and BORDER < z < H - BORDER):
            continue
        c = nearest_roomy(x, z, used | clearing)
        if c is None:
            continue
        take(c, 2)
        npcs.append({"x": c[0] + 0.5, "z": c[1] + 0.5, "name": name, "lines": lines, "look": rnd.randrange(1 << 16)})

    open_ground = np.isin(ground, (G_GRASS, G_FIELD, G_DIRT, G_SAND, G_MARSH))
    near_forest = ndimage.binary_dilation(tree_cells, iterations=6)
    cand = roomy & ~clearing & (bd > BOSS_R + 12)

    def scatter(mask, n, spacing):
        zz, xx_ = np.nonzero(mask & cand & ~used)
        idx = nrnd.permutation(len(xx_))
        out = []
        block = np.zeros((H, W), bool)
        for i in idx:
            if len(out) >= n:
                break
            x, z = int(xx_[i]), int(zz[i])
            if block[z, x] or used[z, x]:
                continue
            block[max(0, z - spacing):z + spacing + 1, max(0, x - spacing):x + spacing + 1] = True
            used[z, x] = True
            out.append((x, z))
        return out

    enemies = []
    for kind, mask, n, sp in (
            ("goblin", open_ground & near_forest & (spawn_d > 220), 110, 30),
            ("archer", np.isin(ground, (G_FIELD, G_SAND, G_GRASS)) & (home_d > 60) & (spawn_d > 300) & ~near_forest, 70, 45),
            ("slime", open_ground & (spawn_d > 70), 260, 32)):
        got = scatter(mask, n, sp)
        enemies += [[kind, x + 0.5, z + 0.5] for x, z in got]
    # the trail to the boss is guarded
    for x, z, s in resample(trail, 45.0)[1:-1]:
        c = nearest_roomy(x, z, used, 6)
        if c:
            take(c)
            enemies.append([rnd.choice(("goblin", "slime")), c[0] + 0.5, c[1] + 0.5])
    pickups = [["heart", x + 0.5, z + 0.5] for x, z in scatter(spawn_d > 40, 90, 70)]
    pickups += [["coin", x + 0.5, z + 0.5] for x, z in scatter((spawn_d > 8) & (walk_d < 25), 420, 26)]
    # a few coins and pots right at the start to teach picking up and lifting
    for dx_, dz_ in ((3, -3), (-4, 2), (7, 5)):
        c = nearest_roomy(spawn[0] + dx_, spawn[1] + dz_, used, 8)
        if c:
            take(c)
            pickups.append(["coin", c[0] + 0.5, c[1] + 0.5])
    for dx_, dz_ in ((-6, -2), (-7, -1)):
        c = nearest_roomy(spawn[0] + dx_, spawn[1] + dz_, used | road_mask, 8)
        if c:
            take(c)
            pots.append(["pot", c[0] + 0.5, c[1] + 0.5])
    pots = [p for p in pots if reach[int(p[2]), int(p[1])]]

    # ------------------------------------------------------------------ output
    for b in buildings:
        for k in [k for k in b if k.startswith("_")]:
            del b[k]
    for r in roads:
        r["p"] = rp(r["p"])
    level = {
        "source": "OpenStreetMap contributors, ODbL",
        "bbox": [LON0, LAT0, LON1, LAT1],
        "size": [W, H],
        "grid": "khatezhino.bin",
        "spawn": [spawn[0] + 0.5, spawn[1] + 0.5],
        "oldman": {"x": oldman[0] + 0.5, "z": oldman[1] + 0.5, "lines": OLDMAN_LINES, "after": OLDMAN_AFTER},
        "boss": {"x": bx + 0.5, "z": bz + 0.5, "r": BOSS_R, "gate": round(ang, 3), "gate_w": 0.3},
        "buildings": buildings,
        "roads": roads,
        "fences": fences,
        "power": power,
        "props": props,
        "pots": pots,
        "npcs": npcs,
        "enemies": enemies,
        "pickups": pickups,
    }
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "khatezhino.json"), "w", encoding="utf-8") as f:
        json.dump(level, f, ensure_ascii=False, separators=(",", ":"))
    raw = ground.tobytes() + deco.tobytes() + solid.astype(np.uint8).tobytes()
    with open(os.path.join(OUT, "khatezhino.bin"), "wb") as f:
        f.write(zlib.compress(raw, 9))

    write_textures(ground, nrnd)

    # preview for a quick look at the result
    pal = np.array([(96, 176, 72), (52, 120, 60), (214, 190, 96), (140, 100, 70), (232, 214, 150), (170, 170, 170), (60, 170, 200),
                    (90, 130, 90), (90, 90, 96), (200, 170, 120), (120, 110, 100)], np.uint8)
    img = pal[ground]
    img[tree_cells] = (30, 90, 40)
    img[np.isin(deco, (D_BIRCH, D_APPLE, D_OAK))] = (60, 140, 60)
    img[deco == D_TALL] = (70, 150, 60)
    img[bmask] = (180, 70, 60)
    img[fmask] = (90, 60, 40)
    img[~reach & ~solid] = (img[~reach & ~solid] * 0.6).astype(np.uint8)
    for k, x, z in enemies:
        img[int(z) - 1:int(z) + 2, int(x) - 1:int(x) + 2] = {"slime": (255, 0, 0), "goblin": (255, 0, 255), "archer": (255, 128, 0)}[k]
    for n in npcs:
        img[int(n["z"]) - 2:int(n["z"]) + 3, int(n["x"]) - 2:int(n["x"]) + 3] = (0, 0, 255)
    img[spawn[1] - 3:spawn[1] + 4, spawn[0] - 3:spawn[0] + 4] = (255, 255, 255)
    img[bz - 3:bz + 4, bx - 3:bx + 4] = (128, 0, 128)
    Image.fromarray(img).save(os.path.join(HERE, "preview.png"))

    kinds = {}
    for p in props:
        kinds[p[0]] = kinds.get(p[0], 0) + 1
    ek = {}
    for e in enemies:
        ek[e[0]] = ek.get(e[0], 0) + 1
    print("map %dx%d m, spawn=%s boss=(%d,%d) trail=%dm reachable=%.0f%%" % (W, H, spawn, bx, bz, dist, 100.0 * reach.sum() / (~solid).sum()))
    print("buildings=%d (houses with yards=%d) roads=%d fences=%d power=%d storks=%d trees=%d" % (
        len(buildings), yard_n, len(roads), len(fences), len(power), n_stork, int(tree_cells.sum())))
    print("props=%s pots=%d npcs=%d enemies=%s pickups=%d" % (kinds, len(pots), len(npcs), ek, len(pickups)))


if __name__ == "__main__":
    main()
