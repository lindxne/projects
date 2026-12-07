extends Node
## All pixel art is generated here at startup.

const T := 16
const ATLAS_COLS := 8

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

var _img: Image
var _ox := 0
var _oy := 0
var _rng := RandomNumberGenerator.new()

const PLAYER_DOWN := [
	"................",
	".....KKKKKK.....",
	"....KHHHHHHK....",
	"...KHHHHHHHHK...",
	"...KHHHHHHHHK...",
	"...KHSSSSSSHK...",
	"...KSSKSSKSSK...",
	"...KSSSSSSSSK...",
	"....KSSKKSSK....",
	"....KKBBBBKK....",
	"...KSBBBBBBSK...",
	"...KSBBbbBBSK...",
	"....KBBBBBBK....",
]
const LEGS_DOWN_A := ["....KJJKKJJK....", "....KJJKKWWK....", "....KWWK.KK....."]
const LEGS_DOWN_B := ["....KJJKKJJK....", "....KWWKKJJK....", ".....KK.KWWK...."]
const PLAYER_UP := [
	"................",
	".....KKKKKK.....",
	"....KHHHHHHK....",
	"...KHHHHHHHHK...",
	"...KHHHHHHHHK...",
	"...KHHHHHHHHK...",
	"...KHHHHHHHHK...",
	"...KHHHHHHHHK...",
	"....KHHHHHHK....",
	"....KKbbbbKK....",
	"...KSBbbbbBSK...",
	"...KSBBBBBBSK...",
	"....KBBBBBBK....",
]
const PLAYER_SIDE := [
	"................",
	".....KKKKK......",
	"....KHHHHHK.....",
	"...KHHHHHHHK....",
	"...KHHHHHHHK....",
	"...KHHHSSSSK....",
	"...KHHSSSKSK....",
	"...KHSSSSSSK....",
	"....KSSSSKK.....",
	".....KBBBK......",
	"....KBBBBSK.....",
	"....KBBBBSK.....",
	"....KBBBBK......",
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
	".RR.RR..",
	"RWRRRRR.",
	"RRRRRRR.",
	"RRRRRRR.",
	".RRRRR..",
	"..RRR...",
	"...R....",
	"........",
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

func _build_tiles() -> void:
	var rows := int(ceil(float(MapPalette.V_COUNT) / ATLAS_COLS))
	_img = Image.create(ATLAS_COLS * T, rows * T, false, Image.FORMAT_RGBA8)
	for v in MapPalette.V_COUNT:
		_ox = (v % ATLAS_COLS) * T
		_oy = int(v / ATLAS_COLS) * T
		_rng.seed = 1000 + v
		match v:
			MapPalette.V_GRASS: _grass(4)
			MapPalette.V_GRASS2: _grass(7)
			MapPalette.V_FLOWERS: _flowers()
			MapPalette.V_ROAD: _road()
			MapPalette.V_PATH: _path()
			MapPalette.V_WALL: _wall()
			MapPalette.V_ROOF: _roof()
			MapPalette.V_WATER: _water()
			MapPalette.V_WATER_EDGE: _water_edge()
			MapPalette.V_TREE: _tree()
			MapPalette.V_FIELD: _field()
			MapPalette.V_SAND: _sand()
			MapPalette.V_BRIDGE: _bridge()
			MapPalette.V_FENCE: _fence()
			MapPalette.V_DOOR: _door()
			MapPalette.V_DFLOOR: _dfloor()
			MapPalette.V_DWALL: _dwall()
			MapPalette.V_DWALL_TOP: _dwall_top()
			MapPalette.V_LOCKED: _locked()
			MapPalette.V_CAVE: _cave()
			MapPalette.V_EXIT: _exit()
			MapPalette.V_RAIL: _rail()
			MapPalette.V_ROCK: _rock()
	tiles_texture = ImageTexture.create_from_image(_img)

func _grass(tufts: int) -> void:
	_fill(_c(72, 152, 64))
	_speckle(_c(58, 130, 52), 18)
	_speckle(_c(98, 176, 80), 8)
	for i in tufts:
		var x := _rng.randi_range(1, 12)
		var y := _rng.randi_range(2, 14)
		var dark := _c(46, 110, 44)
		_p(x, y, dark)
		_p(x + 1, y - 1, dark)
		_p(x + 2, y, dark)

func _flowers() -> void:
	_grass(2)
	var cols := [_c(250, 250, 250), _c(236, 80, 90), _c(250, 216, 60)]
	for i in 3:
		var x := _rng.randi_range(2, 12)
		var y := _rng.randi_range(2, 12)
		var c: Color = cols[i]
		_p(x, y - 1, c)
		_p(x - 1, y, c)
		_p(x + 1, y, c)
		_p(x, y + 1, c)
		_p(x, y, _c(250, 200, 40))

func _road() -> void:
	_fill(_c(88, 88, 96))
	_speckle(_c(76, 76, 84), 26)
	_speckle(_c(104, 104, 112), 14)

func _path() -> void:
	_fill(_c(198, 178, 138))
	var seam := _c(168, 146, 108)
	_rect(0, 0, T, 1, seam)
	_rect(0, 8, T, 1, seam)
	_rect(0, 0, 1, 8, seam)
	_rect(8, 8, 1, 8, seam)
	_speckle(_c(210, 192, 154), 10)

func _wall() -> void:
	_fill(_c(222, 208, 178))
	_speckle(_c(206, 190, 160), 12)
	_rect(0, 14, T, 2, _c(150, 128, 106))
	var frame := _c(74, 52, 40)
	_rect(4, 3, 8, 8, frame)
	_rect(5, 4, 6, 6, _c(116, 168, 220))
	_rect(8, 4, 1, 6, frame)
	_rect(5, 7, 6, 1, frame)
	_p(5, 4, _c(200, 230, 250))
	_p(9, 4, _c(200, 230, 250))
	_rect(3, 11, 10, 1, _c(120, 90, 70))

func _roof() -> void:
	_fill(_c(178, 62, 52))
	var dark := _c(132, 42, 36)
	for band in 4:
		var y := band * 4 + 3
		_rect(0, y, T, 1, dark)
		var off := (band % 2) * 4
		for x in range(off, T, 8):
			_rect(x, band * 4, 1, 3, dark)
	_speckle(_c(196, 82, 66), 8)

func _water() -> void:
	_fill(_c(56, 104, 200))
	var light := _c(110, 160, 236)
	for i in 4:
		var x := _rng.randi_range(0, 11)
		var y := _rng.randi_range(2, 14)
		_p(x, y, light)
		_p(x + 1, y - 1, light)
		_p(x + 2, y - 1, light)
		_p(x + 3, y, light)

func _water_edge() -> void:
	_water()
	_rect(0, 0, T, 2, _c(196, 218, 240))
	_rect(0, 2, T, 1, _c(132, 176, 234))

func _tree() -> void:
	_grass(1)
	_rect(6, 12, 4, 4, _c(100, 66, 36))
	_rect(6, 15, 4, 1, _c(70, 46, 24))
	for y in T:
		for x in T:
			var d := Vector2(x + 0.5 - 8.0, y + 0.5 - 6.5).length()
			if d <= 7.0:
				var c := _c(44, 118, 44)
				if d > 6.0:
					c = _c(24, 64, 28)
				elif Vector2(x - 5, y - 4).length_squared() < 7:
					c = _c(84, 164, 66)
				elif Vector2(x - 10, y - 9).length_squared() < 6:
					c = _c(32, 92, 36)
				_p(x, y, c)

func _field() -> void:
	_fill(_c(182, 154, 74))
	for y in range(1, T, 3):
		_rect(0, y, T, 1, _c(144, 118, 52))
	_speckle(_c(212, 188, 104), 10)

func _sand() -> void:
	_fill(_c(228, 208, 152))
	_speckle(_c(204, 182, 124), 24)
	_speckle(_c(240, 226, 180), 8)

func _bridge() -> void:
	_fill(_c(156, 106, 56))
	for y in range(3, T, 4):
		_rect(0, y, T, 1, _c(106, 70, 34))
	_rect(0, 0, 2, T, _c(90, 58, 28))
	_rect(14, 0, 2, T, _c(90, 58, 28))

func _fence() -> void:
	_grass(1)
	var rail := _c(132, 90, 46)
	_rect(0, 5, T, 2, rail)
	_rect(0, 10, T, 2, rail)
	var post := _c(104, 68, 34)
	_rect(2, 3, 2, 12, post)
	_rect(12, 3, 2, 12, post)
	_rect(2, 3, 2, 1, _c(160, 116, 70))
	_rect(12, 3, 2, 1, _c(160, 116, 70))

func _door() -> void:
	_fill(_c(222, 208, 178))
	_rect(0, 14, T, 2, _c(150, 128, 106))
	_rect(3, 2, 10, 14, _c(70, 44, 20))
	_rect(4, 3, 8, 13, _c(118, 76, 38))
	_rect(4, 8, 8, 1, _c(90, 58, 28))
	_p(10, 10, _c(240, 200, 60))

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

func _rail() -> void:
	_fill(_c(124, 114, 104))
	_speckle(_c(100, 92, 84), 20)
	for y in [1, 6, 11]:
		_rect(1, y, 14, 2, _c(96, 64, 36))
	_rect(4, 0, 1, T, _c(196, 196, 206))
	_rect(11, 0, 1, T, _c(196, 196, 206))
	_rect(5, 0, 1, T, _c(120, 120, 130))
	_rect(12, 0, 1, T, _c(120, 120, 130))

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
		"K": _c(26, 16, 32), "H": hair, "S": _c(240, 192, 144),
		"B": shirt, "b": shirt.darkened(0.3), "J": pants, "W": _c(232, 232, 232),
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
	heart_full = sprite(HEART, {"R": _c(222, 34, 44), "W": _c(255, 210, 210)})
	heart_empty = sprite(HEART, {"R": _c(70, 40, 50), "W": _c(70, 40, 50)})
	var half := _sprite_image(HEART, {"R": _c(222, 34, 44), "W": _c(255, 210, 210)})
	for y in half.get_height():
		for x in range(4, half.get_width()):
			if half.get_pixel(x, y).a > 0:
				half.set_pixel(x, y, _c(70, 40, 50))
	heart_half = ImageTexture.create_from_image(half)
	coin_tex = sprite(COIN, {"K": _c(120, 80, 10), "Y": _c(250, 210, 50), "y": _c(210, 160, 30), "W": _c(255, 250, 200)})
	key_tex = sprite(KEY, {"K": _c(100, 70, 10), "Y": _c(250, 210, 50)})
	var big := Image.create(16, 16, false, Image.FORMAT_RGBA8)
	var hi := _sprite_image(HEART, {"R": _c(222, 34, 44), "W": _c(255, 210, 210)})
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
	for i in 4:
		var img := Image.create(16, 16, false, Image.FORMAT_RGBA8)
		var r := 2.0 + i * 2.0
		for y in 16:
			for x in 16:
				var d := Vector2(x + 0.5 - 8.0, y + 0.5 - 8.0).length()
				if d <= r and d >= r - 2.0:
					img.set_pixel(x, y, Color(1, 1, 1, 1.0 - i * 0.2))
		puff_frames.append(ImageTexture.create_from_image(img))
