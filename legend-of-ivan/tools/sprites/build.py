#!/usr/bin/env python3
"""Character sprites for Legend of Ivan, drawn pixel by pixel with pixelstudio (MIT, Gamezxz).

Outputs (1x masters) into ../../sprites/:
  ivan.png      16x24 cells, rows down/up/right, columns stand + 4 walk frames
  villagers.png 16x24 cells, columns = 8 villagers + old man, rows = stand / breathe
  enemies.png   16x16 cells, rows slime/goblin/archer, 2 frames each
  boss.png      32x32 cells, 2 frames
Each cell is drawn without an outline, then tools/sprites/codixel_pass.js (codixel, MIT) adds rim light
and a selective outline: lit on the top-left edges, shade on the rest.
Run: python3 tools/sprites/build.py [--preview DIR]   (needs node)
"""
import json, os, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from pixelstudio import Sprite
from PIL import Image

OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "sprites")
PREVIEW = sys.argv[sys.argv.index("--preview") + 1] if "--preview" in sys.argv else None

OUT = "#2a1a24"
SKIN = ["#d98c6a", "#f6c79a", "#ffe2c0"]      # shade / base / light
BLUSH = "#ee9c8c"
EYE = "#2a1a24"
EYE_HI = "#ffffff"
SHOE = ["#9aa0b4", "#f4f4f8"]

def person_pal(hair, shirt, pants):
    return {"hair": hair, "shirt": shirt, "pants": pants}

IVAN = person_pal(["#5a2e1a", "#8a4a24", "#b86e36"], ["#24489a", "#3c6cd0", "#6c9cf0"], ["#232a4a", "#34406e"])

# walk: (body_bob, left_foot_lift, right_foot_lift)
WALK = [(0, 0, 0), (0, 1, 0), (-1, 0, 0), (0, 0, 1), (-1, 0, 0)]   # stand + 4 walk


def legs_front(s, p, y, ll, rl):
    pants = p["pants"]
    s.rect(5, 19 + y, 7, 21 + y - ll, pants[1])
    s.rect(8, 19 + y, 10, 21 + y - rl, pants[1])
    s.px(7, 19 + y, pants[0]); s.px(8, 19 + y, pants[0])
    s.rect(5, 22 + y - ll, 7, 22 + y - ll, SHOE[1])
    s.rect(8, 22 + y - rl, 10, 22 + y - rl, SHOE[1])
    s.px(5, 22 + y - ll, SHOE[0]); s.px(10, 22 + y - rl, SHOE[0])


def torso_front(s, p, y, back=False, arm_l=0, arm_r=0):
    sh = p["shirt"]
    s.rect(4, 12 + y, 11, 18 + y, sh[1])
    s.rect(4, 17 + y, 11, 18 + y, sh[0])
    s.rect(5, 12 + y, 10, 12 + y, sh[2])
    # arms with hands
    s.rect(3, 13 + y + arm_l, 3, 16 + y + arm_l, sh[0])
    s.rect(12, 13 + y + arm_r, 12, 16 + y + arm_r, sh[0])
    s.px(3, 17 + y + arm_l, SKIN[1]); s.px(12, 17 + y + arm_r, SKIN[1])
    if not back:
        s.px(6, 13 + y, SHOE[1]); s.px(6, 14 + y, SHOE[1])
        s.px(9, 13 + y, SHOE[1]); s.px(9, 14 + y, SHOE[1])
        s.rect(6, 16 + y, 9, 16 + y, sh[0])
    else:
        s.rect(5, 12 + y, 10, 13 + y, sh[0])
        s.rect(6, 12 + y, 9, 12 + y, sh[2])


