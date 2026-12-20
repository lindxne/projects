#!/usr/bin/env python3

from __future__ import annotations

import math
import subprocess
from pathlib import Path
from xml.etree import ElementTree as ET

import numpy as np
from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "art-source" / "mira17-original-wide-concept.png"
ATLAS = ROOT / "assets" / "mira17-approved-tiles.png"
OUTPUT = ROOT / "assets" / "mira17-tiled-screen.png"
MAP = ROOT / "maps" / "mira17-screen.tmx"
TILED = Path("/home/ubuntu/tools/tiled/Tiled-1.12.2.AppImage")

TILE = 16
NATIVE_SIZE = (512, 256)
MAP_SIZE = (816, 432)
MAP_TILES = (MAP_SIZE[0] // TILE, MAP_SIZE[1] // TILE)
DOOR = (346, 219)
ATLAS_COLUMNS = 16


def clean_source() -> Image.Image:
    source = Image.open(SOURCE).convert("RGB")
    native = source.resize(NATIVE_SIZE, Image.Resampling.NEAREST)
    clean = native.quantize(
        colors=64,
        method=Image.Quantize.MEDIANCUT,
        dither=Image.Dither.NONE,
    ).convert("RGB")
    pixels = np.array(clean).astype(float)
    source = pixels[162:199, 282:304].copy()
    target = pixels[162:199, 258:280].copy()
    for y in range(source.shape[0]):
        for x in range(source.shape[1]):
            edge_distance = min(
                x,
                y,
                source.shape[1] - 1 - x,
                source.shape[0] - 1 - y,
            )
            amount = min(1.0, (edge_distance + 1) / 4.0)
            target[y, x] = source[y, x] * amount + target[y, x] * (1.0 - amount)
    pixels[162:199, 258:280] = target
    repaired = Image.fromarray(np.uint8(np.clip(pixels, 0, 255)))
    return repaired.quantize(
        colors=64,
        method=Image.Quantize.MEDIANCUT,
        dither=Image.Dither.NONE,
    ).convert("RGBA")


def extend_for_camera(native: Image.Image) -> Image.Image:
    base = Image.new("RGBA", (528, 304))
    base.alpha_composite(native, (16, 16))
    base.alpha_composite(native.crop((0, 0, 16, 256)), (0, 16))
    base.alpha_composite(native.crop((0, 0, 512, 16)), (16, 0))
    base.alpha_composite(native.crop((0, 0, 16, 16)), (0, 0))
    bottom = native.crop((0, 240, 512, 256))
    base.alpha_composite(bottom, (16, 272))
    base.alpha_composite(bottom, (16, 288))
    left_bottom = native.crop((0, 240, 16, 256))
    base.alpha_composite(left_bottom, (0, 272))
    base.alpha_composite(left_bottom, (0, 288))

    canvas = Image.new("RGBA", (528, MAP_SIZE[1]))
    canvas.alpha_composite(base, (0, 64))
    top_strip = base.crop((0, 0, 528, 16))
    for y in range(0, 64, 16):
        canvas.alpha_composite(top_strip, (0, y))
    lower = base.crop((0, 240, 528, 304))
    canvas.alpha_composite(lower.transpose(Image.Transpose.FLIP_TOP_BOTTOM), (0, 368))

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
    property_node(properties, "art_direction", "approved-close-apartment")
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
        y="179",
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
        y="179",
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
    print(
        f"Built {MAP_TILES[0]}x{MAP_TILES[1]} Tiled screen "
        f"with {len(set(gids))} unique tiles"
    )


if __name__ == "__main__":
    main()
