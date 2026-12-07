extends Node
## All pixel art is generated here at startup.

const T := 16
const ATLAS_COLS := 16

var tiles_texture: ImageTexture
var player_frames := {}
var npc_textures: Array = []
var old_man_texture: ImageTexture
var enemy_frames := {}
var boss_frames: Array = []
var sword_texture: ImageTexture
var arrow_texture: ImageTexture
var fireball_texture: ImageTexture
var heart_full: ImageTexture
var heart_half: ImageTexture
var heart_empty: ImageTexture
var coin_tex: ImageTexture
var key_tex: ImageTexture
var container_tex: ImageTexture
var puff_frames: Array = []
var swing_arc: ImageTexture
var shadow_tex: ImageTexture

var _img: Image
var _ox := 0
var _oy := 0
var _rng := RandomNumberGenerator.new()

const PLAYER_DOWN := [
	"................",
	"................",
	".....KKKKKK.....",
	"....KHHhHHHK....",
	"...KHHhHHHHHK...",
	"..KHHHHHHHHHHK..",
	"..KHHSSSSSSHHK..",
	"..KHSSSSSSSSHK..",
	"..KSSWKSSKWSSK..",
	"..KSSWKSSKWSSK..",
	"..KsSSSSSSSSsK..",
	"...KsSSrrSSsK...",
	"....KKSSSSKK....",
	"...KBBKKKKBBK...",
	"..KSBBBbbBBBSK..",
	"..KSBBBBBBBBSK..",
	"..KsKBBBBBBKsK..",
	"...KKbbbbbbKK...",
	"....KJJJJJJK....",
]
const LEGS_DOWN_A := ["....KJJKKJJK....", "....KJJKKWWK....", "....KWWK.KK....."]
const LEGS_DOWN_B := ["....KJJKKJJK....", "....KWWKKJJK....", ".....KK.KWWK...."]
const PLAYER_UP := [
	"................",
	"................",
	".....KKKKKK.....",
	"....KHHhHHHK....",
	"...KHHhHHHHHK...",
	"..KHHHHHHHHHHK..",
	"..KHHHHHhHHHHK..",
	"..KHHHHHHHHHHK..",
	"..KHHHHHHHHHHK..",
	"..KHHHHHHHHHHK..",
	"..KsHHHHHHHHsK..",
	"...KHHHHHHHHK...",
	"....KKHHHHKK....",
	"...KBBKKKKBBK...",
	"..KSBBBBBBBBSK..",
	"..KSBBBbbBBBSK..",
	"..KsKBBBBBBKsK..",
	"...KKbbbbbbKK...",
	"....KJJJJJJK....",
]
const PLAYER_SIDE := [
	"................",
	"................",
	"....KKKKKK......",
	"...KHHhHHHK.....",
	"..KHHhHHHHHK....",
	"..KHHHHHHHHHK...",
	"..KHHHHSSSSSK...",
	"..KHHHSSSSSSK...",
	"..KHHSSSSWKSK...",
	"..KHHSSSSWKSK...",
	"..KHsSSSSSSSK...",
	"...KsSSSSSrK....",
	"....KKSSSSK.....",
	"....KBBBBK......",
	"...KBBBBbSK.....",
	"...KBBBBbSK.....",
	"...KBBBBsK......",
	"....KbbbbK......",
	"....KJJJJK......",
]
const LEGS_SIDE_A := ["....KJJJJK......", "...KJJKKJJK.....", "...KWWK.KWWK...."]
const LEGS_SIDE_B := ["....KJJJJK......", "....KJJJJK......", "....KWWWWK......"]

