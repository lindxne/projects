extends Node
## All pixel art is generated here at startup.

const T := 16
const ATLAS_COLS := 16

var tiles_texture: ImageTexture
var player_frames := {}
var npc_textures: Array = []
var old_man_texture: Texture2D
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
var swing_arc: ImageTexture
var pole_tex: ImageTexture
var pylon_tex: ImageTexture
var shadow_tex: ImageTexture

var _img: Image
var _ox := 0
var _oy := 0
var _rng := RandomNumberGenerator.new()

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
	_build_props()

## Village props drawn with pxl (tools/props/props.px.js), keyed by sprite name.
var props := {}

func _build_props() -> void:
	var tex := load("res://sprites/props.png") as Texture2D
	var data = JSON.parse_string(FileAccess.get_file_as_string("res://sprites/props.json"))
	for k in data["frames"]:
		var f: Dictionary = data["frames"][k]["frame"]
		var a := AtlasTexture.new()
		a.atlas = tex
		a.region = Rect2(f["x"], f["y"], f["w"], f["h"])
		props[k] = a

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

# ---------------------------------------------------------------- tiles
# Minish Cap-like look: bright grass, outlined terrain edges that depend on the
# 4 neighbours (mask bits: 1 = north same, 2 = east, 4 = south, 8 = west).

