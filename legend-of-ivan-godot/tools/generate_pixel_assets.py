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


def draw_building_facades(tile, points, projection, apartment, mira, eave):
    draw = ImageDraw.Draw(tile)
    dx, dy = projection
    edges = list(zip(points, points[1:] + points[:1]))
    winding = 1 if sum(ax * by - bx * ay for (ax, ay), (bx, by) in edges) > 0 else -1
    for (ax, ay), (bx, by) in sorted(edges, key=lambda edge: max(p[1] for p in edge)):
        if ((bx - ax) * dy - (by - ay) * dx) * winding >= 0:
            continue

        def face(u0, v0, u1, v1, color):
            draw.polygon([(ax + (bx - ax) * u + dx * v, ay + (by - ay) * u + dy * v)
                          for u, v in ((u0, v0), (u1, v0), (u1, v1), (u0, v1))], fill=color)

        side = ax == bx
        face(0, 0, 1, 1, "#b98459" if side else "#f6d48a" if mira else "#efc58d")
        face(0, 0, 1, .09, eave)
        face(0, .09, 1, .13, "#cb985e")
        face(0, .89, 1, 1, "#945e4c")
        face(0, .92, 1, .96, "#b98459")
        if side:
            for row in range(5 if apartment else 1):
                top = .18 + row * .14
                face(.12, top, .88, top + .05, "#a87653")
            continue

        span = abs(bx - ax)
        bays = max(1, span // (12 if apartment else 10))
        for bay in range(bays):
            left, right = bay / bays, (bay + 1) / bays
            width = right - left
            balcony = apartment and bay % 3 != 1
            if mira and not balcony:
                face(left + width * .12, .15, right - width * .12, .88, "#e7a85e")
            for row in range(5 if apartment else 1):
                top = (5 + row * 5) / dy if apartment else .30
                window_left, window_right = left + width * .23, right - width * .22
                face(window_left, top, window_right, top + 3 / dy, "#35536b")
                face(window_left, top, window_right, top, "#a4c4be")
                mid = (window_left + window_right) * .5
                face(mid, top, mid, top + 3 / dy, "#638fa0")
                if balcony:
                    face(left + width * .10, top + 3 / dy, right - width * .10, top + 4 / dy,
                         "#82354d" if mira else eave)
                    face(left + width * .13, top + 4 / dy, right - width * .12, top + 4 / dy, "#d89163")
            if (not apartment and bay == bays // 2) or (apartment and bay % 5 == 2):
                top = .76 if apartment else .49
                face(left + width * .24, top, right - width * .24, 1, "#64424b")
                face(left + width * .15, top, right - width * .13, top + .06, eave)
                face(left + width * .17, top, right - width * .15, top, "#d89163")
                face(left + width * .17, .98, right - width * .15, 1, CREAM)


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
    draw_building_facades(tile, local, projection, apartment, mira, edge)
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
    image.paste(tile, (left, top), tile)
    if building_id == 83702985:
        x, y = markers["door"]
        draw = ImageDraw.Draw(image)
        draw.rectangle((x - 4, y - 8, x + 4, y), fill=edge)
        draw.rectangle((x - 2, y - 6, x + 2, y - 1), fill="#592d43")
        draw.point((x + 1, y - 3), fill=CREAM)
        draw.polygon([(x - 6, y - 6), (x - 4, y - 9), (x + 4, y - 9), (x + 6, y - 6)], fill="#ad4d50")
        draw.line((x - 4, y + 1, x + 4, y + 1), fill=CREAM)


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
        ({"path", "footway", "steps"}, 4, CLAY, SAND, CREAM),
        ({"service", "track", "living_street"}, 9, CLAY, "#dec090", SAND),
        ({"residential", "unclassified"}, 12, SAND, "#aaa199", "#c5b7a3"),
        ({"secondary", "trunk", "tertiary"}, 18, SAND, "#aaa199", "#c5b7a3"),
    ]
    draw = ImageDraw.Draw(image)
    for kinds, width, curb, surface, fleck in groups:
        paths = [[tuple(p) for p in road["points"]] for road in roads if road["kind"] in kinds]
        mask = Image.new("L", image.size)
        painter = ImageDraw.Draw(mask)
        for points in paths:
            if width >= 12:
                draw.line(points, fill=CLAY, width=width + 6, joint="curve")
            draw.line(points, fill=curb, width=width + (4 if width >= 12 else 2), joint="curve")
            painter.line(points, fill=255, width=width, joint="curve")
        image.paste(surface, mask=mask)
        for y in range(0, image.height, 3):
            for x in range(y % 7, image.width, 7):
                px, py = x + rng.randrange(-2, 3), y + rng.randrange(2)
                if 0 <= px < image.width - 1 and py < image.height and mask.getpixel((px, py)):
                    draw.point((px, py), fill=fleck)
                    if width > 5 and mask.getpixel((px + 1, py)):
                        draw.point((px + 1, py), fill=fleck)
        if width >= 12:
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
    for x, y, radius in ((104, 111, 13), (131, 160, 16), (205, 173, 16), (292, 173, 13),
                         (360, 183, 11), (403, 156, 17), (424, 178, 12),
                         (231, 284, 12), (300, 278, 15), (364, 340, 13),
                         (472, 124, 16), (597, 128, 12), (550, 260, 15),
                         (666, 281, 11), (769, 157, 15), (1043, 102, 13)):
        draw_tree(draw, x, y, radius)
    x, y = layout["art_anchors"]["playground"]
    for dx, dy in ((-31, -28), (34, 28)):
        px, py = x + dx, y + dy
        draw.ellipse((px - 3, py, px + 5, py + 2), fill="#588744")
        draw.line((px, py - 12, px, py), fill=LEAF_DARK, width=2)
        draw.ellipse((px - 3, py - 15, px + 3, py - 9), fill="#995242")
        draw.ellipse((px - 2, py - 14, px + 2, py - 10), fill=CREAM)
    draw.rectangle((x + 20, y + 43, x + 32, y + 47), fill="#995242")
    draw.line((x + 20, y + 43, x + 32, y + 43), fill=CLAY)
    for leg in (x + 22, x + 30):
        draw.line((leg, y + 47, leg, y + 49), fill="#64424b")
    for px, py, body in ((972, 152, "#ab4d50"), (1010, 152, "#638fa0"), (914, 487, "#82354d")):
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
    draw_world_details(image, layout)
    for building in sorted(layout["buildings"], key=lambda item: max(y for _, y in item["points"])):
        draw_map_building(image, building, layout["markers"], layout["building_projection"][building["kind"]])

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