const SLIME := [
	"................",
	"................",
	"................",
	"................",
	"................",
	"......KKKK......",
	"....KKGGGGKK....",
	"...KGGGGGGGGK...",
	"..KGGWKGGWKGGK..",
	"..KGGWKGGWKGGK..",
	".KGGGGGGGGGGGGK.",
	".KGLGGGGGGGGGGK.",
	".KgGGGGGGGGGGgK.",
	"..KggggggggggK..",
	"...KKKKKKKKKK...",
	"................",
]
const GOBLIN := [
	"................",
	".....KKKKKK.....",
	"..K.KOOOOOOK.K..",
	"..KKOOOOOOOOKK..",
	"...KORKOOKROK...",
	"...KOOOOOOOOK...",
	"....KOKKKKOK....",
	".....KOOOOK.....",
	"....KTTTTTTK....",
	"...KOTTTTTTOK...",
	"...KOTTTTTTOK...",
	"....KTTTTTTK....",
	"....KTTKKTTK....",
	"....KOOK.KOOK...",
	"....KKK...KKK...",
	"................",
]
const SKELETON := [
	"................",
	".....KKKKKK.....",
	"....KXXXXXXK....",
	"....KXKXXKXK....",
	"....KXKXXKXK....",
	"....KXXXXXXK....",
	".....KXKKXK.....",
	"......KXXK......",
	"....KKXXXXKK....",
	"...KX.KXXK.XK...",
	"...KX.KXXK.XKB..",
	"......KXXK...B..",
	".....KX..XK..B..",
	".....KX..XK.....",
	"....KXX..XXK....",
	"................",
]
const HEART := [
	".KK...KK.",
	"KRRK.KRRK",
	"KRWRKRRRK",
	"KRRRRRRRK",
	".KRRRRRK.",
	"..KRRRK..",
	"...KRK...",
	"....K....",
]
const COIN := [
	"..KKKK..",
	".KYYYYK.",
	"KYWYYyYK",
	"KYWYYyYK",
	"KYYYYyYK",
	"KYYYYyYK",
	".KyyyyK.",
	"..KKKK..",
]
const KEY := [
	"..KKK...",
	".KYYYK..",
	".KY.YK..",
	".KYYYK..",
	"..KYK...",
	"..KYYK..",
	"..KYK...",
	"..KYYK..",
	"..KKK...",
]
const SWORD := [
	".GGG.",
	"GLGLG",
	"GGLGG",
	"GLGLG",
	".GGG.",
	"..R..",
	".KDK.",
	".KDK.",
	".KDK.",
	".KDK.",
	".KKK.",
	"..K..",
	"..C..",
	"..C..",
]
const ARROW := [
	"F.....W.",
	"FBBBBBWW",
	"F.....W.",
]

func _ready() -> void:
	_build_tiles()
	_build_characters()
	_build_items()

# ---------------------------------------------------------------- helpers

func _c(r: int, g: int, b: int, a := 255) -> Color:
	return Color8(r, g, b, a)

func _p(x: int, y: int, c: Color) -> void:
	if x >= 0 and y >= 0 and x < T and y < T:
		_img.set_pixel(_ox + x, _oy + y, c)

func _rect(x: int, y: int, w: int, h: int, c: Color) -> void:
	for yy in range(y, y + h):
		for xx in range(x, x + w):
			_p(xx, yy, c)

func _fill(c: Color) -> void:
	_rect(0, 0, T, T, c)

func _speckle(c: Color, count: int) -> void:
	for i in count:
		_p(_rng.randi_range(0, T - 1), _rng.randi_range(0, T - 1), c)

func sprite(rows: Array, pal: Dictionary) -> ImageTexture:
	return ImageTexture.create_from_image(_sprite_image(rows, pal))

func _sprite_image(rows: Array, pal: Dictionary) -> Image:
	var h := rows.size()
	var w := 0
	for r in rows:
		w = maxi(w, String(r).length())
	var img := Image.create(w, h, false, Image.FORMAT_RGBA8)
	for y in h:
		var row: String = rows[y]
		for x in row.length():
			var ch := row[x]
			if pal.has(ch):
				img.set_pixel(x, y, pal[ch])
	return img

func _shifted(img: Image, dy: int) -> ImageTexture:
	var out := Image.create(img.get_width(), img.get_height(), false, Image.FORMAT_RGBA8)
	out.blit_rect(img, Rect2i(0, 0, img.get_width(), img.get_height() - absi(dy)), Vector2i(0, maxi(dy, 0)))
	return ImageTexture.create_from_image(out)

# ---------------------------------------------------------------- tiles
# Minish Cap-like look: bright grass, outlined terrain edges that depend on the
# 4 neighbours (mask bits: 1 = north same, 2 = east, 4 = south, 8 = west).

const TILE_DEFS := [
	["grass", 4], ["grass_shadow", 1], ["flowers", 2],
	["path", 16], ["road", 16], ["field", 16], ["sand", 16], ["water", 16], ["tree", 16],
	["roof", 16], ["wall", 8], ["door", 4],
	["bridge", 1], ["fence", 1], ["rail", 1], ["rock", 1],
	["dfloor", 1], ["dwall", 1], ["dwall_top", 1], ["locked", 1], ["cave", 1], ["exit", 1],
]
var tile_base := {}
var tile_total := 0
var _grass_img: Image

func tile(tile_name: String, v := 0) -> Vector2i:
	var i: int = tile_base[tile_name] + v
	return Vector2i(i % ATLAS_COLS, i / ATLAS_COLS)

func _build_tiles() -> void:
	for d in TILE_DEFS:
		tile_base[d[0]] = tile_total
		tile_total += d[1]
	var rows := int(ceil(float(tile_total) / ATLAS_COLS))
	_img = Image.create(ATLAS_COLS * T, rows * T, false, Image.FORMAT_RGBA8)
	var i := 0
	for d in TILE_DEFS:
		for v in d[1]:
			_ox = (i % ATLAS_COLS) * T
			_oy = int(i / ATLAS_COLS) * T
			_rng.seed = 1000 + i
			_draw_tile(d[0], v)
			if d[0] == "grass" and v == 0:
				_grass_img = _img.get_region(Rect2i(_ox, _oy, T, T))
			i += 1
	tiles_texture = ImageTexture.create_from_image(_img)