const TILE_DEFS := [
	["grass", 6], ["grass_shadow", 1], ["flowers", 2],
	["path", 16], ["road", 16], ["field", 16], ["sand", 16], ["water", 16], ["tree", 16],
	["roof", 16], ["wall", 8], ["door", 4],
	["roof_brown", 16], ["roof_green", 16], ["roof_grey", 16], ["roof_blue", 16], ["flat", 16], ["pwall", 4],
	["bridge", 1], ["fence", 8], ["hedge", 16], ["rail", 1], ["rock", 1],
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
		"roof": _roof(v, ROOF_PALS["roof"])
		"roof_brown", "roof_green", "roof_grey", "roof_blue": _roof(v, ROOF_PALS[n])
		"flat": _flat(v)
		"pwall": _pwall(v)
		"wall": _wall(v)
		"door": _door(v)
		"bridge": _bridge()
		"fence": _fence(v)
		"hedge": _hedge(v)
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
	var tufts: int = [2, 3, 1, 4, 1, 2][v]
	for i in tufts:
		_tuft(_rng.randi_range(2, 13), _rng.randi_range(4, 14))
	if v == 4:
		for i in 3:
			var x := _rng.randi_range(2, 13)
			var y := _rng.randi_range(2, 13)
			_p(x, y + 1, G_DEEP)
			_p(x, y, Color8(252, 220, 56))
			_p(x + 1, y, Color8(255, 244, 150))
	if v == 5:
		for i in 4:
			var x := _rng.randi_range(2, 12)
			var y := _rng.randi_range(3, 12)
			_rect(x, y, 2, 2, Color8(80, 160, 60))
			_p(x + 1, y, Color8(150, 212, 96))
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
			# asphalt with a light kerb, like the streets on the panoramas
			_fill(Color8(112, 110, 122))
			_speckle(Color8(98, 96, 108), 24)
			_speckle(Color8(130, 128, 140), 12)
			if _rng.randf() < 0.3:
				var x := _rng.randi_range(2, 10)
				var y := _rng.randi_range(2, 13)
				for i in 4:
					_p(x + i, y + (i % 2), Color8(84, 82, 94))
			rim = Color8(92, 88, 100)
			inner = Color8(196, 192, 200)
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

const HEDGE := [Color8(30, 76, 40), Color8(70, 150, 64), Color8(98, 180, 72), Color8(150, 214, 96), Color8(52, 118, 52)]
const HEDGE_BLOOM := [Color8(255, 170, 200), Color8(255, 250, 236), Color8(255, 214, 90)]

## Trimmed garden hedge; mask bits join it to neighbouring hedge cells.
func _hedge(mask: int) -> void:
	_grass(0)
	var dirs := [Vector2(8, -2), Vector2(18, 8), Vector2(8, 16), Vector2(-2, 8)]
	_shadow_ellipse(8, 13, 6 + (2 if mask & 10 else 0), 2)
	var lobes := [Vector2(8, 7)]
	for i in 4:
		if mask & (1 << i):
			lobes.append(dirs[i].lerp(Vector2(8, 7), 0.45))
			lobes.append(dirs[i])
	var leaf := {}
	for y in T:
		for x in T:
			var q := Vector2(x + 0.5, y + 0.5)
			for l in lobes:
				if q.distance_to(l) <= 6.0:
					leaf[Vector2i(x, y)] = l
					break
	for c: Vector2i in leaf:
		var edge := false
		for i in 4:
			var d: Vector2i = [Vector2i(0, -1), Vector2i(1, 0), Vector2i(0, 1), Vector2i(-1, 0)][i]
			var nb: Vector2i = c + d
			var inside := nb.x >= 0 and nb.y >= 0 and nb.x < T and nb.y < T
			if (inside and not leaf.has(nb)) or (not inside and mask & (1 << i) == 0):
				edge = true
		var top: bool = c.y < 3 or not leaf.has(c + Vector2i(0, -2))
		var col: Color = HEDGE[0] if edge else (HEDGE[3] if top else HEDGE[1])
		if not edge and not top and (c.y > 9 or (c.x + c.y * 3) % 7 == 0):
			col = HEDGE[4] if c.y > 9 else HEDGE[2]
		_p(c.x, c.y, col)
	if _rng.randf() < 0.6:
		var b: Color = HEDGE_BLOOM[_rng.randi() % 3]
		for k in 2:
			var bx := _rng.randi_range(4, 11)
			var by := _rng.randi_range(4, 8)
			if leaf.has(Vector2i(bx, by)) and leaf.has(Vector2i(bx, by + 1)):
				_p(bx, by, b)

# ---------------------------------------------------------------- house sprites
# Box-shaped OSM houses are drawn whole: hip roof split into four planes (the
# straight skeleton of the rectangle), a front wall with framed windows,
# shutters and flower boxes, a door with a canopy and a stone step.

const WALL_MATS := [
	[Color8(176, 116, 66), Color8(116, 70, 40), Color8(208, 152, 96)],
	[Color8(244, 238, 224), Color8(214, 204, 186), Color8(255, 252, 244)],
	[Color8(186, 90, 64), Color8(226, 200, 172), Color8(150, 66, 50)],
	[Color8(150, 196, 222), Color8(116, 160, 192), Color8(196, 226, 242)],
	[Color8(176, 212, 146), Color8(136, 176, 110), Color8(214, 238, 186)],
	[Color8(240, 216, 140), Color8(204, 176, 104), Color8(252, 236, 186)],
]
const SHUTTERS := [Color8(64, 128, 196), Color8(72, 150, 84), Color8(196, 64, 60), Color8(120, 80, 48)]
const ROOF_ORDER := ["roof", "roof_brown", "roof_grey", "roof_green", "roof_blue", "roof"]
var _houses := {}
var _gardens := {}

func house_wall_h(ch: int, shed: bool) -> int:
	return 12 if shed else clampi(int(ch * T * 0.42), 15, 24)

## Ridge height (pixels from the sprite top) where the chimney goes.
func house_ridge(cw: int, ch: int, shed: bool) -> float:
	var rh := ch * T - house_wall_h(ch, shed) + 3
	return rh * 0.3 if cw >= ch else rh * 0.5

func house_tex(cw: int, ch: int, shed: bool, door: int, look: int) -> ImageTexture:
	var key := "%d,%d,%d,%d,%d" % [cw, ch, int(shed), door, look]
	if _houses.has(key):
		return _houses[key]
	var r := RandomNumberGenerator.new()
	r.seed = look * 7919 + cw * 31 + ch
	var W := cw * T + 4
	var ground := ch * T
	var img := Image.create(W, ground + 4, false, Image.FORMAT_RGBA8)
	var wall_h := house_wall_h(ch, shed)
	var eave := ground - wall_h
	var pal: Array = ROOF_PALS[ROOF_ORDER[look % 6]] if not shed else [Color8(150, 154, 162), Color8(108, 112, 124), Color8(190, 194, 200)]
	if shed and look % 2 == 0:
		pal = [Color8(126, 92, 70), Color8(90, 62, 48), Color8(160, 122, 94)]
	var mat: Array = WALL_MATS[(look / 2) % WALL_MATS.size()] if not shed else [Color8(140, 100, 64), Color8(96, 64, 40), Color8(172, 130, 88)]
	var ol: Color = pal[1].darkened(0.55)
	var wol: Color = mat[1].darkened(0.6)
	# shadow cast on the grass to the right and below
	img.fill_rect(Rect2i(W - 2, eave + 4, 2, wall_h), Color(0, 0, 0, 0.28))
	img.fill_rect(Rect2i(2, ground, W - 2, 2), Color(0, 0, 0, 0.22))
	# front wall
	img.fill_rect(Rect2i(2, eave, W - 4, wall_h), mat[0])
	for y in range(eave, ground - 3):
		var ry := y - eave
		for x in range(2, W - 2):
			var c: Color = mat[0]
			match (look / 2) % WALL_MATS.size() if not shed else -1:
				-1:
					if (x - 2) % 3 == 0: c = mat[1]
					elif (x - 2) % 3 == 1: c = mat[2]
				0:
					if ry % 4 == 3: c = mat[1]
					elif ry % 4 == 0: c = mat[2]
				1:
					if (x * 7 + y * 13) % 23 == 0: c = mat[1]
				2:
					if ry % 3 == 2 or (x + (ry / 3) * 3) % 6 == 0: c = mat[1]
					elif (x * 5 + y * 3) % 17 == 0: c = mat[2]
				_:
					if ry % 3 == 2: c = mat[1]
					elif ry % 3 == 0: c = mat[2]
			img.set_pixel(x, y, c)
	if (look / 2) % WALL_MATS.size() == 0 and not shed:
		for y in range(eave + 1, ground - 3, 4):
			for x in [2, W - 4]:
				img.fill_rect(Rect2i(x, y, 2, 3), mat[2])
				img.set_pixel(x + 1, y + 1, mat[1])
	img.fill_rect(Rect2i(2, ground - 3, W - 4, 3), Color8(150, 144, 140))
	img.fill_rect(Rect2i(2, ground - 3, W - 4, 1), Color8(110, 104, 100))
	img.fill_rect(Rect2i(2, ground - 1, W - 4, 1), Color8(60, 50, 46))
	img.fill_rect(Rect2i(2, eave, 1, wall_h), wol)
	img.fill_rect(Rect2i(W - 3, eave, 1, wall_h), wol)
	var door_px := door * T + 10
	if shed:
		door_px = W / 2
	# windows
	if not shed:
		var trim := Color8(252, 250, 244) if look % 3 != 1 else Color8(122, 78, 44)
		var shutter: Color = SHUTTERS[look % SHUTTERS.size()]
		var wh := clampi(wall_h - 10, 5, 9)
		var wy := eave + 4
		var n := maxi(1, (W - 12) / 22)
		for i in n:
			var cx := 6 + int((W - 12) * (i + 0.5) / n)
			if door >= 0 and absi(cx - door_px) < 13:
				continue
			img.fill_rect(Rect2i(cx - 5, wy - 1, 10, wh + 2), trim)
			img.fill_rect(Rect2i(cx - 3, wy - 2, 6, 1), trim)
			img.fill_rect(Rect2i(cx - 1, wy - 3, 2, 1), trim)
			img.fill_rect(Rect2i(cx - 4, wy, 8, wh), Color8(46, 62, 108))
			img.fill_rect(Rect2i(cx - 3, wy + 1, 6, wh - 2), Color8(96, 148, 212))
			img.fill_rect(Rect2i(cx - 3, wy + 1, 2, 1), Color8(210, 236, 252))
			img.set_pixel(cx - 3, wy + 2, Color8(210, 236, 252))
			img.fill_rect(Rect2i(cx, wy, 1, wh), trim)
			img.fill_rect(Rect2i(cx - 4, wy + wh / 2, 8, 1), trim)
			if r.randf() < 0.6:
				img.fill_rect(Rect2i(cx - 7, wy, 2, wh), shutter)
				img.fill_rect(Rect2i(cx + 5, wy, 2, wh), shutter)
				img.fill_rect(Rect2i(cx - 7, wy + wh / 2, 2, 1), shutter.darkened(0.3))
				img.fill_rect(Rect2i(cx + 5, wy + wh / 2, 2, 1), shutter.darkened(0.3))
			if r.randf() < 0.45 and wy + wh + 3 < ground - 3:
				img.fill_rect(Rect2i(cx - 5, wy + wh + 1, 10, 2), Color8(132, 84, 48))
				for k in 4:
					img.set_pixel(cx - 4 + k * 3, wy + wh, [Color8(240, 80, 100), Color8(255, 200, 220), Color8(252, 210, 60)][(k + look) % 3])
	# door, canopy and step
	if door >= 0 or shed:
		var dw := 8 if not shed else 7
		var dh := mini(13, wall_h - 2)
		img.fill_rect(Rect2i(door_px - dw / 2 - 1, ground - dh - 1, dw + 2, dh + 1), Color8(58, 34, 20))
		img.fill_rect(Rect2i(door_px - dw / 2, ground - dh, dw, dh), Color8(156, 100, 52))
		for x in range(door_px - dw / 2 + 2, door_px + dw / 2, 3):
			img.fill_rect(Rect2i(x, ground - dh, 1, dh), Color8(120, 72, 36))
		img.set_pixel(door_px + dw / 2 - 2, ground - dh / 2, Color8(252, 214, 64))
		if not shed:
			img.fill_rect(Rect2i(door_px - 7, ground - dh - 4, 14, 3), pal[1])
			img.fill_rect(Rect2i(door_px - 7, ground - dh - 4, 14, 1), pal[2])
			img.fill_rect(Rect2i(door_px - 7, ground - dh - 2, 14, 1), ol)
			img.fill_rect(Rect2i(door_px - 6, ground, 12, 3), Color8(180, 174, 164))
			img.fill_rect(Rect2i(door_px - 6, ground, 12, 1), Color8(212, 206, 196))
			img.fill_rect(Rect2i(door_px - 6, ground + 3, 12, 1), Color8(90, 82, 76))
	# roof: four planes meeting at hips and a ridge
	var rh := eave + 3
	var kt := 1.8 if cw >= ch else 1.0
	var kb := 0.75 if cw >= ch else 1.0
	if shed:
		kt = 4.0
		kb = 0.4
	for y in rh:
		for x in W:
			var d := [(y + 0.5) * kt, (rh - 0.5 - y) * kb, x + 0.5, W - 0.5 - x]
			var best := 0
			for i in 4:
				if d[i] < d[best]:
					best = i
			var second := 1e9
			for i in 4:
				if i != best:
					second = minf(second, d[i])
			var c: Color = [pal[2], pal[0], pal[0].lerp(pal[2], 0.3), pal[1]][best]
			var band := y % 4
			if best < 2 and band == 3:
				c = c.darkened(0.16)
			elif best < 2 and band == 0 and (x + (y / 4) * 3) % 6 == 0:
				c = c.darkened(0.16)
			elif best >= 2 and (x + y) % 4 == 0:
				c = c.darkened(0.1)
			if second - d[best] < 0.9:
				c = pal[2].lightened(0.3) if best < 2 or d[0] < d[1] else c.darkened(0.25)
			if x == 0 or y == 0 or x == W - 1 or y == rh - 1:
				c = ol
			elif y == rh - 2:
				c = c.darkened(0.3)
			img.set_pixel(x, y, c)
	if rh < ground:
		img.fill_rect(Rect2i(3, rh, W - 6, 1), mat[1].darkened(0.3))
	var t := ImageTexture.create_from_image(img)
	_houses[key] = t
	return t

## Vegetable patch: furrows of cabbage, potato and carrot tops inside a plank border.
func garden_tex(cw: int, ch: int, look: int) -> ImageTexture:
	var key := "%d,%d,%d" % [cw, ch, look]
	if _gardens.has(key):
		return _gardens[key]
	var r := RandomNumberGenerator.new()
	r.seed = look * 131 + cw * 17 + ch
	var W := cw * T
	var H := ch * T
	var img := Image.create(W, H, false, Image.FORMAT_RGBA8)
	img.fill(Color8(70, 44, 28))
	img.fill_rect(Rect2i(1, 1, W - 2, H - 2), Color8(150, 104, 62))
	img.fill_rect(Rect2i(2, 2, W - 4, H - 4), Color8(124, 82, 52))
	var row := 0
	for y in range(4, H - 4, 5):
		img.fill_rect(Rect2i(3, y + 3, W - 6, 1), Color8(96, 62, 40))
		img.fill_rect(Rect2i(3, y, W - 6, 1), Color8(146, 100, 66))
		var crop := (row + look) % 3
		row += 1
		for x in range(5, W - 5, 4 if crop == 0 else 3):
			match crop:
				0:
					img.fill_rect(Rect2i(x - 1, y, 3, 3), Color8(70, 150, 72))
					img.set_pixel(x, y + 1, Color8(170, 226, 140))
					img.set_pixel(x - 1, y + 2, Color8(44, 108, 52))
				1:
					img.fill_rect(Rect2i(x, y + 1, 2, 2), Color8(54, 120, 52))
					img.set_pixel(x, y, Color8(96, 170, 70))
				_:
					img.set_pixel(x, y, Color8(130, 206, 84))
					img.set_pixel(x, y + 1, Color8(88, 160, 60))
					img.set_pixel(x, y + 2, Color8(236, 128, 40))
	var t := ImageTexture.create_from_image(img)
	_gardens[key] = t
	return t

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

## Roof colours seen on Khatezhino satellite and street photos: red and brown metal tile,
## green and blue profiled sheet, grey slate on the older houses.
const ROOF_PALS := {
	"roof": [ROOF, ROOF_DARK, ROOF_HI],
	"roof_brown": [Color8(150, 92, 64), Color8(104, 60, 44), Color8(192, 136, 100)],
	"roof_green": [Color8(72, 148, 104), Color8(44, 100, 72), Color8(128, 196, 148)],
	"roof_grey": [Color8(160, 164, 168), Color8(112, 116, 124), Color8(204, 208, 210)],
	"roof_blue": [Color8(76, 116, 188), Color8(48, 76, 136), Color8(132, 172, 228)],
}

func _roof(mask: int, pal: Array) -> void:
	var base: Color = pal[0]
	var dark: Color = pal[1]
	var hi: Color = pal[2]
	_fill(base)
	for band in 4:
		var y := band * 4
		_rect(0, y + 3, T, 1, dark)
		var off := (band % 2) * 4
		for x in range(off, T, 8):
			_rect(x, y, 1, 3, dark)
			_rect(x + 1, y, 3, 1, hi)
	if mask & 1 == 0:
		_rect(0, 0, T, 1, OUTLINE)
		_rect(0, 1, T, 2, hi)
		_rect(0, 3, T, 1, dark)
	if mask & 8 == 0:
		_rect(0, 0, 1, T, OUTLINE)
		_rect(1, 0, 1, T, hi)
	if mask & 2 == 0:
		_rect(T - 1, 0, 1, T, OUTLINE)
		_rect(T - 2, 0, 1, T, dark)
	if mask & 4 == 0:
		_rect(0, T - 2, T, 1, dark)
		_rect(0, T - 1, T, 1, OUTLINE)

## Flat bitumen roof of a panel block or warehouse, with a parapet and vents.
func _flat(mask: int) -> void:
	_fill(Color8(150, 150, 160))
	_speckle(Color8(134, 134, 146), 16)
	_speckle(Color8(166, 166, 176), 6)
	_rect(0, 8, T, 1, Color8(130, 130, 142))
	_rect(8, 0, 1, 8, Color8(130, 130, 142))
	_rect(3, 9, 1, 7, Color8(130, 130, 142))
	if _rng.randf() < 0.5:
		var px := _rng.randi_range(2, 9)
		var py := _rng.randi_range(2, 10)
		_rect(px, py, 5, 3, Color8(124, 124, 136))
		_rect(px + 1, py + 1, 3, 1, Color8(116, 116, 128))
	if _rng.randf() < 0.4:
		var x := _rng.randi_range(3, 9)
		var y := _rng.randi_range(4, 9)
		_rect(x, y, 4, 3, Color8(208, 208, 214))
		_rect(x, y + 3, 4, 1, Color8(104, 104, 116))
	var par := Color8(214, 214, 222)
	var ol := Color8(56, 52, 64)
	if mask & 1 == 0:
		_rect(0, 0, T, 1, ol)
		_rect(0, 1, T, 2, par)
	if mask & 8 == 0:
		_rect(0, 0, 1, T, ol)
		_rect(1, 0, 2, T, par)
	if mask & 2 == 0:
		_rect(T - 1, 0, 1, T, ol)
		_rect(T - 3, 0, 2, T, Color8(180, 180, 190))
	if mask & 4 == 0:
		_rect(0, T - 3, T, 2, Color8(112, 112, 124))
		_rect(0, T - 1, T, 1, ol)

## Ground floor of a panel block: two rows of windows over a grey plinth.
func _pwall(open: int) -> void:
	_fill(Color8(228, 224, 214))
	_rect(0, 0, T, 1, Color8(56, 52, 64))
	_rect(0, 7, T, 1, Color8(196, 190, 180))
	for wy in [1, 8]:
		for wx in [2, 9]:
			_rect(wx, wy + 1, 5, 4, Color8(84, 80, 92))
			_rect(wx + 1, wy + 2, 3, 2, Color8(108, 152, 204))
			_p(wx + 1, wy + 2, Color8(196, 228, 252))
	_rect(0, 14, T, 1, Color8(132, 128, 128))
	_rect(0, 15, T, 1, Color8(80, 72, 72))
	if open & 1:
		_rect(0, 0, 1, T, Color8(56, 52, 64))
	if open & 2:
		_rect(T - 1, 0, 1, T, Color8(56, 52, 64))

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

## Picket fence: v & 3 = paint (white, wood, blue, green), v & 4 = runs north-south.
const FENCE_PALS := [
	[Color8(240, 236, 224), Color8(190, 180, 168), Color8(255, 255, 250)],
	[Color8(204, 146, 84), Color8(150, 96, 52), Color8(236, 188, 124)],
	[Color8(128, 178, 228), Color8(80, 124, 180), Color8(184, 218, 244)],
	[Color8(132, 196, 104), Color8(84, 140, 68), Color8(188, 228, 152)],
]

func _fence(v: int) -> void:
	_grass(0)
	var pal: Array = FENCE_PALS[v & 3]
	var ol := Color8(60, 40, 36)
	if v & 4:
		_rect(10, 0, 1, T, G_DEEP)
		_rect(7, 0, 2, T, pal[1])
		for y in range(1, T, 4):
			_rect(6, y - 1, 4, 4, ol)
			_rect(7, y, 2, 2, pal[0])
			_p(7, y, pal[2])
		return
	_rect(0, 13, T, 2, G_DEEP)
	for ry in [6, 10]:
		_rect(0, ry - 1, T, 3, ol)
		_rect(0, ry, T, 1, pal[1])
	for px in range(0, T, 4):
		_rect(px, 3, 3, 10, ol)
		_p(px + 1, 2, ol)
		_rect(px + 1, 3, 1, 9, pal[0])
		_p(px + 1, 3, pal[2])
		_p(px + 1, 11, pal[1])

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

func _cells(sheet: String, w: int, h: int, row: int, count: int, col := 0, vertical := false) -> Array:
	var tex := load("res://sprites/%s.png" % sheet) as Texture2D
	var out := []
	for i in count:
		var a := AtlasTexture.new()
		a.atlas = tex
		var c := Vector2i(col, row + i) if vertical else Vector2i(col + i, row)
		a.region = Rect2(c.x * w, c.y * h, w, h)
		out.append(a)
	return out

func _build_characters() -> void:
	player_frames["down"] = _cells("ivan", 16, 24, 0, 5)
	player_frames["up"] = _cells("ivan", 16, 24, 1, 5)
	player_frames["right"] = _cells("ivan", 16, 24, 2, 5)
	for i in 8:
		npc_textures.append(_cells("villagers", 16, 24, 0, 1, i)[0])
	old_man_texture = _cells("villagers", 16, 24, 0, 1, 8)[0]
	enemy_frames["slime"] = _cells("enemies", 16, 16, 0, 2)
	enemy_frames["goblin"] = _cells("enemies", 16, 16, 1, 2)
	enemy_frames["archer"] = _cells("enemies", 16, 16, 2, 2)
	boss_frames = _cells("boss", 32, 32, 0, 2)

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
	pole_tex = _pole(false)
	pylon_tex = _pole(true)

## Utility pole (wooden, low-voltage lines) or a tall concrete one with three insulators.
func _pole(tall: bool) -> ImageTexture:
	var pw := 11 if tall else 9
	var ph := 40 if tall else 30
	var img := Image.create(pw, ph, false, Image.FORMAT_RGBA8)
	var c := pw / 2
	var wood := [Color8(150, 150, 156), Color8(104, 104, 112), Color8(196, 196, 202)] if tall else [Color8(140, 96, 56), Color8(92, 60, 36), Color8(180, 132, 84)]
	var ol := Color8(40, 30, 30)
	for y in range(3, ph):
		img.set_pixel(c - 2, y, ol)
		img.set_pixel(c - 1, y, wood[2])
		img.set_pixel(c, y, wood[0])
		img.set_pixel(c + 1, y, wood[1])
		img.set_pixel(c + 2, y, ol)
	for x in pw:
		img.set_pixel(x, 4, ol)
		img.set_pixel(x, 5, wood[1])
		img.set_pixel(x, 6, ol)
	for x in ([0, c, pw - 1] if tall else [0, pw - 1]):
		img.set_pixel(x, 2, Color8(232, 240, 248))
		img.set_pixel(x, 3, Color8(150, 180, 200))
	return ImageTexture.create_from_image(img)
