#!/usr/bin/env python3
from pathlib import Path
from random import Random

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"
SCALE = 3
EXTERIOR_SIZE = (1536 * SCALE, 1024 * SCALE)

INK = "#252238"
GRASS = "#6fba49"
GRASS_DARK = "#4a963f"
GRASS_LIGHT = "#9bd45b"
PATH = "#d7c27d"
PATH_DARK = "#b59d62"
ROAD = "#4c5260"
ROAD_EDGE = "#303642"
ROOF = "#b64b3a"
ROOF_DARK = "#74323a"
ROOF_LIGHT = "#d26b43"
WALL = "#e3c47d"
WALL_DARK = "#a76d4d"
WINDOW = "#80b8c2"
WATER = "#4aa5ad"
WATER_LIGHT = "#7cc6b5"
WOOD = "#8b4f3e"
WOOD_DARK = "#5b3540"
FLOOR = "#d99a4d"
FLOOR_LIGHT = "#efbd64"


def polygon(draw: ImageDraw.ImageDraw, points, fill):
    draw.polygon([(int(x * SCALE), int(y * SCALE)) for x, y in points], fill=fill)


def line(draw: ImageDraw.ImageDraw, points, fill, width):
    draw.line(
        [(int(x * SCALE), int(y * SCALE)) for x, y in points],
        fill=fill,
        width=int(width * SCALE),
        joint="curve",
    )