func _draw_tile(n: String, v: int) -> void:
	match n:
		"grass": _grass(v)
		"grass_shadow": _grass_shadow()
		"flowers": _flowers(v)
		"path", "road", "field", "sand": _lipped(n, v)
		"water": _water(v)
		"tree": _tree(v)
		"roof": _roof(v)
		"wall": _wall(v)
		"door": _door(v)
		"bridge": _bridge()
		"fence": _fence()
		"rail": _rail()
		"rock": _rock()
		"dfloor": _dfloor()
		"dwall": _dwall()
		"dwall_top": _dwall_top()
		"locked": _locked()
		"cave": _cave()
		"exit": _exit()

const G_BASE := Color8(136, 204, 80)
const G_DARK := Color8(96, 168, 56)
const G_DEEP := Color8(64, 136, 48)
const G_LIGHT := Color8(184, 228, 112)

func _px_at(x: int, y: int) -> Color:
	return _img.get_pixel(_ox + x, _oy + y)

func _grass_px(x: int, y: int) -> Color:
	return _grass_img.get_pixel(x, y) if _grass_img else G_BASE

func _tuft(x: int, y: int) -> void:
	for q in [[-2, -1], [-1, 0], [0, -2], [0, -1], [0, 0], [1, 0], [2, -1]]:
		_p(x + q[0], y + q[1], G_DEEP)
	_p(x, y - 3, G_DARK)
	_p(x - 1, y - 1, G_LIGHT)
	_p(x + 1, y - 1, G_LIGHT)

func _grass(v: int) -> void:
	_fill(G_BASE)
	_speckle(G_DARK, 10)
	_speckle(G_LIGHT, 5)
	var tufts: int = [2, 3, 1, 4][v]
	for i in tufts:
		_tuft(_rng.randi_range(2, 13), _rng.randi_range(4, 14))
	if v == 2:
		var x := _rng.randi_range(3, 11)
		var y := _rng.randi_range(4, 11)
		_rect(x, y, 3, 2, Color8(168, 160, 144))
		_rect(x, y + 2, 3, 1, Color8(112, 104, 96))
		_p(x, y, Color8(216, 212, 200))

func _grass_shadow() -> void:
	_grass(0)
	for y in 6:
		for x in T:
			if y < 4 + int((x * 5) % 7 < 3):
				_p(x, y, _px_at(x, y).darkened(0.28))

func _flowers(v: int) -> void:
	_grass(1)
	var petal: Color = Color8(252, 252, 252) if v == 0 else Color8(244, 96, 120)
	for i in 3:
		var x := _rng.randi_range(2, 13)
		var y := _rng.randi_range(2, 13)
		for q in [[0, -1], [-1, 0], [1, 0], [0, 1]]:
			_p(x + q[0], y + q[1], petal)
		_p(x, y, Color8(252, 208, 48))
		_p(x + 1, y + 2, G_DEEP)

func _wave(t: int, side: int) -> float:
	return 2.0 + (1.0 if ((t * 5 + side * 3) % 7) < 3 else 0.0)

## Signed distance into the tile from its "open" sides (negative = outside).
func _lip_field(x: int, y: int, mask: int, base := 0.0) -> float:
	var f := 99.0
	if mask & 1 == 0:
		f = minf(f, y - _wave(x, 0) + base)
	if mask & 4 == 0:
		f = minf(f, (T - 1 - y) - _wave(x, 2) + base)
	if mask & 8 == 0:
		f = minf(f, x - _wave(y, 3) + base)
	if mask & 2 == 0:
		f = minf(f, (T - 1 - x) - _wave(y, 1) + base)
	for c in [[1, 8, 6.0, 6.0], [1, 2, 9.0, 6.0], [4, 8, 6.0, 9.0], [4, 2, 9.0, 9.0]]:
		if mask & c[0] == 0 and mask & c[1] == 0:
			var cx: float = c[2]
			var cy: float = c[3]
			var inx := x < cx if cx < 8.0 else x > cx
			var iny := y < cy if cy < 8.0 else y > cy
			if inx and iny:
				f = minf(f, 4.0 + base - Vector2(x - cx, y - cy).length())
	return f

