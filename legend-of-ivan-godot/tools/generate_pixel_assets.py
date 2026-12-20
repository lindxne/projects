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


def draw_mira_court(image):
    draw = ImageDraw.Draw(image)
    rng = Random(171)
    draw.rounded_rectangle((259, 117, 313, 201), radius=4, fill=CLAY)
    draw.rounded_rectangle((259, 117, 313, 199), radius=4, fill=SAND)
    for y in range(119, 200, 3):
        for x in range(261 + (y // 3 % 2) * 2, 312, 5):
            draw.line((x, y, min(x + 2, 311), y), fill=rng.choice(("#f5d99f", "#e3bd84", SAND)))
    for x, y in ((264, 124), (289, 124), (264, 163), (289, 163)):
        draw.rounded_rectangle((x, y, x + 20, y + 30), radius=3, fill=LEAF)
        draw.rounded_rectangle((x, y, x + 20, y + 28), radius=3, fill=GRASS)
        draw.rounded_rectangle((x + 1, y + 3, x + 19, y + 26), radius=3, fill="#f4d58a")
        draw.ellipse((x + 2, y + 21, x + 18, y + 25), fill=CLAY)
        for dx, dy in ((3, 3), (17, 5), (2, 25), (18, 26)):
            draw.point((x + dx, y + dy), fill=CREAM)

    blue, dark_blue, red = "#638fa0", "#35536b", "#ab4d50"
    for x in (266, 280):
        draw.line([(x, 147), (x + 2, 131), (x + 4, 146)], fill=dark_blue, width=2)
        draw.line((x, 145, x + 2, 131), fill=blue)
    draw.line((266, 131, 282, 131), fill=red, width=2)
    for x in (270, 277):
        draw.line((x, 132, x, 140), fill=dark_blue)
        draw.line((x - 1, 140, x + 2, 140), fill="#82354d", width=2)

    for x in (291, 296):
        draw.line((x, 145, x, 131), fill=red, width=2)
    for y in range(135, 145, 3):
        draw.line((291, y, 296, y), fill=CLAY)
    draw.polygon([(295, 129), (300, 129), (303, 138), (308, 145), (308, 148),
                  (303, 148), (298, 142)], fill=dark_blue)
    draw.line([(297, 130), (300, 138), (306, 146)], fill=blue, width=3)
    draw.line([(296, 130), (299, 138), (305, 146)], fill="#a4c4be")

    for x in (266, 279):
        draw.line([(x, 187), (x, 172), (x + 3, 168), (x + 3, 183)], fill=dark_blue, width=2)
        draw.line((x + 1, 171, x + 1, 185), fill=blue)
    for y in range(172, 186, 3):
        draw.line((267, y, 278, y), fill="#c7774d")
        draw.point((268, y), fill=CREAM)
    draw.line([(266, 172), (279, 172), (282, 168), (269, 168), (266, 172)], fill=blue, width=2)

    draw.line((299, 174, 299, 187), fill="#82354d", width=2)
    draw.rectangle((293, 168, 305, 174), fill="#82354d")
    draw.rectangle((294, 169, 304, 172), fill=CREAM)
    draw.rectangle((298, 171, 301, 173), outline=red)
    draw.ellipse((297, 173, 302, 176), outline=red)
    draw.line((298, 177, 301, 177), fill=CREAM)


def draw_map_building(image, feature, markers):
    points = feature["points"]
    left, top = min(x for x, _ in points) - 6, min(y for _, y in points) - 12
    size = max(x for x, _ in points) - left + 12, max(y for _, y in points) - top + 16
    base = Image.new("L", size)
    ImageDraw.Draw(base).polygon([(x - left, y - top) for x, y in points], fill=255)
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
    wall = "#f4d58a" if mira else SAND
    elevation = (10 if mira else 8) if apartment else 5
    roof = Image.new("L", size)
    roof.paste(base, (0, -elevation))
    tile = Image.new("RGBA", size)
    shadow = Image.new("L", size)
    shadow.paste(base, (4, 5))
    tile.paste("#527b48", mask=shadow)
    draw = ImageDraw.Draw(tile)
    pixels = roof.load()

    for y in range(1, height - elevation - 2):
        for x in range(1, width - 1):
            if not pixels[x, y] or pixels[x, y + 1]:
                continue
            inset = x % (14 if apartment else 11)
            for row in range(1, elevation + 3):
                tone = wall if inset < 10 else "#bb8960"
                if row in (1, elevation + 2):
                    tone = edge if row == 1 else "#bb8960"
                elif apartment and 2 <= inset <= 8:
                    if row in (2, 5, 8):
                        tone = "#a4c4be" if inset in (2, 5, 8) else "#53778a"
                    elif row in (3, 6, 9):
                        tone = "#82354d" if mira else edge
                elif not apartment and 3 <= row <= 5 and 3 <= inset <= 5:
                    tone = "#53778a"
                draw.point((x, y + row), fill=tone)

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
            elif depth % 4 == 1 or (depth % 4 == 2 and (x + y + depth * 2) % 9 == 0):
                tone = (middle, shade, shade, edge)[direction]
            draw.point((x, y), fill=tone)

    if church or mira or not apartment:
        x0, y0, x1, y1 = roof.getbbox()
        for x in range(x0 + 4, x1 - 2, 14 if mira else width):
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

    if mira:
        for world_x in (272, 294):
            x = world_x - left
            y = max(y for y in range(height) if pixels[x, y])
            draw.rectangle((x - 1, y + 7, x + 2, y + elevation + 1), fill=edge)
            draw.polygon([(x - 4, y + 7), (x - 3, y + 5), (x + 3, y + 5), (x + 4, y + 7)],
                         fill="#82354d")
            draw.line((x - 3, y + 5, x + 3, y + 5), fill=sun)

    if not apartment and not church:
        x0, _, x1, _ = roof.getbbox()
        x = (x0 + x1) // 2
        y = max(y for y in range(height) if pixels[x, y])
        draw.rectangle((x - 1, y + 2, x + 2, y + elevation + 1), fill=edge)
        draw.point((x + 1, y + elevation), fill=CREAM)

    for name, (x, y) in markers.items():
        if name != "door":
            draw.ellipse((x - left - 4, y - top - 5, x - left + 4, y - top + 4), fill=(0, 0, 0, 0))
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
    for x, y, rx, ry in ((94, 63, 45, 24), (150, 117, 35, 20), (186, 126, 32, 17),
                         (105, 134, 27, 14), (213, 201, 25, 14), (384, 211, 15, 24),
                         (390, 139, 21, 15), (283, 54, 24, 11)):
        for dx, dy, shape in ((-8, 1, 0.8), (0, 0, 1), (7, 3, 0.9), (16, 7, 0.5)):
            w, h = int(rx * shape), int(ry * shape)
            draw.ellipse((x - w + dx, y - h + dy, x + w + dx, y + h + dy),
                         fill=GRASS_SHADE)
    for y in range(9, image.height, 12):
        for x in range(9, image.width, 12):
            if rng.randrange(4) == 0:
                continue
            px, py = x + rng.randrange(-5, 6), y + rng.randrange(-5, 6)
            draw.line([(px - 2, py - 1), (px, py + 1), (px + 1, py - 2)], fill=LEAF)
            draw.point((px + 2, py), fill=GRASS_LIGHT)


def draw_roads(image, roads, rng):
    groups = [
        ({"path", "footway", "steps"}, 3, CLAY, SAND, CREAM),
        ({"service", "track", "living_street"}, 6, CLAY, "#e3bd84", SAND),
        ({"residential", "unclassified"}, 8, SAND, "#aaa199", "#c5b7a3"),
        ({"secondary", "trunk", "tertiary"}, 10, SAND, "#aaa199", "#c5b7a3"),
    ]
    draw = ImageDraw.Draw(image)
    for kinds, width, curb, surface, fleck in groups:
        paths = [[tuple(p) for p in road["points"]] for road in roads if road["kind"] in kinds]
        mask = Image.new("L", image.size)
        painter = ImageDraw.Draw(mask)
        for points in paths:
            if width >= 8:
                draw.line(points, fill=CLAY, width=width + 6, joint="curve")
            draw.line(points, fill=curb, width=width + (4 if width >= 8 else 3), joint="curve")
            painter.line(points, fill=255, width=width, joint="curve")
        image.paste(surface, mask=mask)
        for y in range(0, image.height, 3):
            for x in range(y % 7, image.width, 7):
                px, py = x + rng.randrange(-2, 3), y + rng.randrange(2)
                if 0 <= px < image.width - 1 and py < image.height and mask.getpixel((px, py)):
                    draw.point((px, py), fill=fleck)
                    if width > 5 and mask.getpixel((px + 1, py)):
                        draw.point((px + 1, py), fill=fleck)
        if width >= 8:
            for points in paths:
                for (x, y), (nx, ny) in zip(points, points[1:]):
                    length = max(abs(nx - x), abs(ny - y))
                    for i in range(5, length - 4, 15):
                        start, end = i / length, (i + 4) / length
                        draw.line((round(x + (nx - x) * start), round(y + (ny - y) * start),
                                   round(x + (nx - x) * end), round(y + (ny - y) * end)),
                                  fill="#ded0aa")


def draw_world_details(image):
    draw = ImageDraw.Draw(image)
    rng = Random(535)

    def shrub(x, y):
        draw.ellipse((x - 4, y - 2, x + 5, y + 2), fill="#588744")
        draw.ellipse((x - 5, y - 5, x + 4, y + 1), fill=LEAF_DARK)
        draw.ellipse((x - 4, y - 5, x + 3, y), fill=LEAF)
        draw.line((x - 3, y - 3, x, y - 4), fill=LEAF_LIGHT)

    def flowers(x, y, color):
        for dx, dy in ((-4, 1), (0, -2), (3, 2), (5, -1)):
            px, py = x + dx, y + dy
            draw.line((px, py, px + 1, py + 3), fill=LEAF_DARK)
            draw.line((px - 1, py, px + 1, py), fill=color)
            draw.point((px, py - 1), fill=CREAM)

    for x, y in ((42, 56), (71, 53), (111, 53), (72, 101), (135, 124),
                 (159, 101), (208, 92), (230, 143), (222, 205), (270, 205),
                 (314, 183), (358, 167), (386, 133), (440, 141), (385, 214)):
        for dx in (-5, 2, 8):
            shrub(x + dx, y + rng.randrange(-2, 3))

    for x, y, color in ((47, 61, "#e57c78"), (79, 61, "#f4d57a"), (106, 61, "#e57c78"),
                        (98, 111, "#f4d57a"), (139, 105, "#e57c78"), (158, 138, "#f4d57a"),
                        (160, 153, "#e57c78"), (185, 110, "#e57c78"), (204, 115, "#f4d57a"),
                        (234, 186, "#f4d57a"), (271, 207, "#e57c78"), (319, 192, "#e57c78"),
                        (362, 175, "#f4d57a"), (393, 210, "#e57c78"), (432, 126, "#f4d57a"),
                        (256, 53, "#9ab7b9"), (280, 49, "#f4d57a"), (298, 56, "#e57c78"),
                        (175, 40, "#f4d57a"), (205, 47, "#9ab7b9")):
        flowers(x, y, color)

    for start, end in (((47, 43), (49, 56)), ((73, 46), (73, 60)),
                       ((103, 49), (105, 60)), ((103, 106), (99, 111)),
                       ((127, 110), (127, 118))):
        draw.line((start, end), fill=CLAY, width=5)
        draw.line((start, end), fill=SAND, width=3)

    for x0, y, x1 in ((34, 52, 47), (53, 52, 66), (76, 53, 100), (109, 53, 119), (103, 113, 122),
                      (137, 121, 153), (165, 180, 194), (200, 180, 216), (362, 184, 384)):
        draw.line((x0, y, x1, y), fill="#995242", width=4)
        draw.line((x0, y - 2, x1, y - 2), fill=CLAY)
        for x in range(x0, x1 + 1, 6):
            draw.rectangle((x, y - 4, x + 1, y + 2), fill="#995242")
            draw.point((x, y - 4), fill=CREAM)

    for x, y, color in ((324, 89, "#ab4d50"), (372, 94, "#638fa0"),
                        (408, 88, "#c7774d"), (274, 222, "#ab4d50")):
        draw.ellipse((x - 1, y, x + 12, y + 6), fill=CLAY)
        draw.rounded_rectangle((x, y - 2, x + 11, y + 4), radius=2, fill=INK)
        draw.rounded_rectangle((x, y - 3, x + 11, y + 2), radius=2, fill=color)
        draw.rectangle((x + 3, y - 2, x + 8, y), fill="#416f87")
        draw.line((x + 4, y - 2, x + 7, y - 2), fill="#a4c4be")
        draw.point((x + 10, y), fill=CREAM)

    for x, y in ((317, 137), (333, 187), (369, 147), (436, 127), (367, 226)):
        draw.ellipse((x - 2, y - 1, x + 5, y + 2), fill="#588744")
        draw.line((x, y - 12, x, y), fill=LEAF_DARK, width=2)
        draw.ellipse((x - 3, y - 15, x + 3, y - 9), fill="#995242")
        draw.ellipse((x - 2, y - 14, x + 2, y - 10), fill=CREAM)

    for x, y in ((257, 207), (308, 195), (356, 162), (148, 127)):
        draw.rectangle((x + 1, y - 1, x + 11, y + 4), fill="#588744")
        draw.line((x + 1, y, x + 1, y + 3), fill="#64424b")
        draw.line((x + 9, y, x + 9, y + 3), fill="#64424b")
        draw.rectangle((x, y - 4, x + 10, y), fill="#995242")
        draw.line((x, y - 4, x + 10, y - 4), fill=CLAY)
        draw.line((x, y - 1, x + 10, y - 1), fill=SAND)

    for x, y, radius in ((30, 44, 9), (59, 73, 11), (92, 71, 9), (121, 53, 10),
                         (139, 79, 11), (151, 91, 8), (179, 106, 11), (201, 133, 10),
                         (214, 135, 8), (161, 160, 10), (183, 166, 11), (198, 191, 10),
                         (220, 185, 8), (224, 218, 11), (246, 215, 8), (295, 242, 10),
                         (325, 250, 11), (338, 263, 9), (389, 235, 10), (397, 147, 9),
                         (444, 150, 8), (427, 285, 10), (279, 51, 8)):
        draw_tree(draw, x, y, radius)


def make_exterior():
    layout = json.loads((ROOT / "maps" / "khatezhino-slice.json").read_text(encoding="utf-8"))
    size = layout["width"], layout["height"]
    rng = Random(17017)
    image = Image.new("RGB", size, GRASS)
    draw_ground(image, rng)
    draw_roads(image, layout["roads"], rng)
    draw_mira_court(image)
    draw_world_details(image)
    for building in sorted(layout["buildings"], key=lambda item: max(y for _, y in item["points"])):
        draw_map_building(image, building, layout["markers"])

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
