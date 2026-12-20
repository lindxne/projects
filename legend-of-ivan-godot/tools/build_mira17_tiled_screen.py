#!/usr/bin/env python3

from __future__ import annotations

import math
import subprocess
from pathlib import Path
from xml.etree import ElementTree as ET

from PIL import Image, ImageDraw, ImageFilter


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "art-source" / "mira17-original-wide-concept.png"
ATLAS = ROOT / "assets" / "mira17-approved-tiles.png"
OUTPUT = ROOT / "assets" / "mira17-tiled-screen.png"
MAP = ROOT / "maps" / "mira17-screen.tmx"
CANOPIES = ROOT / "assets" / "mira17-canopies.png"
# Crown silhouettes traced on the native raster, excluding trunks and ground shadows.
CANOPY_OUTLINES = [
    ((83, 34), (90, 31), (100, 34), (101, 39), (105, 42),
     (106, 49), (110, 52), (112, 56), (109, 61), (115, 65),
     (113, 73), (108, 77), (102, 78), (97, 81), (91, 79),
     (88, 82), (82, 79), (78, 81), (73, 78), (69, 80),
     (65, 76), (60, 79), (55, 76), (52, 75), (52, 66),
     (57, 62), (59, 56), (63, 52), (63, 46), (71, 41),
     (77, 41), (81, 38)),
    ((176, 74), (180, 72), (188, 72), (191, 75), (196, 75),
     (199, 80), (202, 81), (204, 87), (210, 89), (211, 98),
     (214, 100), (217, 108), (215, 112), (214, 116), (211, 119),
     (204, 120), (200, 123), (195, 120), (190, 122), (187, 120),
     (183, 122), (177, 120), (174, 122), (171, 119), (168, 121),
     (164, 117), (161, 114), (158, 111), (158, 107), (158, 102),
     (162, 98), (160, 94), (162, 89), (168, 84), (167, 80),
     (173, 76)),
    ((451, 74), (456, 72), (463, 74), (467, 77), (472, 78),
     (477, 83), (476, 89), (480, 93), (484, 97), (483, 102),
     (485, 105), (485, 110), (482, 115), (480, 119), (475, 122),
     (471, 123), (467, 123), (463, 120), (459, 122), (454, 120),
     (449, 122), (445, 123), (441, 121), (438, 116), (434, 114),
     (432, 110), (432, 106), (434, 101), (432, 97), (434, 93),
     (438, 90), (438, 86), (442, 82), (442, 79), (447, 77)),
    ((127, 173), (133, 170), (136, 172), (143, 170), (150, 173),
     (151, 177), (156, 179), (157, 184), (163, 188), (162, 193),
     (166, 196), (166, 205), (168, 209), (165, 213), (163, 216),
     (160, 218), (154, 218), (149, 221), (146, 218), (140, 221),
     (135, 219), (130, 221), (126, 218), (122, 219), (117, 215),
     (112, 213), (112, 208), (108, 205), (109, 200), (112, 197),
     (110, 192), (113, 188), (117, 185), (117, 181), (122, 178),
     (123, 175)),
    ((83, 247), (89, 243), (94, 244), (98, 248), (104, 249),
     (109, 252), (112, 257), (111, 264), (115, 267), (115, 274),
     (120, 278), (122, 284), (120, 290), (115, 293), (112, 298),
     (107, 301), (101, 302), (96, 302), (91, 305), (86, 301),
     (82, 303), (78, 307), (75, 304), (71, 305), (66, 301),
     (62, 301), (58, 297), (55, 293), (57, 288), (54, 285),
     (54, 279), (57, 274), (57, 270), (62, 266), (62, 262),
     (67, 259), (68, 254), (75, 250), (79, 251)),
    ((450, 173), (458, 170), (464, 174), (469, 172), (473, 176),
     (475, 181), (481, 183), (482, 189), (480, 194), (484, 197),
     (485, 202), (488, 206), (488, 212), (487, 218), (484, 221),
     (481, 224), (476, 226), (472, 229), (468, 226), (463, 228),
     (460, 226), (456, 226), (454, 228), (450, 225), (446, 229),
     (443, 228), (440, 224), (434, 224), (431, 221), (429, 217),
     (427, 214), (428, 209), (426, 206), (429, 201), (429, 197),
     (434, 193), (433, 189), (435, 185), (440, 182), (440, 178),
     (445, 177)),
    ((404, 249), (410, 250), (416, 246), (424, 248), (427, 252),
     (432, 251), (437, 254), (439, 259), (438, 264), (445, 267),
     (447, 272), (445, 277), (450, 281), (452, 285), (452, 291),
     (449, 296), (447, 301), (444, 304), (437, 305), (434, 307),
     (431, 305), (427, 307), (423, 306), (420, 304), (416, 305),
     (412, 304), (408, 308), (404, 306), (400, 307), (396, 303),
     (393, 303), (391, 298), (388, 296), (389, 291), (386, 288),
     (387, 284), (390, 279), (390, 275), (392, 271), (391, 267),
     (394, 263), (396, 260), (396, 255), (400, 251)),
]
TILED = Path("/home/ubuntu/tools/tiled/Tiled-1.12.2.AppImage")