func _lipped(n: String, mask: int) -> void:
	var rim: Color
	var inner: Color
	match n:
		"path":
			_fill(Color8(228, 198, 136))
			_speckle(Color8(206, 172, 110), 18)
			_speckle(Color8(244, 222, 172), 6)
			for i in 2:
				var x := _rng.randi_range(3, 12)
				var y := _rng.randi_range(3, 12)
				_rect(x, y, 2, 1, Color8(172, 136, 88))
				_p(x, y - 1, Color8(248, 230, 186))
			rim = Color8(168, 128, 80)
			inner = Color8(210, 176, 114)
		"road":
			_fill(Color8(116, 112, 124))
			for r in 4:
				var off := (r % 2) * 2
				for x in range(-4 + off, T, 4):
					var y := r * 4
					_rect(x, y, 3, 3, Color8(176, 172, 180))
					_p(x, y, Color8(208, 204, 212))
					_p(x + 1, y, Color8(208, 204, 212))
					_p(x + 2, y + 2, Color8(144, 140, 152))
			rim = Color8(84, 80, 92)
			inner = Color8(132, 128, 140)
		"field":
			_fill(Color8(232, 196, 80))
			for x in range(0, T, 2):
				for y in T:
					if (y + x * 3) % 6 < 4:
						_p(x, y, Color8(204, 160, 56))
			for i in 10:
				_p(_rng.randi_range(0, 15), _rng.randi_range(0, 15), Color8(252, 232, 136))
			for y in [7, 15]:
				_rect(0, y, T, 1, Color8(172, 128, 44))
			rim = Color8(148, 112, 36)
			inner = Color8(212, 172, 64)
		"sand":
			_fill(Color8(242, 228, 176))
			_speckle(Color8(220, 200, 140), 20)
			_speckle(Color8(252, 244, 210), 8)
			rim = Color8(196, 168, 108)
			inner = Color8(230, 212, 156)
	for y in T:
		for x in T:
			var f := _lip_field(x, y, mask)
			if f < 0.0:
				_p(x, y, _grass_px(x, y))
			elif f < 1.0:
				_p(x, y, rim)
			elif f < 2.0:
				_p(x, y, inner)

func _water(mask: int) -> void:
	_fill(Color8(68, 136, 228))
	_speckle(Color8(52, 112, 204), 14)
	for i in 3:
		var x := _rng.randi_range(1, 11)
		var y := _rng.randi_range(3, 13)
		_rect(x, y, 3, 1, Color8(152, 204, 248))
		_p(x + 3, y - 1, Color8(152, 204, 248))
	for y in T:
		for x in T:
			var f := _lip_field(x, y, mask)
			if f < 0.0:
				_p(x, y, _grass_px(x, y))
			elif f < 1.0:
				_p(x, y, Color8(40, 84, 64))
			elif f < 2.0:
				_p(x, y, Color8(220, 240, 252))
			elif f < 3.0:
				_p(x, y, Color8(128, 188, 244))

# canopy clumps of a seamless forest tile, drawn top to bottom
const CLUMPS := [
	Vector2(0, -5), Vector2(8, -5), Vector2(16, -5),
	Vector2(4, 3), Vector2(12, 3),
	Vector2(0, 11), Vector2(8, 11), Vector2(16, 11),
	Vector2(4, 19), Vector2(12, 19),
]
const LEAF_OUT := Color8(24, 64, 32)
const LEAF_RIM := Color8(36, 100, 44)
const LEAF := Color8(64, 152, 56)
const LEAF_SHADE := Color8(44, 120, 48)
const LEAF_HI := Color8(124, 200, 80)

func _trunk(x0: int, y0: int, y1: int) -> void:
	for yy in range(y0, y1 + 1):
		_rect(x0, yy, 5, 1, Color8(56, 32, 24))
		_rect(x0 + 1, yy, 3, 1, Color8(144, 92, 52))
		_p(x0 + 3, yy, Color8(104, 64, 36))