def head_front(s, p, y, back=False, old=False):
    hair = p["hair"]
    s.ellipse(2, 1 + y, 13, 12 + y, hair[1])
    if back:
        s.ellipse(4, 2 + y, 11, 6 + y, hair[2], only=hair[1])
        s.rect(3, 9 + y, 12, 11 + y, hair[0], only=hair[1])
        s.px(8, 4 + y, hair[0])
        return
    # face
    s.rect(4, 6 + y, 11, 11 + y, SKIN[1])
    s.px(4, 11 + y, hair[1]); s.px(11, 11 + y, hair[1])
    s.rect(4, 11 + y, 11, 11 + y, SKIN[0], only=SKIN[1])
    # fringe: jagged bangs
    for x, d in ((4, 2), (5, 1), (6, 2), (7, 0), (8, 1), (9, 2), (10, 1), (11, 2)):
        s.rect(x, 5 + y, x, 5 + y + d, hair[1])
    s.ellipse(4, 2 + y, 10, 4 + y, hair[2], only=hair[1])
    # eyes 2px tall, placed low; white catchlight
    for ex in (5, 10):
        s.rect(ex, 8 + y, ex, 9 + y, EYE)
        s.px(ex, 8 + y, EYE_HI)
    s.px(5, 10 + y, BLUSH); s.px(10, 10 + y, BLUSH)
    if old:
        s.rect(5, 10 + y, 10, 12 + y, hair[2])
        s.rect(6, 13 + y, 9, 13 + y, hair[1])
        s.rect(6, 10 + y, 9, 10 + y, hair[1])


def draw_down(s, p, f, back=False, old=False):
    y, ll, rl = WALK[f]
    legs_front(s, p, y, ll, rl)
    swing = (ll - rl)
    torso_front(s, p, y, back, arm_l=-swing if not back else swing, arm_r=swing if not back else -swing)
    head_front(s, p, y, back, old)
    s.codixel = person_spec(p)


def draw_side(s, p, f):
    """faces right"""
    y = WALK[f][0]
    stride = [0, 2, 0, -2, 0][f]
    pants, sh, hair = p["pants"], p["shirt"], p["hair"]
    # far leg then near leg
    s.rect(6 - stride, 19 + y, 8 - stride, 21 + y, pants[0])
    s.rect(6 - stride, 22 + y, 8 - stride, 22 + y, SHOE[0])
    s.rect(7 + stride, 19 + y, 9 + stride, 21 + y, pants[1])
    s.rect(7 + stride, 22 + y, 10 + stride, 22 + y, SHOE[1])
    # body
    s.rect(5, 12 + y, 10, 18 + y, sh[1])
    s.rect(5, 17 + y, 10, 18 + y, sh[0])
    s.rect(5, 12 + y, 6, 14 + y, sh[0])           # hood on the back
    # head
    s.ellipse(2, 1 + y, 13, 12 + y, hair[1])
    s.rect(7, 6 + y, 12, 11 + y, SKIN[1])
    s.px(12, 11 + y, hair[1])
    s.rect(7, 11 + y, 11, 11 + y, SKIN[0])
    for x, d in ((8, 1), (9, 2), (10, 1), (11, 2), (12, 1)):
        s.rect(x, 5 + y, x, 5 + y + d, hair[1])
    s.px(13, 8 + y, SKIN[1])                       # nose
    s.ellipse(4, 2 + y, 10, 4 + y, hair[2], only=hair[1])
    s.rect(7, 8 + y, 7, 9 + y, SKIN[0])            # ear
    s.rect(11, 8 + y, 11, 9 + y, EYE)
    s.px(11, 8 + y, EYE_HI)
    s.px(11, 10 + y, BLUSH)
    # near arm swings opposite to near leg
    ax = 8 - stride // 2
    s.rect(ax, 13 + y, ax, 16 + y, sh[0])
    s.px(ax, 17 + y, SKIN[1])
    s.codixel = person_spec(p)


def frame_sheet(cells, w, h):
    rows = len(cells)
    cols = max(len(r) for r in cells)
    sheet = Image.new("RGBA", (cols * w, rows * h), (0, 0, 0, 0))
    for r, row in enumerate(cells):
        for c, im in enumerate(row):
            sheet.paste(im, (c * w, r * h))
    return sheet


def person_spec(p):
    return {"ramps": [p["hair"], p["shirt"], SKIN, p["pants"]], "lit": "#6a3a3a", "shade": OUT}


def _rgb(c):
    c = c.lstrip("#")
    return [int(c[i:i + 2], 16) for i in (0, 2, 4)]


