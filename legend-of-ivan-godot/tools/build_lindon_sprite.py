#!/usr/bin/env python3

from pathlib import Path
from statistics import median_low

from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "art-source" / "mira17-v4-sprites.png"
ASSETS = ROOT / "assets"
CELL = 5
FRAME = (24, 32)
LINDON_EDGES = (0, 132, 261, 385, 512, 636, 763, 886, 1024)
PROPS = {
    "mira17-dummy": (0, 270, 300, 674),
    "mira17-dummy-beaten": (300, 270, 580, 674),
    "mira17-chest": (0, 680, 300, 980),
    "mira17-chest-open": (300, 680, 580, 980),
}


def keep_pixel(color: tuple[int, int, int]) -> bool:
    r, g, b = color
    return not (r - g > 38 and b - g > 45 and r >= b * .8 and b >= r * .55)


def pixel_data(image: Image.Image):
    if hasattr(image, "get_flattened_data"):
        return image.get_flattened_data()
    return image.getdata()


def extract(source: Image.Image, box: tuple[int, int, int, int]) -> Image.Image:
    region = source.crop(box)
    pixels = region.load()
    keyed = Image.new("RGBA", region.size)
    keyed.putdata([(*rgb, 255) if keep_pixel(rgb) else (0, 0, 0, 0)
                   for rgb in pixel_data(region)])
    left, top, right, bottom = keyed.getbbox()
    width = (right - left + CELL - 1) // CELL
    height = (bottom - top + CELL - 1) // CELL
    native = Image.new("RGBA", (width, height))
    for y in range(height):
        for x in range(width):
            # Anchor the approximately five-pixel source grid per silhouette.
            cell = [pixels[sx, sy]
                    for sy in range(top + y * CELL, min(region.height, top + (y + 1) * CELL))
                    for sx in range(left + x * CELL, min(region.width, left + (x + 1) * CELL))]
            ink = [rgb for rgb in cell if keep_pixel(rgb)]
            if len(ink) * 2 >= len(cell):
                native.putpixel((x, y), (*map(median_low, zip(*ink)), 255))
    return native.crop(native.getbbox())


def at_height(image: Image.Image, height: int) -> Image.Image:
    return image.resize((round(image.width * height / image.height), height), Image.Resampling.NEAREST)


def remove_specks(image: Image.Image) -> None:
    alpha = image.getchannel("A")
    for y in range(image.height):
        for x in range(image.width):
            if alpha.getpixel((x, y)) and not any(
                alpha.getpixel((nx, ny))
                for ny in range(max(0, y - 1), min(image.height, y + 2))
                for nx in range(max(0, x - 1), min(image.width, x + 2))
                if (nx, ny) != (x, y)
            ):
                image.putpixel((x, y), (0, 0, 0, 0))


def apply_palette(images: list[Image.Image]) -> None:
    samples = [rgb[:3] for image in images for rgb in pixel_data(image) if rgb[3]]
    swatches = Image.new("RGB", (len(samples), 1))
    swatches.putdata(samples)
    palette = swatches.quantize(colors=32, dither=Image.Dither.NONE)
    background = Image.open(ASSETS / "mira17-tiled-screen.png").convert("RGB")
    shared = [rgb for _, rgb in background.getcolors(64)]
    colors = palette.getpalette()[:96]
    for i in range(0, len(colors), 3):
        rgb = colors[i:i + 3]
        match = min(shared, key=lambda c: sum((a - b) ** 2 for a, b in zip(rgb, c)))
        if sum((a - b) ** 2 for a, b in zip(rgb, match)) <= 18 ** 2:
            colors[i:i + 3] = match
    palette.putpalette(colors)
    for image in images:
        mapped = image.convert("RGB").quantize(palette=palette, dither=Image.Dither.NONE).convert("RGB")
        image.putdata([(*rgb, 255) if alpha else (0, 0, 0, 0)
                       for rgb, alpha in zip(pixel_data(mapped), pixel_data(image.getchannel("A")))])


def main() -> None:
    source = Image.open(SOURCE).convert("RGB")
    frames = [at_height(extract(source, (left, 0, right, 260)), 30)
              for left, right in zip(LINDON_EDGES, LINDON_EDGES[1:])]
    frames[6:8] = [frame.transpose(Image.Transpose.FLIP_LEFT_RIGHT) for frame in frames[4:6]]
    props = {
        name: at_height(extract(source, box), height)
        for (name, box), height in zip(PROPS.items(), (38, 38, 22, 28))
    }
    remove_specks(props["mira17-dummy-beaten"])
    apply_palette(frames + list(props.values()))

    sheet = Image.new("RGBA", (FRAME[0] * 8, FRAME[1]))
    for index, source_index in enumerate((0, 1, 4, 5, 6, 7, 2, 3)):
        frame = frames[source_index]
        sheet.alpha_composite(frame, (index * FRAME[0] + (FRAME[0] - frame.width) // 2, 1))
    sheet.save(ASSETS / "lindon-sheet.png")
    for name, image in props.items():
        image.save(ASSETS / f"{name}.png")
    print("Built eight Lindon frames and four courtyard prop states")


if __name__ == "__main__":
    main()