func _tree(mask: int) -> void:
	for y in T:
		for x in T:
			_p(x, y, _grass_px(x, y).darkened(0.12 if mask != 0 else 0.0))
	var clumps: Array = []
	var r := 5.6
	if mask == 0:
		clumps = [Vector2(5, 4), Vector2(11, 4), Vector2(8, 2.5), Vector2(4.5, 7.5), Vector2(11.5, 7.5), Vector2(8, 8.5)]
		r = 4.2
		_shadow_ellipse(8, 14, 6, 2)
		_trunk(6, 10, 14)
	else:
		for c in CLUMPS:
			if mask & 1 == 0 and c.y < 3:
				continue
			if mask & 4 == 0 and c.y > 3:
				continue
			if mask & 8 == 0 and c.x < 4:
				continue
			if mask & 2 == 0 and c.x > 12:
				continue
			clumps.append(c)
		if mask & 4 == 0:
			for c in [Vector2(4, 6), Vector2(12, 6)]:
				if not (mask & 8 == 0 and c.x < 4) and not (mask & 2 == 0 and c.x > 12):
					clumps.append(c)
			_shadow_ellipse(8, 14, 6, 2)
			_trunk(6, 10, 14)
	var canopy := {}
	for y in T:
		for x in T:
			var best := -1
			for i in clumps.size():
				if Vector2(x + 0.5, y + 0.5).distance_to(clumps[i]) <= r:
					best = i
			if best < 0:
				continue
			if mask != 0 and _lip_field(x, y, mask | (4 if mask & 4 == 0 else 0), -1.0) < 0.0:
				continue
			canopy[Vector2i(x, y)] = best
	for c in canopy:
		var x: int = c.x
		var y: int = c.y
		var edge := false
		for d in [Vector2i(1, 0), Vector2i(-1, 0), Vector2i(0, 1), Vector2i(0, -1)]:
			var nb: Vector2i = c + d
			var inside := nb.x >= 0 and nb.y >= 0 and nb.x < T and nb.y < T
			if inside and not canopy.has(nb):
				edge = true
			elif not inside and mask == 0:
				edge = true
		var cl: Vector2 = clumps[canopy[c]]
		var loc := Vector2(x + 0.5, y + 0.5) - cl
		var col := LEAF
		if edge:
			col = LEAF_OUT
		elif loc.length() > r - 1.0:
			col = LEAF_RIM
		elif loc.x + loc.y < -3.0:
			col = LEAF_HI
		elif loc.x + loc.y > 2.5:
			col = LEAF_SHADE
		_p(x, y, col)

func _shadow_ellipse(cx: int, cy: int, rx: int, ry: int) -> void:
	for y in range(cy - ry, cy + ry + 1):
		for x in range(cx - rx, cx + rx + 1):
			var dx := float(x - cx) / rx
			var dy := float(y - cy) / maxf(ry, 1)
			if dx * dx + dy * dy <= 1.0 and x >= 0 and y >= 0 and x < T and y < T:
				_p(x, y, _px_at(x, y).darkened(0.35))

const ROOF := Color8(212, 92, 64)
const ROOF_DARK := Color8(160, 56, 44)
const ROOF_HI := Color8(240, 148, 108)
const OUTLINE := Color8(64, 28, 28)

func _roof(mask: int) -> void:
	_fill(ROOF)
	for band in 4:
		var y := band * 4
		_rect(0, y + 3, T, 1, ROOF_DARK)
		var off := (band % 2) * 4
		for x in range(off, T, 8):
			_rect(x, y, 1, 3, ROOF_DARK)
			_rect(x + 1, y, 3, 1, ROOF_HI)
	if mask & 1 == 0:
		_rect(0, 0, T, 1, OUTLINE)
		_rect(0, 1, T, 2, ROOF_HI)
		_rect(0, 3, T, 1, ROOF_DARK)
	if mask & 8 == 0:
		_rect(0, 0, 1, T, OUTLINE)
		_rect(1, 0, 1, T, ROOF_HI)
	if mask & 2 == 0:
		_rect(T - 1, 0, 1, T, OUTLINE)
		_rect(T - 2, 0, 1, T, ROOF_DARK)
	if mask & 4 == 0:
		_rect(0, T - 2, T, 1, ROOF_DARK)
		_rect(0, T - 1, T, 1, OUTLINE)

const WALL := Color8(246, 232, 192)
const WALL_SHADE := Color8(214, 194, 150)
const TIMBER := Color8(160, 108, 64)
const TIMBER_DARK := Color8(96, 60, 36)

func _wall_base(open: int) -> void:
	_fill(WALL)
	_speckle(WALL_SHADE, 8)
	_rect(0, 0, T, 1, Color8(96, 36, 32))
	_rect(0, 1, T, 2, WALL_SHADE)
	_rect(0, 12, T, 3, Color8(176, 160, 140))
	for x in range(0, T, 4):
		_p(x + (2 if x % 8 == 0 else 0), 13, Color8(140, 124, 108))
	_rect(0, 12, T, 1, Color8(132, 116, 100))
	_rect(0, 15, T, 1, Color8(80, 64, 56))
	if open & 1:
		_rect(0, 0, 1, T, TIMBER_DARK)
		_rect(1, 1, 2, 11, TIMBER)
	if open & 2:
		_rect(T - 1, 0, 1, T, TIMBER_DARK)
		_rect(T - 3, 1, 2, 11, TIMBER)

func _wall(v: int) -> void:
	_wall_base(v & 3)
	if v & 4:
		_rect(0, 6, T, 2, TIMBER)
		_rect(0, 8, T, 1, TIMBER_DARK)
		return
	_rect(4, 3, 8, 8, TIMBER_DARK)
	_rect(5, 4, 6, 6, Color8(88, 132, 208))
	_p(5, 4, Color8(184, 224, 252))
	_p(6, 4, Color8(184, 224, 252))
	_p(5, 5, Color8(184, 224, 252))
	_rect(8, 4, 1, 6, TIMBER_DARK)
	_rect(5, 7, 6, 1, TIMBER_DARK)
	_rect(3, 11, 10, 1, TIMBER)

