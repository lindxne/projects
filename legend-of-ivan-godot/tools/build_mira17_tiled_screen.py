#!/usr/bin/env python3

from __future__ import annotations

import math
import subprocess
from pathlib import Path
from xml.etree import ElementTree as ET

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "art-source" / "mira17-original-wide-concept.png"
ATLAS = ROOT / "assets" / "mira17-approved-tiles.png"
OUTPUT = ROOT / "assets" / "mira17-tiled-screen.png"
MAP = ROOT / "maps" / "mira17-screen.tmx"
CANOPIES = ROOT / "assets" / "mira17-canopies.png"
CANOPY_RECTS = [
    (60, 30, 58, 55), (160, 70, 58, 55), (430, 72, 56, 53),
    (106, 172, 60, 56), (52, 250, 72, 63), (424, 172, 66, 58),
    (386, 254, 70, 64),
]
TILED = Path("/home/ubuntu/tools/tiled/Tiled-1.12.2.AppImage")

TILE = 16
NATIVE_SIZE = (512, 384)
MAP_SIZE = (512, 384)
MAP_TILES = (MAP_SIZE[0] // TILE, MAP_SIZE[1] // TILE)
DOOR = (344, 73)
ATLAS_COLUMNS = 16


def clean_source() -> Image.Image:
    source = Image.open(SOURCE).convert("RGB")
    native = source.resize(NATIVE_SIZE, Image.Resampling.NEAREST)
    return native.quantize(
        colors=64,
        method=Image.Quantize.MEDIANCUT,
        dither=Image.Dither.NONE,
    ).convert("RGBA")


def write_canopies(screen: Image.Image) -> None:
    mask = Image.new("L", screen.size, 0)
    draw = ImageDraw.Draw(mask)
    for x, y, w, h in CANOPY_RECTS:
        draw.ellipse((x + 2, y, x + w - 3, y + h - 6), fill=255)
    canopies = Image.new("RGBA", screen.size)
    canopies.paste(screen, (0, 0), mask)
    canopies.save(CANOPIES)


def extend_for_camera(native: Image.Image) -> Image.Image:
    canvas = Image.new("RGBA", (528, MAP_SIZE[1]))
    canvas.alpha_composite(native, (16, 0))
    canvas.alpha_composite(native.crop((0, 0, 16, 576)), (0, 0))

    extended = Image.new("RGBA", MAP_SIZE)
    extended.alpha_composite(canvas, (0, 0))
    side = canvas.crop((400, 0, 528, MAP_SIZE[1]))
    mirrored_side = side.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    extended.alpha_composite(mirrored_side, (528, 0))
    extended.alpha_composite(side, (656, 0))
    extended.alpha_composite(mirrored_side.crop((0, 0, 32, MAP_SIZE[1])), (784, 0))
    return extended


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
        y="33",
        width=str(DOOR[0] - 18),
        height="40",
    )
    ET.SubElement(
        objects,
        "object",
        id="3",
        name="Facade right",
        type="collision",
        x=str(DOOR[0] + 18),
        y="33",
        width=str(MAP_SIZE[0] - DOOR[0] - 18),
        height="40",
    )
    ET.indent(tiled_map)
    ET.ElementTree(tiled_map).write(MAP, encoding="UTF-8", xml_declaration=True)


def main() -> None:
    for path in (SOURCE, TILED):
        if not path.exists():
            raise SystemExit(f"Missing required source or tool: {path}")
    screen = extend_for_camera(clean_source())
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
    rendered = Image.open(OUTPUT).convert("RGB")
    rendered.quantize(
        colors=64,
        method=Image.Quantize.MEDIANCUT,
        dither=Image.Dither.NONE,
    ).convert("RGBA").save(OUTPUT)
    write_canopies(Image.open(OUTPUT).convert("RGBA"))
    print(
        f"Built {MAP_TILES[0]}x{MAP_TILES[1]} Tiled screen "
        f"with {len(set(gids))} unique tiles"
    )


if __name__ == "__main__":
    main()