def cell(w, h, fn, *a):
    s = Sprite(w, h)
    fn(s, *a)
    spec = s.codixel
    spec = {"ramps": [[_rgb(c) for c in r] for r in spec["ramps"]], "lit": _rgb(spec["lit"]), "shade": _rgb(spec["shade"])}
    with tempfile.TemporaryDirectory() as d:
        raw, out = os.path.join(d, "raw.png"), os.path.join(d, "out.png")
        s.composite(1).save(raw)
        subprocess.run(["node", os.path.join(HERE, "codixel_pass.js"), raw, out, json.dumps(spec)], check=True)
        return Image.open(out).convert("RGBA")


def build_ivan():
    rows = [
        [cell(16, 24, draw_down, IVAN, f) for f in range(5)],
        [cell(16, 24, draw_down, IVAN, f, True) for f in range(5)],
        [cell(16, 24, draw_side, IVAN, f) for f in range(5)],
    ]
    return frame_sheet(rows, 16, 24)


VILLAGERS = [
    person_pal(["#1a1418", "#302428", "#4a3a3c"], ["#a42c34", "#d84850", "#f07c74"], ["#28283c", "#3a3a54"]),
    person_pal(["#b07c24", "#e0b444", "#f8dc7c"], ["#2c7c44", "#40a85c", "#74d080"], ["#4a3a2c", "#665040"]),
    person_pal(["#7a2c14", "#b44a22", "#e07a3c"], ["#a8781c", "#dca43a", "#f4cc6c"], ["#36363c", "#4c4c54"]),
    person_pal(["#5c5c64", "#8a8a94", "#b8b8c0"], ["#6a3c8c", "#9058b8", "#b888dc"], ["#28283c", "#3a3a54"]),
    person_pal(["#40220e", "#643818", "#8c5428"], ["#202024", "#34343c", "#54545c"], ["#4a3a2c", "#665040"]),
    person_pal(["#1a1418", "#302428", "#4a3a3c"], ["#c0c0c8", "#ececf0", "#ffffff"], ["#36363c", "#4c4c54"]),
    person_pal(["#b07c24", "#e0b444", "#f8dc7c"], ["#a42c34", "#d84850", "#f07c74"], ["#232a4a", "#34406e"]),
    person_pal(["#7a2c14", "#b44a22", "#e07a3c"], ["#2c7c44", "#40a85c", "#74d080"], ["#28283c", "#3a3a54"]),
]
OLD_MAN = person_pal(["#a8a8b0", "#dcdce0", "#ffffff"], ["#6c4420", "#8c5a2c", "#b07a44"], ["#4a3020", "#6c4430"])


def build_villagers():
    cols = []
    for p in VILLAGERS:
        cols.append([cell(16, 24, draw_down, p, 0), cell(16, 24, draw_down, p, 2)])
    cols.append([cell(16, 24, draw_down, OLD_MAN, 0, False, True), cell(16, 24, draw_down, OLD_MAN, 2, False, True)])
    rows = [[c[0] for c in cols], [c[1] for c in cols]]
    return frame_sheet(rows, 16, 24)


def draw_slime(s, f):
    G = ["#1f7a3c", "#3cb85a", "#8ae88c"]
    sq = f
    s.ellipse(1, 4 + sq, 14, 14, G[1])
    s.rect(1, 12, 14, 14, G[0], only=G[1])
    s.ellipse(3, 5 + sq, 8, 8 + sq, G[2], only=G[1])
    s.px(3, 6 + sq, "#ffffff")
    for ex in (6, 10):
        s.rect(ex, 8 + sq, ex, 10 + sq, OUT)
        s.px(ex, 8 + sq, "#ffffff")
    s.codixel = {"ramps": [G], "lit": "#2c6a34", "shade": "#123c22"}


def draw_goblin(s, f):
    S = ["#5c7c22", "#8cb43a", "#b8dc60"]
    T = ["#5a3418", "#8c5428"]
    y = f
    s.rect(4, 11 + y, 11, 13, T[1])
    s.rect(4, 13, 11, 13, T[0])
    s.rect(5, 14, 6, 14, S[0]); s.rect(9, 14, 10, 14, S[0])
    s.ellipse(3, 2 + y, 12, 11 + y, S[1])
    s.rect(1, 5 + y, 3, 6 + y, S[1]); s.rect(12, 5 + y, 14, 6 + y, S[1])  # ears
    s.ellipse(5, 3 + y, 9, 5 + y, S[2], only=S[1])
    s.rect(3, 9 + y, 12, 10 + y, S[0], only=S[1])
    for ex in (5, 10):
        s.rect(ex, 6 + y, ex, 7 + y, "#e83030")
    s.rect(6, 9 + y, 9, 9 + y, OUT)
    s.px(7, 10 + y, "#ffffff"); s.px(9, 10 + y, "#ffffff")
    s.codixel = {"ramps": [S, T], "lit": "#4a5a1c", "shade": "#24180c"}