func _door(v: int) -> void:
	_wall_base(v)
	_rect(4, 4, 8, 12, Color8(64, 36, 20))
	_rect(5, 5, 6, 11, Color8(156, 100, 52))
	_p(4, 4, WALL)
	_p(11, 4, WALL)
	_p(5, 5, Color8(64, 36, 20))
	_p(10, 5, Color8(64, 36, 20))
	_rect(7, 6, 1, 10, Color8(120, 72, 36))
	_p(9, 10, Color8(248, 208, 64))
	_rect(3, 15, 10, 1, Color8(120, 108, 96))

func _bridge() -> void:
	_fill(Color8(184, 128, 72))
	for x in range(0, T, 4):
		_rect(x, 0, 1, T, Color8(128, 84, 44))
		_rect(x + 1, 0, 1, T, Color8(212, 160, 100))
	_rect(0, 0, T, 2, Color8(96, 60, 32))
	_rect(0, 14, T, 2, Color8(96, 60, 32))
	_rect(0, 2, T, 1, Color8(60, 36, 20))
	_rect(0, 13, T, 1, Color8(60, 36, 20))

func _fence() -> void:
	_grass(0)
	for y in [5, 10]:
		_rect(0, y - 1, T, 1, Color8(72, 44, 24))
		_rect(0, y, T, 2, Color8(176, 120, 64))
		_rect(0, y + 2, T, 1, Color8(72, 44, 24))
	for x in [2, 12]:
		_rect(x - 1, 2, 4, 13, Color8(72, 44, 24))
		_rect(x, 3, 2, 11, Color8(196, 140, 80))
		_p(x, 3, Color8(232, 188, 128))

func _rail() -> void:
	_fill(Color8(172, 160, 144))
	_speckle(Color8(140, 128, 116), 26)
	_speckle(Color8(204, 196, 184), 10)
	for y in [1, 6, 11]:
		_rect(1, y, 14, 3, Color8(72, 44, 28))
		_rect(2, y, 12, 2, Color8(144, 96, 56))
	for x in [3, 11]:
		_rect(x, 0, 2, T, Color8(220, 220, 232))
		_rect(x + 2, 0, 1, T, Color8(84, 84, 96))
		_rect(x - 1, 0, 1, T, Color8(84, 84, 96))

func _dfloor() -> void:
	_fill(_c(72, 66, 86))
	var seam := _c(54, 48, 66)
	_rect(0, 7, T, 1, seam)
	_rect(0, 15, T, 1, seam)
	_rect(7, 0, 1, T, seam)
	_rect(15, 0, 1, T, seam)
	_speckle(_c(84, 78, 98), 10)

func _dwall() -> void:
	_fill(_c(98, 86, 112))
	var seam := _c(62, 54, 74)
	for y in [3, 7, 11]:
		_rect(0, y, T, 1, seam)
	for band in 4:
		var off := (band % 2) * 4
		for x in range(off, T, 8):
			_rect(x, band * 4, 1, 3, seam)
	_rect(0, 14, T, 2, _c(40, 34, 50))

func _dwall_top() -> void:
	_fill(_c(42, 36, 52))
	_speckle(_c(52, 46, 64), 14)

func _locked() -> void:
	_fill(_c(128, 88, 40))
	_rect(5, 0, 1, T, _c(90, 60, 28))
	_rect(10, 0, 1, T, _c(90, 60, 28))
	_rect(0, 2, T, 2, _c(80, 80, 92))
	_rect(0, 12, T, 2, _c(80, 80, 92))
	_rect(5, 6, 6, 5, _c(240, 200, 40))
	_rect(7, 7, 2, 3, _c(20, 10, 0))

func _cave() -> void:
	_rock()
	for y in range(4, T):
		for x in range(3, 13):
			if y >= 8 or Vector2(x + 0.5 - 8.0, y + 0.5 - 8.0).length() <= 5.0:
				_p(x, y, _c(14, 10, 16))

func _exit() -> void:
	_dfloor()
	for i in 4:
		_rect(2, i * 4, 12, 2, _c(160, 150, 172))
		_rect(2, i * 4 + 2, 12, 2, _c(96, 88, 110))

func _rock() -> void:
	_fill(_c(124, 112, 100))
	_speckle(_c(104, 94, 84), 20)
	_speckle(_c(146, 134, 120), 10)
	var crack := _c(84, 76, 68)
	var x := _rng.randi_range(3, 12)
	for y in range(2, 12):
		_p(x, y, crack)
		if _rng.randf() < 0.4:
			x += _rng.randi_range(-1, 1)
	_rect(0, 0, T, 1, _c(150, 138, 124))

# ---------------------------------------------------------------- characters