TILE = 16
SOURCE_CELL = 3
NATIVE_SIZE = (512, 336)
MAP_SIZE = NATIVE_SIZE
MAP_TILES = (MAP_SIZE[0] // TILE, MAP_SIZE[1] // TILE)
DOOR = (345, 74)
FACADE_BASE = 60
ATLAS_COLUMNS = 16


def clean_source() -> Image.Image:
    source = Image.open(SOURCE).convert("RGB")
    # This source has no stable global pixel phase. Sample a median per 3×3
    # source cell and trim the bottom 16 source rows to whole gameplay tiles.
    width, height = (size * SOURCE_CELL for size in NATIVE_SIZE)
    native = source.filter(ImageFilter.MedianFilter(SOURCE_CELL)).resize(
        NATIVE_SIZE, Image.Resampling.NEAREST, box=(0, 0, width, height)
    )
    return native.quantize(
        colors=64,
        method=Image.Quantize.MEDIANCUT,
        dither=Image.Dither.NONE,
    ).convert("RGBA")


def write_canopies(screen: Image.Image) -> None:
    mask = Image.new("L", screen.size, 0)
    draw = ImageDraw.Draw(mask)
    for crown in CANOPY_OUTLINES:
        draw.polygon(crown, fill=255)
    core = mask.filter(ImageFilter.MinFilter(7))
    for y in range(screen.height):
        for x in range(screen.width):
            if not mask.getpixel((x, y)) or core.getpixel((x, y)):
                continue
            r, g, b, _ = screen.getpixel((x, y))
            # Retain the teal and charcoal outlines, not bright grass or brown trunks.
            if not (r <= 47 and r - 5 <= g <= 100 and b >= 26):
                mask.putpixel((x, y), 0)
    for y in range(1, screen.height - 1):
        for x in range(1, screen.width - 1):
            if mask.getpixel((x, y)) and not any(
                mask.getpixel((x + dx, y + dy))
                for dy in (-1, 0, 1) for dx in (-1, 0, 1) if dx or dy
            ):
                mask.putpixel((x, y), 0)
    canopies = Image.new("RGBA", screen.size)
    canopies.paste(screen, (0, 0), mask)
    canopies.save(CANOPIES)


def make_atlas(screen: Image.Image) -> tuple[Image.Image, list[int]]:
    unique_tiles: dict[bytes, int] = {}
    tiles: list[Image.Image] = []
    gids: list[int] = []
    for tile_y in range(MAP_TILES[1]):
        for tile_x in range(MAP_TILES[0]):
            image = screen.crop(
                (
                    tile_x * TILE,
                    tile_y * TILE,
                    (tile_x + 1) * TILE,
                    (tile_y + 1) * TILE,
                )
            )
            key = image.tobytes()
            tile_id = unique_tiles.get(key)
            if tile_id is None:
                tile_id = len(tiles)
                unique_tiles[key] = tile_id
                tiles.append(image)
            gids.append(tile_id + 1)

    atlas_rows = math.ceil(len(tiles) / ATLAS_COLUMNS)
    atlas = Image.new("RGBA", (ATLAS_COLUMNS * TILE, atlas_rows * TILE))
    for tile_id, image in enumerate(tiles):
        x = (tile_id % ATLAS_COLUMNS) * TILE
        y = (tile_id // ATLAS_COLUMNS) * TILE
        atlas.alpha_composite(image, (x, y))
    return atlas, gids


def property_node(parent: ET.Element, name: str, value: str) -> None:
    ET.SubElement(parent, "property", name=name, value=value)


def write_map(atlas: Image.Image, gids: list[int]) -> None:
    tile_count = (atlas.width // TILE) * (atlas.height // TILE)
    tiled_map = ET.Element(
        "map",
        version="1.10",
        tiledversion="1.12.2",
        orientation="orthogonal",
        renderorder="right-down",
        width=str(MAP_TILES[0]),
        height=str(MAP_TILES[1]),
        tilewidth=str(TILE),
        tileheight=str(TILE),
        infinite="0",
        nextlayerid="3",
        nextobjectid="4",
    )
    properties = ET.SubElement(tiled_map, "properties")
    property_node(properties, "art_direction", "approved-close-apartment-higher-angle")
    property_node(properties, "grid", "16")
    property_node(properties, "source", "original real-photo-based concept")

    tileset = ET.SubElement(
        tiled_map,
        "tileset",
        firstgid="1",
        name="mira17-approved",
        tilewidth=str(TILE),
        tileheight=str(TILE),
        tilecount=str(tile_count),
        columns=str(ATLAS_COLUMNS),
    )
    ET.SubElement(
        tileset,
        "image",
        source="../assets/mira17-approved-tiles.png",
        width=str(atlas.width),
        height=str(atlas.height),
    )
    layer = ET.SubElement(
        tiled_map,
        "layer",
        id="1",
        name="Approved exterior tiles",
        width=str(MAP_TILES[0]),
        height=str(MAP_TILES[1]),
    )
    data = ET.SubElement(layer, "data", encoding="csv")
    data.text = "\n" + ",".join(str(gid) for gid in gids) + "\n"

    objects = ET.SubElement(
        tiled_map,
        "objectgroup",
        id="2",
        name="Gameplay anchors",
        visible="0",
    )
    ET.SubElement(
        objects,
        "object",
        id="1",
        name="Mira 17 entrance",
        type="door",
        x=str(DOOR[0]),
        y=str(DOOR[1]),
        point="",
    )
    ET.SubElement(
        objects,
        "object",
        id="2",
        name="Facade left",
        type="collision",
        x="0",
        y="0",
        width=str(DOOR[0] - 18),
        height=str(FACADE_BASE),
    )
    ET.SubElement(
        objects,
        "object",
        id="3",
        name="Facade right",
        type="collision",
        x=str(DOOR[0] + 18),
        y="0",
        width=str(MAP_SIZE[0] - DOOR[0] - 18),
        height=str(FACADE_BASE),
    )
    ET.indent(tiled_map)
    ET.ElementTree(tiled_map).write(MAP, encoding="UTF-8", xml_declaration=True)


def main() -> None:
    for path in (SOURCE, TILED):
        if not path.exists():
            raise SystemExit(f"Missing required source or tool: {path}")
    screen = clean_source()
    atlas, gids = make_atlas(screen)
    atlas.save(ATLAS)
    write_map(atlas, gids)
    subprocess.run(
        [
            str(TILED),
            "tmxrasterizer",
            "--no-smoothing",
            str(MAP),
            str(OUTPUT),
        ],
        check=True,
    )
    rendered = Image.open(OUTPUT).convert("RGBA")
    if rendered.tobytes() != screen.tobytes():
        raise SystemExit("Tiled raster does not match the native pixel grid")
    write_canopies(rendered)
    print(
        f"Built {MAP_TILES[0]}x{MAP_TILES[1]} Tiled screen "
        f"with {len(set(gids))} unique tiles"
    )


if __name__ == "__main__":
    main()
