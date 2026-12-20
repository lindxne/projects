#!/usr/bin/env python3

from pathlib import Path

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "assets" / "lindon-sheet.png"
FRAME = (24, 32)

OUTLINE = "#202331"
HAIR = "#332b31"
HAIR_LIGHT = "#69453a"
SKIN = "#d89468"
SKIN_LIGHT = "#efb27f"
JACKET = "#273b52"
JACKET_LIGHT = "#385c74"
SHIRT = "#e8e2cd"
PANTS = "#303445"
SHOES = "#33292b"


def rect(draw: ImageDraw.ImageDraw, box: tuple[int, int, int, int], color: str) -> None:
    draw.rectangle(box, fill=color)


def polygon(draw: ImageDraw.ImageDraw, points: list[tuple[int, int]], color: str) -> None:
    draw.polygon(points, fill=color)


def draw_down(draw: ImageDraw.ImageDraw, step: int) -> None:
    polygon(draw, [(8, 3), (10, 1), (15, 2), (18, 5), (17, 10), (15, 12), (9, 12), (6, 9), (6, 5)], OUTLINE)
    polygon(draw, [(8, 5), (10, 3), (16, 4), (16, 10), (14, 12), (9, 11), (7, 8)], SKIN)
    rect(draw, (9, 4, 16, 6), HAIR)
    rect(draw, (7, 5, 9, 9), HAIR)
    rect(draw, (10, 3, 14, 4), HAIR_LIGHT)
    rect(draw, (9, 8, 10, 9), OUTLINE)
    rect(draw, (14, 8, 15, 9), OUTLINE)
    rect(draw, (11, 11, 13, 13), SKIN)

    polygon(draw, [(7, 13), (10, 12), (14, 12), (18, 14), (17, 23), (14, 24), (9, 24), (6, 22)], OUTLINE)
    polygon(draw, [(8, 14), (11, 13), (14, 13), (17, 15), (16, 22), (9, 22), (7, 21)], JACKET)
    rect(draw, (10, 15, 14, 20), SHIRT)
    rect(draw, (8, 16, 9, 20), JACKET_LIGHT)
    rect(draw, (15, 16, 16, 20), JACKET_LIGHT)
    rect(draw, (5, 15 + step, 7, 21 + step), OUTLINE)
    rect(draw, (6, 16 + step, 7, 21 + step), JACKET)
    rect(draw, (5, 22 + step, 7, 24 + step), SKIN_LIGHT)
    rect(draw, (17, 15 - step, 19, 21 - step), OUTLINE)
    rect(draw, (17, 16 - step, 18, 21 - step), JACKET)
    rect(draw, (17, 22 - step, 19, 24 - step), SKIN_LIGHT)

    left_shift = -1 if step else 0
    right_shift = 1 if step else 0
    rect(draw, (8 + left_shift, 23, 11 + left_shift, 29), PANTS)
    rect(draw, (13 + right_shift, 23, 16 + right_shift, 29), PANTS)
    rect(draw, (7 + left_shift, 29, 11 + left_shift, 31), SHOES)
    rect(draw, (13 + right_shift, 29, 17 + right_shift, 31), SHOES)