func _person(head: Array, legs: Array, pal: Dictionary) -> ImageTexture:
	var rows := head.duplicate()
	rows.append_array(legs)
	return sprite(rows, pal)

func _person_pal(hair: Color, shirt: Color, pants: Color) -> Dictionary:
	return {
		"K": _c(40, 24, 32), "H": hair, "h": hair.lightened(0.3), "S": _c(250, 204, 156), "s": _c(218, 154, 112),
		"r": _c(196, 92, 80), "B": shirt, "b": shirt.darkened(0.3), "J": pants, "W": _c(240, 240, 240),
	}

func _build_characters() -> void:
	var pal := _person_pal(_c(107, 58, 30), _c(58, 106, 208), _c(47, 63, 111))
	player_frames["down"] = [_person(PLAYER_DOWN, LEGS_DOWN_A, pal), _person(PLAYER_DOWN, LEGS_DOWN_B, pal)]
	player_frames["up"] = [_person(PLAYER_UP, LEGS_DOWN_A, pal), _person(PLAYER_UP, LEGS_DOWN_B, pal)]
	player_frames["right"] = [_person(PLAYER_SIDE, LEGS_SIDE_A, pal), _person(PLAYER_SIDE, LEGS_SIDE_B, pal)]
	var old_pal := _person_pal(_c(230, 230, 230), _c(140, 90, 42), _c(106, 64, 32))
	old_man_texture = _person(PLAYER_DOWN, LEGS_DOWN_A, old_pal)
	var hairs := [_c(30, 24, 20), _c(230, 200, 90), _c(180, 70, 30), _c(120, 120, 120), _c(90, 50, 30)]
	var shirts := [_c(200, 60, 60), _c(60, 160, 90), _c(220, 160, 40), _c(160, 80, 180), _c(40, 40, 40), _c(240, 240, 240)]
	var pants := [_c(40, 40, 60), _c(90, 70, 50), _c(60, 60, 60)]
	for i in 8:
		var p := _person_pal(hairs[i % hairs.size()], shirts[(i * 2 + 1) % shirts.size()], pants[i % pants.size()])
		npc_textures.append(_person(PLAYER_DOWN, LEGS_DOWN_A, p))
	var slime_img := _sprite_image(SLIME, {"K": _c(20, 40, 20), "G": _c(80, 200, 90), "g": _c(40, 130, 60), "W": _c(255, 255, 255), "L": _c(170, 240, 170)})
	enemy_frames["slime"] = [ImageTexture.create_from_image(slime_img), _shifted(slime_img, 1)]
	var gob_img := _sprite_image(GOBLIN, {"K": _c(30, 16, 16), "O": _c(150, 170, 60), "R": _c(230, 40, 40), "T": _c(120, 70, 40)})
	enemy_frames["goblin"] = [ImageTexture.create_from_image(gob_img), _shifted(gob_img, 1)]
	var sk_img := _sprite_image(SKELETON, {"K": _c(30, 30, 40), "X": _c(230, 226, 210), "B": _c(140, 90, 40)})
	enemy_frames["archer"] = [ImageTexture.create_from_image(sk_img), _shifted(sk_img, 1)]
	boss_frames = [_boss_frame(0.0), _boss_frame(1.0)]

func _boss_frame(squish: float) -> ImageTexture:
	var img := Image.create(32, 32, false, Image.FORMAT_RGBA8)
	var rx := 14.0 + squish
	var ry := 11.0 - squish
	var cy := 20.0 + squish
	for y in 32:
		for x in 32:
			var dx := (x + 0.5 - 16.0) / rx
			var dy := (y + 0.5 - cy) / ry
			var d := dx * dx + dy * dy
			if d <= 1.0:
				var c := _c(130, 56, 170)
				if d > 0.82:
					c = _c(30, 10, 40)
				elif dy > 0.45:
					c = _c(88, 34, 118)
				elif Vector2(x - 10, y - (cy - 6)).length() < 3.0:
					c = _c(190, 130, 220)
				img.set_pixel(x, y, c)
	var ey := int(cy) - 3
	for e in [10, 20]:
		for yy in range(ey - 2, ey + 2):
			for xx in range(e - 2, e + 2):
				img.set_pixel(xx, yy, _c(255, 255, 255))
		img.set_pixel(e, ey, _c(220, 20, 20))
		img.set_pixel(e - 1, ey, _c(220, 20, 20))
		img.set_pixel(e - 3, ey - 4, _c(30, 10, 40))
		img.set_pixel(e - 2, ey - 3, _c(30, 10, 40))
		img.set_pixel(e + 1, ey - 3, _c(30, 10, 40))
		img.set_pixel(e + 2, ey - 4, _c(30, 10, 40))
	for xx in range(11, 21):
		var my := int(cy) + 3 + (1 if xx % 2 == 0 else 0)
		img.set_pixel(xx, my, _c(30, 10, 40))
	var top := int(cy - ry) - 5
	var gold := _c(240, 200, 40)
	for xx in range(9, 23):
		for yy in range(top + 3, top + 6):
			img.set_pixel(xx, yy, gold)
	for sx in [9, 15, 21]:
		for k in 3:
			img.set_pixel(sx + 1, top + k, gold)
			if k > 0:
				img.set_pixel(sx, top + k, gold)
				img.set_pixel(sx + 2, top + k, gold)
	img.set_pixel(16, top + 4, _c(220, 30, 60))
	img.set_pixel(15, top + 4, _c(220, 30, 60))
	return ImageTexture.create_from_image(img)

