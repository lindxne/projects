#!/usr/bin/env python3
import json
from pathlib import Path
from random import Random

from PIL import Image, ImageColor, ImageDraw, ImageFilter


ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"

INK = "#252238"
WOOD = "#8b4f3e"
WOOD_DARK = "#5b3540"
FLOOR = "#d99a4d"
FLOOR_LIGHT = "#efbd64"

GRASS = "#8bc452"
GRASS_SHADE = "#70ad50"
GRASS_LIGHT = "#a9d65e"
LEAF_DARK = "#285b47"
LEAF_SHADE = "#397b4d"
LEAF = "#52994a"
LEAF_LIGHT = "#79b94e"
CREAM = "#ffebb0"
SAND = "#ecc990"
CLAY = "#cfa470"


def draw_mira_court(image, center):
    patch = Image.new("RGBA", (55, 85))
    draw = ImageDraw.Draw(patch)
    rng = Random(54)
    draw.rounded_rectangle((0, 0, 54, 84), radius=4, fill=CLAY)
    draw.rounded_rectangle((0, 0, 54, 82), radius=4, fill=SAND)
    for y in range(2, 83, 3):
        for x in range(2 + (y // 3 % 2) * 2, 53, 5):
            draw.line((x, y, min(x + 2, 52), y), fill=rng.choice(("#f5d99f", "#e3bd84", SAND)))
    for x, y in ((5, 7), (30, 7), (5, 46), (30, 46)):
        draw.rounded_rectangle((x, y, x + 20, y + 30), radius=3, fill=LEAF)
        draw.rounded_rectangle((x, y, x + 20, y + 28), radius=3, fill=GRASS)
        draw.rounded_rectangle((x + 1, y + 3, x + 19, y + 26), radius=3, fill="#f4d58a")
        draw.ellipse((x + 2, y + 21, x + 18, y + 25), fill=CLAY)
        for dx, dy in ((3, 3), (17, 5), (2, 25), (18, 26)):
            draw.point((x + dx, y + dy), fill=CREAM)

    blue, dark_blue, red = "#638fa0", "#35536b", "#ab4d50"
    for x in (7, 21):
        draw.line([(x, 30), (x + 2, 14), (x + 4, 29)], fill=dark_blue, width=2)
        draw.line((x, 28, x + 2, 14), fill=blue)
    draw.line((7, 14, 23, 14), fill=red, width=2)
    for x in (11, 18):
        draw.line((x, 15, x, 23), fill=dark_blue)
        draw.line((x - 1, 23, x + 2, 23), fill="#82354d", width=2)

    for x in (32, 37):
        draw.line((x, 28, x, 14), fill=red, width=2)
    for y in range(18, 28, 3):
        draw.line((32, y, 37, y), fill=CLAY)
    draw.polygon([(36, 12), (41, 12), (44, 21), (49, 28), (49, 31),
                  (44, 31), (39, 25)], fill=dark_blue)
    draw.line([(38, 13), (41, 21), (47, 29)], fill=blue, width=3)
    draw.line([(37, 13), (40, 21), (46, 29)], fill="#a4c4be")

    for x in (7, 20):
        draw.line([(x, 70), (x, 55), (x + 3, 51), (x + 3, 66)], fill=dark_blue, width=2)
        draw.line((x + 1, 54, x + 1, 68), fill=blue)
    for y in range(55, 69, 3):
        draw.line((8, y, 19, y), fill="#c7774d")
        draw.point((9, y), fill=CREAM)
    draw.line([(7, 55), (20, 55), (23, 51), (10, 51), (7, 55)], fill=blue, width=2)

    draw.line((40, 57, 40, 70), fill="#82354d", width=2)
    draw.rectangle((34, 51, 46, 57), fill="#82354d")
    draw.rectangle((35, 52, 45, 55), fill=CREAM)
    draw.rectangle((39, 54, 42, 56), outline=red)
    draw.ellipse((38, 56, 43, 59), outline=red)
    draw.line((39, 60, 42, 60), fill=CREAM)

    image.paste(patch, (center[0] - patch.width // 2, center[1] - patch.height // 2), patch)


def draw_building_facades(tile, points, projection, apartment, mira, eave, entrance):
    draw = ImageDraw.Draw(tile)
    dx, dy = projection
    edges = list(zip(points, points[1:] + points[:1]))
    winding = 1 if sum(ax * by - bx * ay for (ax, ay), (bx, by) in edges) > 0 else -1
    for (ax, ay), (bx, by) in sorted(edges, key=lambda edge: max(p[1] for p in edge)):
        if ((bx - ax) * dy - (by - ay) * dx) * winding >= 0:
            continue
        if ax > bx:
            ax, ay, bx, by = bx, by, ax, ay

        def face(u0, y0, u1, y1, color):
            draw.polygon([(round(ax + (bx - ax) * u + dx * y / dy),
                           round(ay + (by - ay) * u + y))
                          for u, y in ((u0, y0), (u1, y0), (u1, y1), (u0, y1))], fill=color)

        side = ax == bx
        # Like Minish Cap exteriors, the roof carries the building's apparent
        # height. The wall is one readable frontage, not a literal elevation
        # with every real-world floor stacked into the top-down view.
        face(0, 0, 1, dy, "#bd916a" if side else "#f6d48a" if mira else "#efc58d")
        face(0, 0, 1, 1, eave)
        face(0, dy - 2, 1, dy, "#945e4c")
        if side:
            face(.08, 4, .92, 5, "#d8ad75")
            continue

        span = bx - ax
        bays = max(1, span // (19 if apartment else 15))
        entrance_u = None
        if entrance is not None:
            x, y = entrance
            if ay + dy + 1 == y and ax + dx <= x <= bx + dx:
                entrance_u = (x - ax - dx) / span
        for bay in range(bays):
            left, right = bay / bays, (bay + 1) / bays
            inset = 1 / span
            center = (left + right) / 2
            is_entrance = left <= entrance_u < right if entrance_u is not None else (
                bay == bays // 2 if not apartment or bays <= 4 else bay % 4 == 1)
            if mira:
                face(left + inset, 2, left + 3 * inset, dy - 3, "#dd9756")
            if not is_entrance:
                top = max(3, dy // 3)
                half_window = min(4, span / bays * .28) / span
                face(center - half_window, top, center + half_window, top + 4, "#35536b")
                face(center - half_window, top, center + half_window, top, "#a4c4be")
                face(center, top + 1, center, top + 3, "#638fa0")
                if apartment:
                    half_slab = min(5, span / bays * .37) / span
                    face(center - half_slab, top + 5, center + half_slab, top + 6,
                         "#82354d" if mira else "#a87653")

            if is_entrance:
                center = entrance_u if entrance_u is not None else center
                half_door = min(3, span / bays * .26) / span
                half_canopy = min(5, span / bays * .41) / span
                face(center - half_door, max(1, dy - 11), center + half_door, dy - 1, "#64424b")
                face(center, dy - 6, center, dy - 5, CREAM)
                face(center - half_canopy, max(1, dy - 12), center + half_canopy, max(2, dy - 11),
                     "#82354d" if mira else eave)
                face(center - half_canopy, max(1, dy - 12), center + half_canopy, max(1, dy - 12), "#d89163")
                face(center - half_canopy, dy, center + half_canopy, dy, CREAM)


def draw_entry_courtyard(image, markers):
    draw = ImageDraw.Draw(image)
    door_x, door_y = markers["door"]

    for box in ((1021, 372, 1064, 439), (1118, 395, 1193, 446)):
        draw.ellipse(box, fill="#79b94e")
        inner = (box[0] + 3, box[1] + 3, box[2] - 2, box[3] - 3)
        draw.ellipse(inner, fill=GRASS)
    for x, y in ((1029, 383), (1038, 429), (1051, 397), (1128, 434),
                 (1168, 402), (1183, 437)):
        draw.line((x - 3, y + 1, x, y - 1, x + 3, y + 1), fill=GRASS_SHADE)
        draw.line((x - 1, y, x, y - 2, x + 1, y), fill=GRASS_LIGHT)

    draw.polygon([(door_x - 7, door_y - 1), (door_x + 8, door_y - 1),
                  (door_x + 8, 444), (door_x - 7, 444)], fill="#c99d6a")
    draw.polygon([(door_x - 5, door_y - 1), (door_x + 6, door_y - 1),
                  (door_x + 6, 444), (door_x - 5, 444)], fill="#e7c58c")
    for y in range(door_y + 3, 444, 5):
        offset = 0 if (y // 5) % 2 else 3
        draw.line((door_x - 4, y, door_x + 5, y), fill="#f8dda1")
        for x in range(door_x - 4 + offset, door_x + 5, 6):
            draw.point((x, y - 1), fill="#b98560")

    draw.rectangle((door_x - 9, door_y - 2, door_x + 10, door_y + 2), fill="#64424b")
    draw.rectangle((door_x - 8, door_y - 3, door_x + 9, door_y - 1), fill="#d5aa72")
    draw.line((door_x - 7, door_y - 3, door_x + 8, door_y - 3), fill=CREAM)

    for left, right in ((1078, 1090), (1114, 1139)):
        for x in range(left, right + 1, 5):
            draw.ellipse((x - 4, 377, x + 5, 384), fill=LEAF_DARK)
            draw.ellipse((x - 3, 375, x + 4, 382), fill=LEAF)
            draw.line((x - 2, 377, x + 1, 377), fill=LEAF_LIGHT)

    lx, ly = 1077, 409
    draw.ellipse((lx - 4, ly, lx + 5, ly + 3), fill="#588744")
    draw.rectangle((lx - 1, ly - 21, lx + 1, ly), fill="#35536b")
    draw.rectangle((lx, ly - 20, lx + 1, ly - 2), fill="#638fa0")
    draw.ellipse((lx - 4, ly - 26, lx + 4, ly - 18), fill="#64424b")
    draw.ellipse((lx - 3, ly - 25, lx + 3, ly - 19), fill="#ffe4a0")
    draw.point((lx - 1, ly - 24), fill="#fff4c7")

    bx, by = 1133, 414
    draw.rectangle((bx, by, bx + 18, by + 5), fill=WOOD_DARK)
    draw.rectangle((bx + 1, by - 2, bx + 17, by + 2), fill="#b96847")
    draw.line((bx + 2, by - 1, bx + 16, by - 1), fill="#e09a5f")
    draw.line((bx + 3, by + 5, bx + 3, by + 8), fill=INK, width=2)
    draw.line((bx + 15, by + 5, bx + 15, by + 8), fill=INK, width=2)

    draw.rectangle((1140, 380, 1162, 393), fill="#a97555")
    draw.rectangle((1142, 378, 1160, 391), fill="#7f9a50")
    for x, y, color in ((1145, 383, "#f5d45e"), (1150, 380, "#f39b76"),
                        (1155, 385, "#fff0b2"), (1158, 381, "#d95d68")):
        draw.point((x, y), fill=color)
        draw.point((x - 1, y + 1), fill=color)
        draw.point((x + 1, y + 1), fill=color)
        draw.point((x, y + 2), fill=CREAM)

    # A partly visible courtyard car adds scale without blocking the route.
    cx, cy = 1172, 452
    draw.ellipse((cx, cy + 7, cx + 7, cy + 12), fill=INK)
    draw.ellipse((cx + 22, cy + 7, cx + 29, cy + 12), fill=INK)
    draw.rounded_rectangle((cx, cy, cx + 30, cy + 10), radius=3, fill="#35536b")
    draw.polygon([(cx + 6, cy), (cx + 11, cy - 5), (cx + 22, cy - 5),
                  (cx + 27, cy)], fill="#416f87")
    draw.polygon([(cx + 9, cy - 1), (cx + 12, cy - 4), (cx + 16, cy - 4),
                  (cx + 16, cy - 1)], fill="#a4c4be")
    draw.polygon([(cx + 18, cy - 1), (cx + 18, cy - 4), (cx + 21, cy - 4),
                  (cx + 24, cy - 1)], fill="#638fa0")
    draw.rectangle((cx + 1, cy + 4, cx + 3, cy + 7), fill="#d95d68")
    draw.rectangle((cx + 27, cy + 4, cx + 29, cy + 7), fill="#ffe4a0")
    draw.line((cx + 5, cy + 9, cx + 25, cy + 9), fill="#9ab7b9")

    for x, y in ((1040, 388), (1058, 430), (1081, 438), (1130, 399),
                 (1168, 420), (1174, 389), (1035, 435)):
        draw.line((x - 2, y + 2, x, y - 2, x + 1, y + 2, x + 3, y - 1),
                  fill=LEAF_SHADE)
        draw.point((x, y - 2), fill=GRASS_LIGHT)


def draw_map_building(image, feature, markers, projection):
    points = feature["points"]
    left, top = min(x for x, _ in points) - 6, min(y for _, y in points) - 12
    size = max(x for x, _ in points) - left + projection[0] + 12, max(y for _, y in points) - top + projection[1] + 12
    local = [(x - left, y - top) for x, y in points]
    roof = Image.new("L", size)
    ImageDraw.Draw(roof).polygon(local, fill=255)
    width, height = size
    building_id = feature["id"]
    mira = building_id == 238903169
    apartment = feature["kind"] == "apartments"
    church = feature["kind"] == "church"
    roofs = (
        ("#562d46", "#82354d", "#ab4d50", "#d26b5c"),
        ("#35536b", "#416f87", "#638fa0", "#9ab7b9"),
        ("#385449", "#507650", "#789651", "#b2bb65"),
        ("#64424b", "#995242", "#c7774d", "#edab68"),
    )
    style = {238903169: 0, 83702985: 3, 83702974: 1, 975114420: 1, 469633894: 2}
    edge, shade, middle, sun = roofs[style.get(building_id, building_id % len(roofs))]
    tile = Image.new("RGBA", size)
    shadow = Image.new("L", size)
    shadow.paste(roof, (projection[0] + 4, projection[1] + 5))
    tile.paste("#527b48", mask=shadow)
    entrance = (markers["door"][0] - left, markers["door"][1] - top) if building_id == 83702985 else None
    draw_building_facades(tile, local, projection, apartment, mira, edge, entrance)
    draw = ImageDraw.Draw(tile)
    pixels = roof.load()

    tile.paste(edge, mask=roof.filter(ImageFilter.MaxFilter(3)))
    for y in range(1, height - 1):
        for x in range(1, width - 1):
            if not pixels[x, y]:
                continue
            distances = []
            for dx, dy in ((0, -1), (0, 1), (-1, 0), (1, 0)):
                steps = 1
                while pixels[x + dx * steps, y + dy * steps]:
                    steps += 1
                distances.append(steps)
            north, south, west, east = distances
            direction = distances.index(min(distances))
            depth = distances[direction]
            ridge = (direction < 2 and abs(north - south) <= 1
                     or direction >= 2 and abs(west - east) <= 1)
            tone = (sun, middle, middle, shade)[direction]
            if ridge:
                tone = sun
            elif depth % 5 == 1 or (depth % 5 in (2, 3) and (x + y + depth * 2) % 12 == 0):
                tone = (middle, shade, shade, edge)[direction]
            draw.point((x, y), fill=tone)

    if church or mira or not apartment:
        x0, y0, x1, y1 = roof.getbbox()
        for x in range(x0 + 7, x1 - 5, 21 if mira else width):
            candidates = [y for y in range(y0 + 3, y1 - 2)
                          if all(pixels[x + dx, y + dy]
                                 for dx, dy in ((-2, 0), (2, 0), (0, -2), (0, 2)))]
            if not candidates:
                continue
            y = candidates[min(3, len(candidates) - 1) if mira else len(candidates) // 2]
            if church:
                draw.ellipse((x - 4, y - 8, x + 4, y), fill=edge)
                draw.ellipse((x - 4, y - 9, x + 3, y - 2), fill="#e4ae59")
                draw.line((x - 2, y - 7, x, y - 8), fill=CREAM)
                draw.line((x, y - 12, x, y - 8), fill=CREAM)
                draw.line((x - 2, y - 11, x + 2, y - 11), fill=CREAM)
            else:
                draw.polygon([(x - 1, y), (x + 2, y - 2), (x + 6, y + 1), (x + 2, y + 2)], fill=edge)
                draw.rectangle((x - 1, y - 5, x + 2, y), fill=shade)
                draw.line((x - 1, y - 4, x - 1, y - 1), fill=sun)
                draw.line((x - 2, y - 5, x + 2, y - 5), fill=CREAM)
                if mira and all(pixels[x + dx, y + 9] for dx in (-4, 4)):
                    draw.polygon([(x - 4, y + 12), (x, y + 6), (x + 4, y + 12)], fill=edge)
                    draw.polygon([(x - 3, y + 11), (x, y + 7), (x + 3, y + 11)], fill=CREAM)
                    draw.rectangle((x - 1, y + 9, x + 1, y + 11), fill="#35536b")

    if building_id == 83702985:
        x = markers["door"][0] - left
        y = markers["door"][1] - top
        draw.rectangle((x - 25, y - 35, x + 18, y - 2), fill="#efbd73")
        draw.rectangle((x - 25, y - 35, x + 18, y - 32), fill="#8e4050")
        draw.rectangle((x - 25, y - 7, x + 18, y - 2), fill="#a8674e")
        for px in (x - 22, x + 14):
            draw.rectangle((px, y - 33, px + 3, y - 8), fill="#dd8651")
            draw.line((px, y - 33, px + 3, y - 33), fill="#ffd998")
        for wx in (x - 17, x + 7):
            draw.rectangle((wx - 4, y - 26, wx + 4, y - 16), fill="#2d4056")
            draw.rectangle((wx - 3, y - 25, wx + 3, y - 17), fill="#54798e")
            draw.line((wx, y - 24, wx, y - 17), fill="#9fc2c4")
            draw.line((wx - 3, y - 24, wx + 2, y - 24), fill="#c6d9d1")
            draw.rectangle((wx - 5, y - 15, wx + 5, y - 12), fill="#8e4050")
            draw.line((wx - 4, y - 15, wx + 4, y - 15), fill="#d46c5d")
        draw.rectangle((x - 5, y - 19, x + 6, y - 2), fill=INK)
        draw.rectangle((x - 3, y - 17, x + 4, y - 3), fill="#563541")
        draw.rectangle((x + 2, y - 11, x + 3, y - 9), fill="#ffd98b")
        draw.rectangle((x - 9, y - 23, x + 10, y - 19), fill="#713445")
        draw.polygon([(x - 10, y - 23), (x - 7, y - 27),
                      (x + 8, y - 27), (x + 11, y - 23)], fill="#a64851")
        draw.line((x - 7, y - 27, x + 8, y - 27), fill="#e27464")
        draw.line((x - 10, y - 22, x + 11, y - 22), fill="#442b3c")
    image.paste(tile, (left, top), tile)


def draw_tree(draw, x, y, radius, forest=False):
    crown = "#689e47" if (x + y) % 3 == 0 else LEAF
    highlight = "#92be53" if (x + y) % 3 == 0 else LEAF_LIGHT
    draw.ellipse((x - radius + 2, y - 4, x + radius + 5, y + 4),
                 fill="#274a43" if forest else "#588744")
    draw.rectangle((x - 2, y - 8, x + 2, y), fill="#825045")
    draw.line((x - 1, y - 5, x - 1, y - 1), fill=CLAY)
    cy = y - radius
    for dx, dy, r in ((-3, 1, radius - 2), (4, 1, radius - 3), (0, -4, radius - 2)):
        draw.ellipse((x + dx - r, cy + dy - r, x + dx + r, cy + dy + r), fill=LEAF_DARK)
    draw.ellipse((x - radius + 1, cy - radius, x + radius - 1, cy + radius - 3),
                 fill=LEAF_SHADE)
    draw.ellipse((x - radius + 1, cy - radius - 1, x + radius - 3, cy + radius - 5),
                 fill=crown)
    draw.ellipse((x - radius + 1, cy - radius + 1, x + 1, cy + 1),
                 fill=crown if forest else highlight)
    draw.arc((x - radius + 2, cy - radius, x + 2, cy + 1), 195, 285,
             fill=LEAF_LIGHT if forest else GRASS_LIGHT, width=2)
    draw.arc((x + 1, cy - 5, x + radius - 1, cy + 2), 10, 155, fill=LEAF_SHADE)
    for dx, dy in ((1, -4), (-2, 0), (4, -2)):
        draw.line((x + dx, cy + dy, x + dx + 1, cy + dy), fill=highlight)


def draw_ground(image, rng):
    draw = ImageDraw.Draw(image)
    for y in range(9, image.height, 16):
        for x in range(9, image.width, 16):
            if rng.randrange(4) == 0:
                continue
            px, py = x + rng.randrange(-5, 6), y + rng.randrange(-5, 6)
            draw.line([(px - 2, py - 1), (px, py + 1), (px + 1, py - 2)], fill=LEAF)
            draw.point((px + 2, py), fill=GRASS_LIGHT)


def draw_roads(image, roads, rng):
    groups = [
        ({"path", "footway", "steps"}, 6, CLAY, SAND, CREAM),
        ({"service", "track", "living_street"}, 12, SAND, "#aaa199", "#c5b7a3"),
        ({"residential", "unclassified"}, 14, SAND, "#aaa199", "#c5b7a3"),
        ({"secondary", "trunk", "tertiary"}, 18, SAND, "#aaa199", "#c5b7a3"),
    ]

    def stroke(painter, points, fill, width):
        low, high = width // 2, (width - 1) // 2
        for (x, y), (nx, ny) in zip(points, points[1:]):
            painter.rectangle((min(x, nx) - low, min(y, ny) - low,
                               max(x, nx) + high, max(y, ny) + high), fill=fill)

    draw = ImageDraw.Draw(image)
    for kinds, width, curb, surface, fleck in groups:
        paths = [[tuple(p) for p in road["points"]] for road in roads if road["kind"] in kinds]
        mask = Image.new("L", image.size)
        painter = ImageDraw.Draw(mask)
        for points in paths:
            stroke(draw, points, curb, width + (4 if width >= 12 else 2))
            stroke(painter, points, 255, width)
        image.paste(surface, mask=mask)
        for y in range(0, image.height, 3):
            for x in range(y % 7, image.width, 7):
                px, py = x + rng.randrange(-2, 3), y + rng.randrange(2)
                if 0 <= px < image.width - 1 and py < image.height and mask.getpixel((px, py)):
                    draw.point((px, py), fill=fleck)
                    if width > 5 and mask.getpixel((px + 1, py)):
                        draw.point((px + 1, py), fill=fleck)
        if width >= 14:
            for points in paths:
                for (x, y), (nx, ny) in zip(points, points[1:]):
                    length = max(abs(nx - x), abs(ny - y))
                    for i in range(5, length - 4, 15):
                        start, end = i / length, (i + 4) / length
                        draw.line((round(x + (nx - x) * start), round(y + (ny - y) * start),
                                   round(x + (nx - x) * end), round(y + (ny - y) * end)),
                                  fill="#ded0aa")


def draw_world_details(image, layout):
    draw = ImageDraw.Draw(image)
    for x in (106, 168, 230, 292, 354, 416, 478, 540, 710, 772, 834, 896, 958, 1020, 1082, 1144, 1206, 1268, 1330):
        draw_tree(draw, x, 61, 11 + (x // 62 % 3))
    for x, y in [(80, y) for y in (232, 274, 316, 350)] + [
            (x, 345) for x in (126, 164, 202, 240, 272, 314, 395)
    ] + [(480, y) for y in (388, 436, 490, 538, 586, 634)] + [
            (742, y) for y in (209, 259, 309, 359, 409, 459)
    ]:
        draw_tree(draw, x, y, 12 + (x + y) % 3)
    for x, y, radius in ((104, 111, 13), (131, 160, 16), (205, 173, 16), (292, 173, 13),
                         (360, 183, 11), (403, 156, 17), (424, 178, 12),
                         (231, 284, 12), (300, 278, 15), (364, 340, 13),
                         (472, 124, 16), (597, 128, 12), (550, 260, 15),
                         (666, 281, 11), (769, 157, 15), (1043, 102, 13),
                         (1027, 420, 16), (1198, 425, 17)):
        draw_tree(draw, x, y, radius)
    x, y = layout["art_anchors"]["playground"]
    door_x, door_y = layout["markers"]["door"]
    for px, py in ((x - 31, y - 28), (x + 34, y + 28), (door_x + 13, door_y + 5),
                   (926, 274), (982, 275), (1268, 255)):
        draw.ellipse((px - 3, py, px + 5, py + 2), fill="#588744")
        draw.line((px, py - 12, px, py), fill=LEAF_DARK, width=2)
        draw.ellipse((px - 3, py - 15, px + 3, py - 9), fill="#995242")
        draw.ellipse((px - 2, py - 14, px + 2, py - 10), fill=CREAM)
    for px, py in ((x + 20, y + 43), (door_x + 18, door_y + 12), (957, 278), (1280, 255)):
        draw.rectangle((px, py, px + 12, py + 4), fill="#995242")
        draw.line((px, py, px + 12, py), fill=CLAY)
        for leg in (px + 2, px + 10):
            draw.line((leg, py + 4, leg, py + 6), fill="#64424b")
    for left, right, base in ((844, 860, 271), (903, 912, 271), (968, 978, 271),
                              (1078, 1093, 383), (1138, 1156, 254), (1247, 1263, 254),
                              (1320, 1340, 254)):
        for px in range(left, right + 1, 5):
            draw.ellipse((px - 3, base - 4, px + 4, base + 2), fill=LEAF_DARK)
            draw.ellipse((px - 3, base - 5, px + 3, base), fill=LEAF)
            draw.line((px - 2, base - 4, px + 1, base - 4), fill=LEAF_LIGHT)
    for px, py, body in ((966, 130, "#ab4d50"), (1034, 130, "#638fa0"),
                         (1184, 274, "#82354d"), (1252, 274, "#638fa0"),
                         (911, 466, "#995242"), (943, 466, "#638fa0")):
        draw.rounded_rectangle((px, py, px + 12, py + 6), radius=2, fill="#527b48")
        draw.rounded_rectangle((px, py - 2, px + 12, py + 4), radius=2, fill=body)
        draw.rectangle((px + 3, py - 1, px + 8, py + 1), fill="#35536b")
        draw.line((px + 4, py - 1, px + 7, py - 1), fill="#a4c4be")


def make_exterior():
    layout = json.loads((ROOT / "maps" / "khatezhino-slice.json").read_text(encoding="utf-8"))
    size = layout["width"], layout["height"]
    rng = Random(17017)
    image = Image.new("RGB", size, GRASS)
    draw_ground(image, rng)
    draw_roads(image, layout["roads"], rng)
    draw_mira_court(image, layout["art_anchors"]["playground"])
    draw_entry_courtyard(image, layout["markers"])
    draw_world_details(image, layout)
    for building in sorted(layout["buildings"], key=lambda item: max(y for _, y in item["points"])):
        draw_map_building(image, building, layout["markers"],
                          building.get("projection", layout["building_projection"][building["kind"]]))

    mask = Image.new("L", size)
    ImageDraw.Draw(mask).polygon([tuple(point) for point in layout["boundary"]], fill=255)
    forest = Image.new("RGB", size, "#274a43")
    draw = ImageDraw.Draw(forest)
    for y in range(0, size[1] + 23, 14):
        for x in range(-5, size[0] + 14, 17):
            draw_tree(draw, x + (y // 14 % 2) * 7 + rng.randrange(-5, 6),
                      y + rng.randrange(-3, 4), rng.randrange(7, 13), forest=True)
    forest.paste(image, mask=mask)
    grass_colors = {ImageColor.getrgb(color) for color in (GRASS, GRASS_SHADE)}
    neighbors = ((0, -4), (4, 0), (0, 4), (-4, 0))
    for y in range(4, size[1] - 4, 3):
        for x in range(4, size[0] - 4, 3):
            if (mask.getpixel((x, y))
                    and not all(mask.getpixel((x + dx, y + dy)) for dx, dy in neighbors)
                    and image.getpixel((x, y)) in grass_colors):
                draw.line([(x - 1, y), (x, y - 2), (x + 1, y)], fill=LEAF)
    forest = forest.quantize(colors=64, method=Image.Quantize.MEDIANCUT,
                             dither=Image.Dither.NONE).convert("RGB")
    scale = layout["scale"]
    forest.resize((size[0] * scale, size[1] * scale), Image.Resampling.NEAREST).save(
        ASSETS / "mira-exterior.png", optimize=True)


def make_interior():
    image = Image.new("RGB", (384, 256), INK)
    draw = ImageDraw.Draw(image)
    draw.rectangle((18, 16, 365, 239), fill=FLOOR, outline=INK, width=3)
    for y in range(22, 238, 12):
        draw.line((22, y, 361, y), fill="#c27a43", width=1)
    for x in range(24, 360, 32):
        draw.line((x, 18, x, 238), fill=FLOOR_LIGHT, width=1)

    # Cutaway walls and lower doorway.
    draw.rectangle((18, 16, 365, 34), fill="#b7b2a1", outline=INK, width=3)
    draw.rectangle((18, 16, 38, 239), fill="#a29e92", outline=INK, width=3)
    draw.rectangle((345, 16, 365, 239), fill="#a29e92", outline=INK, width=3)
    draw.rectangle((18, 221, 164, 239), fill="#a29e92", outline=INK, width=3)
    draw.rectangle((220, 221, 365, 239), fill="#a29e92", outline=INK, width=3)
    draw.rectangle((164, 221, 220, 255), fill=WOOD_DARK, outline=INK, width=3)

    # Beds.
    for x in (224, 286):
        draw.rectangle((x, 48, x + 48, 105), fill=WOOD_DARK, outline=INK, width=2)
        draw.rectangle((x + 4, 52, x + 44, 68), fill="#f2e5c2", outline=INK)
        draw.rectangle((x + 4, 70, x + 44, 101), fill="#7187c9")
        draw.line((x + 6, 76, x + 42, 76), fill="#a8b7e6", width=2)

    # Table, stools, cabinet and rug.
    draw.rectangle((58, 120, 148, 166), fill=WOOD, outline=INK, width=3)
    draw.rectangle((67, 129, 139, 157), fill="#a96847")
    for x, y in ((48, 128), (151, 128), (48, 164), (151, 164)):
        draw.rectangle((x, y, x + 18, y + 18), fill=WOOD_DARK, outline=INK, width=2)
    draw.rectangle((257, 162, 326, 215), fill=WOOD_DARK, outline=INK, width=3)
    draw.line((291, 165, 291, 212), fill="#b8784f", width=2)
    draw.rectangle((178, 76, 210, 174), fill="#397d63", outline=INK, width=2)
    draw.rectangle((182, 80, 206, 170), fill="#55a06f")
    draw.rectangle((187, 85, 201, 165), outline="#8fc26c", width=2)

    # Warm floor lamps and small shelf.
    for x in (116, 282):
        draw.rectangle((x, 190, x + 20, 202), fill="#f4dc6b")
        draw.rectangle((x + 5, 184, x + 15, 208), outline="#fff3a3")
    draw.rectangle((55, 48, 130, 77), fill=WOOD, outline=INK, width=2)
    for x in range(62, 125, 15):
        draw.rectangle((x, 56, x + 8, 69), fill="#d6b15f")

    image.save(ASSETS / "mira-interior.png", optimize=True)


def make_lindon():
    sheet = Image.new("RGBA", (32 * 8, 32), (0, 0, 0, 0))
    for frame in range(8):
        direction = frame // 2
        step = frame % 2
        image = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
        draw = ImageDraw.Draw(image)
        ox = 0 if step == 0 else 1
        hair = "#171820"
        skin = "#e3b18f"
        shirt = "#f3eee1"
        shirt_dark = "#d8d2c7"
        pants = "#31343d"
        shoes = "#372a35"
        outline = INK
        if direction == 0:  # down
            draw.rectangle((11, 5, 21, 13), fill=hair, outline=outline)
            draw.rectangle((12, 9, 20, 15), fill=skin, outline=outline)
            draw.point((14, 12), fill=outline)
            draw.point((18, 12), fill=outline)
        elif direction == 3:  # up
            draw.rectangle((11, 6, 21, 15), fill=hair, outline=outline)
            draw.rectangle((12, 12, 20, 15), fill=skin)
        elif direction == 1:  # left
            draw.rectangle((10, 6, 20, 14), fill=hair, outline=outline)
            draw.rectangle((10, 10, 18, 15), fill=skin, outline=outline)
            draw.point((11, 12), fill=outline)
        else:  # right
            draw.rectangle((12, 6, 22, 14), fill=hair, outline=outline)
            draw.rectangle((14, 10, 22, 15), fill=skin, outline=outline)
            draw.point((20, 12), fill=outline)
        draw.rectangle((10, 15, 22, 23), fill=shirt, outline=outline)
        draw.rectangle((10, 21, 22, 24), fill=shirt_dark)
        # Black headphones around Lindon's neck, based on the supplied portrait.
        draw.line((11, 17, 21, 17), fill="#20232b", width=2)
        draw.rectangle((9, 17, 12, 22), fill="#20232b", outline=outline)
        draw.rectangle((20, 17, 23, 22), fill="#20232b", outline=outline)
        if step == 0:
            draw.rectangle((11, 24, 15, 28), fill=pants, outline=outline)
            draw.rectangle((18, 24, 22, 28), fill=pants, outline=outline)
            draw.rectangle((10, 28, 15, 29), fill=shoes)
            draw.rectangle((18, 28, 23, 29), fill=shoes)
        else:
            draw.rectangle((10 + ox, 24, 14 + ox, 29), fill=pants, outline=outline)
            draw.rectangle((18 - ox, 24, 22 - ox, 27), fill=pants, outline=outline)
            draw.rectangle((9 + ox, 29, 14 + ox, 30), fill=shoes)
            draw.rectangle((18 - ox, 27, 23 - ox, 29), fill=shoes)
        # Microphone stays visible on the near hand.
        draw.line((22, 18, 25, 24), fill="#252a34", width=2)
        draw.ellipse((21, 16, 24, 19), fill="#9da6ad", outline=outline)
        sheet.alpha_composite(image, (frame * 32, 0))
    sheet.save(ASSETS / "lindon-sheet.png", optimize=True)


if __name__ == "__main__":
    ASSETS.mkdir(parents=True, exist_ok=True)
    make_exterior()
    make_interior()
    make_lindon()
    print("Generated original pixel-art exterior, interior, and Lindon sprite sheet.")