def draw_side(draw: ImageDraw.ImageDraw, step: int, right: bool) -> None:
    flip = -1 if right else 1

    def px(x: int) -> int:
        return 23 - x if right else x

    head = [(px(x), y) for x, y in [(7, 4), (10, 2), (15, 3), (17, 6), (16, 11), (13, 13), (8, 11), (6, 8)]]
    polygon(draw, head, OUTLINE)
    face = [(px(x), y) for x, y in [(8, 5), (11, 4), (16, 6), (16, 10), (13, 12), (8, 10)]]
    polygon(draw, face, SKIN)
    rect(draw, (min(px(7), px(11)), 4, max(px(7), px(11)), 7), HAIR)
    rect(draw, (min(px(9), px(15)), 3, max(px(9), px(15)), 5), HAIR)
    rect(draw, (min(px(8), px(10)), 4, max(px(8), px(10)), 5), HAIR_LIGHT)
    eye_x = px(15)
    rect(draw, (eye_x, 8, eye_x, 9), OUTLINE)
    nose_x = px(17)
    rect(draw, (nose_x, 9, nose_x, 10), SKIN_LIGHT)
    rect(draw, (px(12), 12, px(12), 13), SKIN)

    body = [(px(x), y) for x, y in [(8, 13), (14, 12), (17, 15), (16, 23), (9, 24), (6, 21)]]
    polygon(draw, body, OUTLINE)
    jacket = [(px(x), y) for x, y in [(9, 14), (14, 13), (16, 15), (15, 22), (9, 22), (7, 20)]]
    polygon(draw, jacket, JACKET)
    rect(draw, (min(px(13), px(15)), 15, max(px(13), px(15)), 20), SHIRT)
    arm_x = px(16)
    rect(draw, (arm_x, 16 + step, arm_x, 23 + step), JACKET_LIGHT)
    hand_x = px(17)
    rect(draw, (hand_x, 22 + step, hand_x, 24 + step), SKIN_LIGHT)

    lead = px(14 + step)
    back = px(9 - step)
    rect(draw, (min(lead, lead + flip * 2), 23, max(lead, lead + flip * 2), 29), PANTS)
    rect(draw, (min(back, back + flip * 2), 23, max(back, back + flip * 2), 29), PANTS)
    rect(draw, (min(lead, lead + flip * 3), 29, max(lead, lead + flip * 3), 31), SHOES)
    rect(draw, (min(back, back + flip * 3), 29, max(back, back + flip * 3), 31), SHOES)


def draw_up(draw: ImageDraw.ImageDraw, step: int) -> None:
    polygon(draw, [(7, 5), (10, 2), (15, 2), (18, 5), (17, 11), (14, 13), (9, 12), (6, 9)], OUTLINE)
    polygon(draw, [(8, 5), (10, 3), (16, 4), (16, 10), (14, 12), (9, 11), (7, 8)], HAIR)
    rect(draw, (9, 3, 14, 4), HAIR_LIGHT)
    rect(draw, (7, 8, 9, 11), HAIR_LIGHT)
    rect(draw, (14, 9, 16, 11), HAIR)
    rect(draw, (11, 12, 13, 13), SKIN)

    polygon(draw, [(7, 14), (10, 12), (15, 13), (18, 15), (17, 23), (14, 24), (9, 24), (6, 22)], OUTLINE)
    polygon(draw, [(8, 15), (11, 13), (14, 14), (17, 16), (16, 22), (9, 22), (7, 21)], JACKET)
    rect(draw, (11, 14, 13, 21), JACKET_LIGHT)
    rect(draw, (5, 16 + step, 7, 23 + step), JACKET)
    rect(draw, (17, 16 - step, 19, 23 - step), JACKET)
    rect(draw, (5, 23 + step, 7, 24 + step), SKIN)
    rect(draw, (17, 23 - step, 19, 24 - step), SKIN)
    left_shift = -1 if step else 0
    right_shift = 1 if step else 0
    rect(draw, (8 + left_shift, 23, 11 + left_shift, 29), PANTS)
    rect(draw, (13 + right_shift, 23, 16 + right_shift, 29), PANTS)
    rect(draw, (7 + left_shift, 29, 11 + left_shift, 31), SHOES)
    rect(draw, (13 + right_shift, 29, 17 + right_shift, 31), SHOES)


def main() -> None:
    sheet = Image.new("RGBA", (FRAME[0] * 8, FRAME[1]))
    drawers = [
        lambda draw: draw_down(draw, 0),
        lambda draw: draw_down(draw, 1),
        lambda draw: draw_side(draw, 0, True),
        lambda draw: draw_side(draw, 1, True),
        lambda draw: draw_side(draw, 0, False),
        lambda draw: draw_side(draw, 1, False),
        lambda draw: draw_up(draw, 0),
        lambda draw: draw_up(draw, 1),
    ]
    for index, painter in enumerate(drawers):
        frame = Image.new("RGBA", FRAME)
        painter(ImageDraw.Draw(frame))
        sheet.alpha_composite(frame, (index * FRAME[0], 0))
    sheet.save(OUTPUT)
    print(f"Built {OUTPUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