# ---------------------------------------------------------------- items

func _build_items() -> void:
	var hk := _c(56, 16, 24)
	heart_full = sprite(HEART, {"K": hk, "R": _c(232, 40, 48), "W": _c(255, 220, 220)})
	heart_empty = sprite(HEART, {"K": hk, "R": _c(92, 60, 68), "W": _c(92, 60, 68)})
	var half := _sprite_image(HEART, {"K": hk, "R": _c(232, 40, 48), "W": _c(255, 220, 220)})
	for y in half.get_height():
		for x in range(4, half.get_width()):
			if half.get_pixel(x, y).a > 0 and half.get_pixel(x, y) != hk:
				half.set_pixel(x, y, _c(92, 60, 68))
	heart_half = ImageTexture.create_from_image(half)
	coin_tex = sprite(COIN, {"K": _c(120, 80, 10), "Y": _c(250, 210, 50), "y": _c(210, 160, 30), "W": _c(255, 250, 200)})
	key_tex = sprite(KEY, {"K": _c(100, 70, 10), "Y": _c(250, 210, 50)})
	var big := Image.create(16, 16, false, Image.FORMAT_RGBA8)
	var hi := _sprite_image(HEART, {"K": hk, "R": _c(232, 40, 48), "W": _c(255, 220, 220)})
	hi.resize(16, 16, Image.INTERPOLATE_NEAREST)
	big.blit_rect(hi, Rect2i(0, 0, 16, 16), Vector2i(1, 1))
	container_tex = ImageTexture.create_from_image(big)
	sword_texture = sprite(SWORD, {"G": _c(214, 218, 228), "L": _c(120, 126, 142), "R": _c(210, 40, 40), "K": _c(36, 36, 44), "D": _c(88, 88, 104), "C": _c(20, 20, 24)})
	arrow_texture = sprite(ARROW, {"F": _c(230, 230, 230), "B": _c(150, 100, 50), "W": _c(200, 200, 210)})
	var fb := Image.create(8, 8, false, Image.FORMAT_RGBA8)
	for y in 8:
		for x in 8:
			var d := Vector2(x + 0.5 - 4.0, y + 0.5 - 4.0).length()
			if d < 3.8:
				fb.set_pixel(x, y, _c(255, 240, 120) if d < 1.6 else (_c(255, 150, 40) if d < 2.8 else _c(200, 50, 30)))
	fireball_texture = ImageTexture.create_from_image(fb)
	var arc := Image.create(36, 36, false, Image.FORMAT_RGBA8)
	for y in 36:
		for x in 36:
			var v := Vector2(x + 0.5 - 18.0, y + 0.5 - 18.0)
			var a := v.angle()
			var d := v.length()
			if absf(a) <= 1.35 and d >= 9.0 and d <= 16.0:
				var tail := 1.0 - (a + 1.35) / 2.7
				var col := Color(1, 1, 1) if d > 11.5 and d < 14.5 else Color(0.66, 0.85, 1.0)
				col.a = clampf(1.0 - tail * 0.85, 0.0, 1.0)
				arc.set_pixel(x, y, col)
	swing_arc = ImageTexture.create_from_image(arc)
	var sh := Image.create(14, 5, false, Image.FORMAT_RGBA8)
	for y in 5:
		for x in 14:
			var dx := (x + 0.5 - 7.0) / 7.0
			var dy := (y + 0.5 - 2.5) / 2.5
			if dx * dx + dy * dy <= 1.0:
				sh.set_pixel(x, y, Color(0.05, 0.12, 0.05, 0.35))
	shadow_tex = ImageTexture.create_from_image(sh)
	for i in 4:
		var img := Image.create(16, 16, false, Image.FORMAT_RGBA8)
		var r := 2.0 + i * 2.0
		for y in 16:
			for x in 16:
				var d := Vector2(x + 0.5 - 8.0, y + 0.5 - 8.0).length()
				if d <= r and d >= r - 2.0:
					img.set_pixel(x, y, Color(1, 1, 1, 1.0 - i * 0.2))
		puff_frames.append(ImageTexture.create_from_image(img))