def draw_archer(s, f):
    B = ["#a89c84", "#e6e0cc", "#ffffff"]
    y = f
    s.rect(6, 10 + y, 9, 13, B[1])
    for yy in (10, 12):
        s.rect(6, yy + y, 9, yy + y, B[0])
    s.rect(5, 14, 6, 14, B[1]); s.rect(9, 14, 10, 14, B[1])
    s.ellipse(3, 1 + y, 12, 9 + y, B[1])
    s.ellipse(4, 2 + y, 8, 4 + y, B[2], only=B[1])
    s.rect(5, 5 + y, 6, 6 + y, OUT); s.rect(9, 5 + y, 10, 6 + y, OUT)
    s.px(6, 5 + y, "#e85040"); s.px(9, 5 + y, "#e85040")
    s.rect(6, 8 + y, 9, 8 + y, B[0])
    # bow
    s.line(13, 4 + y, 14, 8 + y, "#8c5428"); s.line(14, 8 + y, 13, 12 + y, "#8c5428")
    s.line(13, 4 + y, 13, 12 + y, "#dcdce0")
    s.codixel = {"ramps": [B], "lit": "#6a6474", "shade": "#24202c"}


def build_enemies():
    rows = [[cell(16, 16, fn, f) for f in range(2)] for fn in (draw_slime, draw_goblin, draw_archer)]
    return frame_sheet(rows, 16, 16)


def draw_boss(s, f):
    P = ["#4c2070", "#8040b4", "#b47ce0"]
    sq = f
    s.ellipse(2, 9 + sq, 29, 30, P[1])
    s.ellipse(2, 20, 29, 30, P[0], only=P[1])
    s.ellipse(6, 11 + sq, 15, 17 + sq, P[2], only=P[1])
    s.px(8, 12 + sq, "#ffffff"); s.px(9, 12 + sq, "#ffffff")
    for ex in (11, 20):
        s.rect(ex - 2, 17 + sq, ex + 1, 20 + sq, "#ffffff")
        s.rect(ex - 1, 18 + sq, ex, 20 + sq, "#d02020")
        s.line(ex - 3, 15 + sq, ex + 1, 16 + sq, OUT) if ex < 16 else s.line(ex - 2, 16 + sq, ex + 2, 15 + sq, OUT)
    for x in range(11, 21):
        s.px(x, 24 + sq + (x % 2), OUT)
    s.px(13, 25 + sq, "#ffffff"); s.px(18, 25 + sq, "#ffffff")
    # crown
    G = ["#b07810", "#f0c030", "#fff08c"]
    top = 2 + sq
    s.rect(8, top + 4, 23, top + 7, G[1])
    s.rect(8, top + 7, 23, top + 7, G[0])
    for sx in (8, 15, 22):
        s.rect(sx, top + 1, sx + 1, top + 4, G[1])
        s.px(sx, top, G[2])
    s.rect(15, top + 5, 16, top + 6, "#e02850")
    s.px(10, top + 5, G[2]); s.px(20, top + 5, "#40a0ff")
    s.codixel = {"ramps": [P, G], "lit": "#5a2c7c", "shade": "#1c0c28"}


def build_boss():
    return frame_sheet([[cell(32, 32, draw_boss, f) for f in range(2)]], 32, 32)


os.makedirs(OUT_DIR, exist_ok=True)
sheets = {"ivan": build_ivan(), "villagers": build_villagers(), "enemies": build_enemies(), "boss": build_boss()}
for name, im in sheets.items():
    im.save(os.path.join(OUT_DIR, name + ".png"))
    if PREVIEW:
        os.makedirs(PREVIEW, exist_ok=True)
        bg = Image.new("RGBA", im.size, (136, 204, 80, 255))
        Image.alpha_composite(bg, im).resize((im.width * 8, im.height * 8), Image.NEAREST).save(os.path.join(PREVIEW, name + "@8x.png"))
print("ok")