def building(draw: ImageDraw.ImageDraw, box, door_x=None, levels=3):
    x0, y0, x1, y1 = [int(v * SCALE) for v in box]
    shadow = 8 * SCALE
    draw.rectangle((x0 + shadow, y0 + shadow, x1 + shadow, y1 + shadow), fill="#355f3d")
    draw.rectangle((x0, y0, x1, y1), fill=WALL_DARK, outline=INK, width=3 * SCALE)
    roof_h = min(34 * SCALE, max(18 * SCALE, (y1 - y0) // 3))
    draw.rectangle((x0, y0, x1, y0 + roof_h), fill=ROOF, outline=INK, width=3 * SCALE)
    for y in range(y0 + 6 * SCALE, y0 + roof_h, 8 * SCALE):
        draw.line((x0 + 4 * SCALE, y, x1 - 4 * SCALE, y), fill=ROOF_DARK, width=2 * SCALE)
    draw.line(
        (x0 + 4 * SCALE, y0 + 4 * SCALE, x1 - 4 * SCALE, y0 + 4 * SCALE),
        fill=ROOF_LIGHT,
        width=2 * SCALE,
    )
    wall_top = y0 + roof_h + 3 * SCALE
    window_y = wall_top + 7 * SCALE
    step = 26 * SCALE
    for x in range(x0 + 12 * SCALE, x1 - 10 * SCALE, step):
        draw.rectangle(
            (x, window_y, x + 10 * SCALE, window_y + 8 * SCALE),
            fill=WINDOW,
            outline=INK,
            width=SCALE,
        )
        draw.line((x + SCALE, window_y + 2 * SCALE, x + 9 * SCALE, window_y + 2 * SCALE), fill="#d7eff0", width=SCALE)
    if levels >= 5 and window_y + 16 * SCALE < y1 - 12 * SCALE:
        for x in range(x0 + 12 * SCALE, x1 - 10 * SCALE, step):
            y = window_y + 16 * SCALE
            draw.rectangle((x, y, x + 10 * SCALE, y + 8 * SCALE), fill=WINDOW, outline=INK, width=SCALE)
    if door_x is not None:
        dx = int(door_x * SCALE)
        door_w = 18 * SCALE
        door_h = 26 * SCALE
        draw.rectangle((dx - door_w // 2, y1 - door_h, dx + door_w // 2, y1 + 2 * SCALE), fill=WOOD_DARK, outline=INK, width=2 * SCALE)
        draw.rectangle((dx - 5 * SCALE, y1 - 20 * SCALE, dx + 5 * SCALE, y1 - 7 * SCALE), fill="#6f9ca8")
        draw.rectangle((dx - 14 * SCALE, y1 + 2 * SCALE, dx + 14 * SCALE, y1 + 7 * SCALE), fill=PATH_DARK)


def make_exterior():
    rng = Random(17017)
    image = Image.new("RGB", EXTERIOR_SIZE, GRASS)
    draw = ImageDraw.Draw(image)
    tile = 16
    for y in range(0, EXTERIOR_SIZE[1], tile):
        for x in range(0, EXTERIOR_SIZE[0], tile):
            n = rng.randrange(20)
            if n < 4:
                draw.rectangle((x + 3, y + 5, x + 4, y + 10), fill=GRASS_DARK)
                draw.point((x + 6, y + 7), fill=GRASS_LIGHT)
            elif n == 5:
                draw.rectangle((x + 9, y + 3, x + 11, y + 5), fill="#e7d866")

    # Roads and footpaths follow the same saved prototype layout, enlarged threefold.
    roads = [
        [(0, 146), (450, 160), (900, 175), (1536, 205)],
        [(0, 0), (72, 150), (215, 330), (510, 565), (760, 690)],
        [(0, 430), (255, 510), (510, 650), (815, 785), (1080, 810), (1536, 885)],
        [(1090, 245), (1080, 520), (1095, 780)],
    ]
    for road in roads:
        line(draw, road, ROAD_EDGE, 38)
        line(draw, road, ROAD, 28)
        for a, b in zip(road, road[1:]):
            ax, ay = a
            bx, by = b
            steps = max(1, int(((bx - ax) ** 2 + (by - ay) ** 2) ** 0.5 / 30))
            for i in range(0, steps, 2):
                t = i / steps
                x = (ax + (bx - ax) * t) * SCALE
                y = (ay + (by - ay) * t) * SCALE
                draw.rectangle((x - 5 * SCALE, y - SCALE, x + 5 * SCALE, y + SCALE), fill="#bbc0b1")

    paths = [
        [(350, 220), (350, 430), (520, 520), (620, 650)],
        [(520, 250), (520, 680)],
        [(700, 230), (700, 700)],
        [(920, 250), (920, 715)],
        [(350, 390), (1030, 390)],
        [(610, 700), (1040, 700)],
        [(840, 660), (840, 735)],
    ]
    for path in paths:
        line(draw, path, PATH_DARK, 18)
        line(draw, path, PATH, 12)

    # Saved Mira 17A and Mira 17 proportions, rendered as large pixel-art footprints.
    building(draw, (480, 335, 654, 535), levels=5)
    building(draw, (480, 335, 760, 390), levels=5)
    building(draw, (730, 450, 908, 662), door_x=840, levels=3)
    building(draw, (730, 600, 928, 662), door_x=840, levels=3)
    building(draw, (815, 335, 935, 383), levels=3)
    building(draw, (955, 445, 1073, 493), levels=3)
    building(draw, (1138, 360, 1202, 530), levels=3)

    # Smaller surrounding structures and gardens keep the district dense.
    for box in [
        (245, 250, 330, 315),
        (280, 555, 350, 615),
        (370, 690, 450, 750),
        (980, 615, 1050, 675),
        (1180, 610, 1260, 670),
        (1280, 330, 1370, 390),
    ]:
        building(draw, box, levels=1)

    # Trees use the same limited palette and hard-edged pixel clusters.
    for _ in range(135):
        x = rng.randrange(35 * SCALE, EXTERIOR_SIZE[0] - 35 * SCALE)
        y = rng.randrange(30 * SCALE, EXTERIOR_SIZE[1] - 30 * SCALE)
        if rng.random() < 0.55 and 260 * SCALE < x < 1260 * SCALE and 250 * SCALE < y < 760 * SCALE:
            continue
        r = rng.choice((10, 12, 14)) * SCALE
        draw.rectangle((x - 2 * SCALE, y, x + 2 * SCALE, y + 13 * SCALE), fill=WOOD_DARK)
        draw.ellipse((x - r, y - r, x + r, y + r), fill=GRASS_DARK, outline=INK, width=2 * SCALE)
        draw.rectangle((x - r // 2, y - r // 2, x + r // 3, y), fill=GRASS_LIGHT)

    # Water at the south-east edge hints at the larger connected overworld.
    water = [(890, 940), (1110, 915), (1280, 930), (1536, 900), (1536, 1024), (880, 1024)]
    polygon(draw, water, WATER)
    line(draw, [(900, 955), (1110, 930), (1290, 945), (1536, 915)], WATER_LIGHT, 4)

    image.save(ASSETS / "mira-exterior.png", optimize=True)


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


def make_ivan():
    sheet = Image.new("RGBA", (32 * 8, 32), (0, 0, 0, 0))
    for frame in range(8):
        direction = frame // 2
        step = frame % 2
        image = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
        draw = ImageDraw.Draw(image)
        ox = 0 if step == 0 else 1
        hair = "#5a382e"
        skin = "#e6ad72"
        shirt = "#55a35c"
        shirt_dark = "#34754e"
        pants = "#39445f"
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
    sheet.save(ASSETS / "ivan-sheet.png", optimize=True)


if __name__ == "__main__":
    ASSETS.mkdir(parents=True, exist_ok=True)
    make_exterior()
    make_interior()
    make_ivan()
    print("Generated original pixel-art exterior, interior, and Ivan sprite sheet.")
