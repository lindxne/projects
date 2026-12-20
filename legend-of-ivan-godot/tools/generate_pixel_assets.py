#!/usr/bin/env python3
import json
from pathlib import Path
from random import Random

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"

INK = "#252238"
ROAD = "#4c5260"
ROAD_EDGE = "#303642"
WALL = "#e3c47d"
WOOD = "#8b4f3e"
WOOD_DARK = "#5b3540"
FLOOR = "#d99a4d"
FLOOR_LIGHT = "#efbd64"


def draw_mira_court(image):
    patch = Image.new("RGBA", (304, 219))
    draw = ImageDraw.Draw(patch)
    dark, red, cream = "#492838", "#783745", "#f0dca7"
    stone, grout, sand = "#c1b596", "#92896f", "#dcc28b"
    rng = Random(171)

    def paving(box):
        x0, y0, x1, y1 = box
        draw.rectangle(box, fill=grout)
        for y in range(y0 + 1, y1, 4):
            for x in range(x0 + 1 - (y // 4 % 2) * 3, x1, 7):
                if x + 5 > x0:
                    draw.rectangle((max(x, x0 + 1), y, min(x + 5, x1 - 1), min(y + 2, y1 - 1)),
                                   fill=rng.choice((stone, stone, "#cabe9d", "#afa589")))

    draw.rectangle((184, 69, 300, 213), fill="#639a45")
    draw.rectangle((188, 73, 296, 209), fill="#7db34f")
    for _ in range(185):
        x, y = rng.randrange(189, 296), rng.randrange(74, 210)
        draw.line((x, y, x + 1, y), fill=rng.choice(("#91c45c", "#639a45")))
    paving((179, 62, 300, 75))
    paving((184, 75, 195, 211))
    paving((234, 76, 247, 200))
    paving((287, 76, 299, 196))
    paving((184, 191, 300, 205))
    for box in ((199, 85, 229, 125), (252, 84, 283, 125), (199, 136, 229, 176), (252, 137, 283, 177)):
        draw.rounded_rectangle(box, radius=3, fill="#b99e6a")
        draw.rounded_rectangle((box[0] + 1, box[1] + 1, box[2] - 1, box[3] - 1), radius=3, fill=sand)
        for _ in range(15):
            x, y = rng.randrange(box[0] + 2, box[2] - 1), rng.randrange(box[1] + 2, box[3] - 1)
            draw.point((x, y), fill="#c8ab76")

    def frame(points, color, width=1):
        draw.line(points, fill=INK, width=width + 2, joint="curve")
        draw.line(points, fill=color, width=width, joint="curve")

    steel, yellow, blue = "#487388", "#e6b654", "#448fb0"
    for x, y in ((214, 121), (266, 120), (213, 171), (267, 172)):
        draw.ellipse((x - 11, y - 4, x + 12, y + 2), fill="#b99e6a")

    # Swing, slide, climbing frame and basketball stand.
    for x in (201, 226):
        frame([(x, 119), (x + 1, 98), (x + 3, 118)], steel)
    frame([(202, 97), (227, 97)], red, 2)
    for x in (208, 219):
        draw.line((x, 99, x, 111), fill=INK)
        draw.line((x + 3, 99, x + 3, 111), fill=INK)
        draw.line((x - 1, 112, x + 4, 112), fill=red, width=2)

    for x in (254, 260):
        frame([(x, 116), (x, 97)], red)
    for y in range(99, 115, 4):
        draw.line((254, y, 260, y), fill=yellow)
    draw.polygon([(258, 95), (265, 95), (269, 104), (278, 115), (278, 119),
                  (271, 119), (264, 111)], fill=INK)
    draw.line([(261, 97), (266, 107), (275, 117)], fill=blue, width=5)
    draw.line([(260, 96), (265, 107), (273, 116)], fill="#78b8c2")

    for x in (202, 222):
        frame([(x, 172), (x, 150), (x + 5, 144), (x + 5, 165)], steel)
    for y in (151, 156, 161, 166):
        draw.line((202, y, 222, y), fill=yellow)
    for x in range(207, 229, 5):
        draw.line((x, 145, x - 5, 151), fill=yellow)
    frame([(202, 150), (222, 150), (227, 144), (207, 144), (202, 150)], blue)

    frame([(266, 174), (266, 151)], red, 2)
    draw.rectangle((258, 143, 274, 151), fill=red, outline=INK)
    draw.rectangle((260, 145, 272, 149), fill=cream)
    draw.rectangle((264, 147, 268, 149), outline=dark)
    draw.ellipse((263, 150, 269, 153), outline=red)
    draw.line((264, 154, 268, 154), fill=cream)

    for x, y in ((231, 78), (250, 131), (231, 187), (286, 184)):
        draw.line((x, y, x + 5, y + 3), fill="#567d43", width=2)
        draw.line((x, y - 8, x, y), fill=INK, width=2)
        draw.ellipse((x - 2, y - 11, x + 2, y - 7), fill=cream, outline=grout)

    court = patch.crop((179, 62, 301, 214)).resize((48, 78), Image.Resampling.NEAREST)
    image.paste(court, (260, 117), court.getchannel("A"))


def draw_map_building(image, feature, door):
    pts = [tuple(p) for p in feature["points"]]
    xs, ys = zip(*pts)
    left, top = min(xs), min(ys)
    width, height = max(xs) - left + 1, max(ys) - top + 1
    pts = [(x - left, y - top) for x, y in pts]
    mask = Image.new("L", (width, height))
    ImageDraw.Draw(mask).polygon(pts, fill=255)
    tile = Image.new("RGB", mask.size)
    draw = ImageDraw.Draw(tile)
    building_id = feature["id"]
    mira = building_id == 238903169
    apartment = feature["kind"] == "apartments"
    church = feature["kind"] == "church"
    if mira:
        dark, red, light = "#492838", "#783745", "#a35459"
    elif church:
        dark, red, light = "#253f4b", "#477480", "#78a2a0"
    elif apartment:
        apartment_colors = {
            83702974: ("#38434b", "#6e7c7d", "#9ba3a0"),
            83702985: ("#303943", "#536b77", "#819499"),
            975114420: ("#353c46", "#66737a", "#8d9896"),
        }
        dark, red, light = apartment_colors.get(building_id, ("#303943", "#586d78", "#7a9096"))
    else:
        dark, red, light = [
            ("#63383b", "#9c5145", "#c57959"),
            ("#364652", "#527b87", "#80a0a0"),
            ("#475541", "#63835b", "#8ba16c"),
        ][feature["id"] % 3]
    image.paste(dark, (left + 2, top + 3, left + width + 2, top + height + 3), mask)
    draw.rectangle((0, 0, width, height), fill=red)
    wing = min(24, width // 2)
    if mira:
        draw.rectangle((0, 0, width, 15), fill=light)
        draw.line((0, 14, width, 14), fill=dark, width=2)
        draw.rectangle((0, 20, wing, height), fill=light)
        draw.line((wing, 20, wing, height), fill=dark, width=2)
    elif church:
        draw.rectangle((0, 0, width, height), fill=red)
        draw.line((0, height // 2, width, height // 2), fill=dark, width=2)
        draw.line((width // 2, 0, width // 2, height), fill=light, width=2)
    else:
        draw.rectangle((0, 0, width, height // 2), fill=light)
        draw.line((0, height // 2, width, height // 2), fill=dark, width=2)
    for y in range(3, height - 1, 4):
        draw.line((0, y, width, y), fill=dark if y % 8 == 3 else red)
    for x in range(6, width - 2, 12):
        for y in range(5, height - 2, 15):
            if not mira and y != 5:
                continue
            draw.rectangle((x, y, x + 2, y + 3), fill=dark)
            draw.line((x, y, x + 2, y), fill=light)
            if mira and y + 6 < height:
                draw.polygon([(x + 1, y + 8), (x + 3, y + 4), (x + 5, y + 8)], fill="#f0dca7")
                draw.point((x + 3, y + 7), fill="#8ab4ba")
    if church:
        cx = width // 2
        draw.ellipse((cx - 3, 2, cx + 3, 8), fill="#d4b44f", outline=dark)
        draw.line((cx, 0, cx, 4), fill="#f0dca7")
        draw.line((cx - 2, 2, cx + 2, 2), fill="#f0dca7")
    elif apartment and not mira:
        for x in range(7, width - 4, 17):
            draw.rectangle((x, 3, x + 4, 6), fill=dark)
            draw.point((x + 1, 3), fill="#adb9b3")
    draw.line(pts + pts[:1], fill=dark)
    for x in range(1, width - 1):
        south_edges = [y for y in range(1, height) if mask.getpixel((x, y)) and
                       (y == height - 1 or not mask.getpixel((x, y + 1)))]
        for y in south_edges:
            if x % 11 > 7:
                continue
            draw.line((x, y - min(3, height // 4), x, y - 1), fill="#f0dca7" if mira else WALL)
            if mira:
                draw.point((x, y - 2), fill="#8ab4ba")
                draw.point((x, y - 1), fill=red)
    image.paste(tile, (left, top), mask)
    if feature["id"] == 83702985:
        x, y = door
        draw = ImageDraw.Draw(image)
        draw.rectangle((x - 3, y - 5, x + 3, y - 1), fill=INK)
        draw.line((x - 4, y - 4, x + 4, y - 4), fill="#9b5350", width=2)
        draw.line((x - 3, y, x + 3, y), fill="#e7cd98")


def draw_world_details(image):
    draw = ImageDraw.Draw(image)
    ink = INK

    def parked_car(x, y, color, vertical=False):
        if vertical:
            draw.rectangle((x, y, x + 3, y + 7), fill=ink)
            draw.rectangle((x + 1, y + 1, x + 2, y + 6), fill=color)
            draw.point((x + 1, y + 2), fill="#b8d4d2")
        else:
            draw.rectangle((x, y, x + 7, y + 3), fill=ink)
            draw.rectangle((x + 1, y + 1, x + 6, y + 2), fill=color)
            draw.point((x + 2, y + 1), fill="#b8d4d2")

    def tree(x, y, color="#476f43"):
        draw.ellipse((x - 5, y - 4, x + 5, y + 4), fill=ink)
        draw.ellipse((x - 4, y - 5, x + 3, y + 2), fill=color)
        draw.ellipse((x - 1, y - 2, x + 5, y + 3), fill="#5f8b4c")
        draw.point((x - 1, y - 4), fill="#83a75a")
        draw.rectangle((x - 1, y + 3, x + 1, y + 6), fill="#6a4737")

    def lamp(x, y):
        draw.line((x, y - 7, x, y + 1), fill=ink, width=2)
        draw.ellipse((x - 2, y - 9, x + 2, y - 5), fill="#f0dca7", outline="#7b765f")

    # Parking strips beside the real apartment access roads.
    for x in range(323, 386, 12):
        draw.line((x, 88, x + 7, 89), fill="#d3c7a5")
    for x, color in ((326, "#9b5350"), (350, "#4e7180"), (374, "#d2b05e")):
        parked_car(x, 90, color)
    for y, color in ((184, "#9b5350"), (203, "#d1d0c3"), (222, "#4e7180")):
        parked_car(429, y, color, True)

    # Trees and shrubs follow the street edges and break up empty lawns.
    for x, y in ((31, 58), (51, 63), (89, 61), (117, 70), (144, 91),
                 (160, 44), (211, 72), (224, 205), (338, 86), (447, 132),
                 (338, 274), (448, 278), (299, 231), (327, 238)):
        tree(x, y)
    for x, y in ((233, 205), (330, 190), (342, 198), (388, 142), (433, 147)):
        draw.ellipse((x - 4, y - 2, x + 4, y + 2), fill="#456e43", outline=ink)
        draw.point((x, y - 2), fill="#88ad59")

    for x, y in ((320, 130), (332, 181), (370, 144), (436, 126), (369, 222)):
        lamp(x, y)

    # Benches near the playground and apartment entrances.
    for x, y in ((247, 199), (311, 190), (352, 164)):
        draw.rectangle((x, y, x + 9, y + 2), fill="#704333", outline=ink)
        draw.point((x + 1, y + 3), fill=ink)
        draw.point((x + 8, y + 3), fill=ink)


def make_exterior():
    layout = json.loads((ROOT / "maps" / "khatezhino-slice.json").read_text(encoding="utf-8"))
    size = layout["width"], layout["height"]
    rng = Random(17017)
    image = Image.new("RGB", size, "#78aa51")
    draw = ImageDraw.Draw(image)
    for _ in range(2800):
        x, y = rng.randrange(size[0]), rng.randrange(size[1])
        color = rng.choice(("#6b9b49", "#87b657", "#94be5f", "#7ba951"))
        draw.line((x, y, x + rng.randrange(1, 4), y), fill=color)
    path_types = {"footway", "path", "steps"}
    for path in sorted(layout["roads"], key=lambda road: road["kind"] not in path_types):
        points = [tuple(p) for p in path["points"]]
        kind = path["kind"]
        if kind in ("footway", "steps"):
            edge, color, width = "#9a906f", "#c9bd98", 2
        elif kind == "path":
            edge, color, width = "#9d825c", "#bfa477", 2
        elif kind == "service":
            edge, color, width = "#77796f", "#a3a396", 5
        elif kind in ("secondary", "trunk", "tertiary"):
            edge, color, width = "#444952", "#686d73", 10
        else:
            edge, color, width = "#565c60", "#7d817e", 7
        draw.line(points, fill=edge, width=width + 2, joint="curve")
        draw.line(points, fill=color, width=width, joint="curve")
    draw_mira_court(image)
    draw_world_details(image)
    for building in layout["buildings"]:
        draw_map_building(image, building, layout["markers"]["door"])

    perimeter = [tuple(point) for point in layout["boundary"]]
    mask = Image.new("L", size)
    border = ImageDraw.Draw(mask)
    border.polygon(perimeter, fill=255)
    forest = Image.new("RGB", size, "#344d40")
    draw = ImageDraw.Draw(forest)
    for y in range(2, size[1], 8):
        for x in range(2, size[0], 8):
            px, py = x + rng.randrange(6), y + rng.randrange(6)
            color = rng.choice(("#3b5943", "#476447", "#52704b"))
            draw.ellipse((px - 4, py - 4, px + 3, py + 2), fill=color)
            draw.line((px - 2, py - 3, px + 1, py - 3), fill="#64794d")
    forest.paste(image, mask=mask)
    forest = forest.quantize(colors=64, method=Image.Quantize.FASTOCTREE).convert("RGB")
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
