class_name World
extends Node2D
## Builds a level from a PNG (one pixel = one tile) and runs it.

const T := 16

const NPC_NAMES := ["Тётя Галя", "Дядя Коля", "Сосед Витя", "Бабушка Нина", "Продавщица Люда", "Серёга с района", "Почтальон Петрович", "Кот Барсик"]
const NPC_LINES := [
	["Иван, ты опять без шапки? Мама будет ругаться!", "И слизней этих по огороду развелось..."],
	["Маршрутка опять не пришла.", "Говорят, её съел Король Слизней. Я не удивлён."],
	["Слышал? В лесу за деревней поселилось что-то большое.", "По ночам оттуда булькает."],
	["Внучек, покушай перед подвигом!", "...Ладно, держи хотя бы совет: лучники стреляют, держись от них сбоку."],
	["Хлеба нет. Молока нет. Слизни всё съели.", "Принеси хоть монет, что ли."],
	["Э, слышь, Иван, есть чё?", "Ладно, иди, герой. Только Короля этого завали."],
	["Вам письмо! От кого? Без подписи. Пахнет слизью.", "Король Слизней сидит на поляне в лесу, к юго-западу."],
	["Мяу.", "(Кажется, он хочет, чтобы ты спас Хатежино.)"],
]

var map_name := ""
var w := 0
var h := 0
var kinds := PackedByteArray()
var tilemap: TileMapLayer
var entities: Node2D
var player: Player
var enemies: Array = []
var npcs: Array = []
var pickups: Array = []
var projectiles: Array = []
var boss: Boss = null
var cave_cell := Vector2i(-1, -1)
var trigger_cooldown := 0.6
var _activate_t := 0.0
var _locked_msg_t := 0.0
var _leaving := false

func setup(name_: String, from_dungeon: bool) -> void:
	map_name = name_
	Game.current_map = name_
	var tex := load("res://maps/%s.png" % name_) as Texture2D
	var img := tex.get_image()
	if img.is_compressed():
		img.decompress()
	img.convert(Image.FORMAT_RGBA8)
	w = img.get_width()
	h = img.get_height()
	var data := img.get_data()
	kinds.resize(w * h)
	var cache := {}
	var markers: Array = []
	var spawn := Vector2i(-1, -1)
	var base_kind := MapPalette.DFLOOR if name_ == "dungeon" else MapPalette.GRASS
	for i in w * h:
		var rgb := (data[i * 4] << 16) | (data[i * 4 + 1] << 8) | data[i * 4 + 2]
		var v: int
		if cache.has(rgb):
			v = cache[rgb]
		else:
			v = MapPalette.lookup(rgb)
			cache[rgb] = v
		if v >= MapPalette.MARKER_BASE:
			var cell := Vector2i(i % w, i / w)
			if v - MapPalette.MARKER_BASE == MapPalette.M_SPAWN:
				spawn = cell
			else:
				markers.append([cell, v - MapPalette.MARKER_BASE])
			kinds[i] = 255
		else:
			kinds[i] = v
			if v == MapPalette.CAVE and cave_cell.x < 0:
				cave_cell = Vector2i(i % w, i / w)
			if v == MapPalette.LOCKED and Game.opened.has("%s:%d" % [name_, i]):
				kinds[i] = MapPalette.DFLOOR
	for i in w * h:
		if kinds[i] == 255:
			kinds[i] = _neighbor_floor(i % w, i / w, base_kind)
	_build_tilemap()
	entities = Node2D.new()
	entities.y_sort_enabled = true
	add_child(entities)
	player = Player.new()
	player.world = self
	var start := spawn
	if from_dungeon and cave_cell.x >= 0:
		start = cave_cell + Vector2i(0, 1)
	if start.x < 0:
		start = Vector2i(w / 2, h / 2)
	start = _nearest_walkable(start)
	player.position = cell_center(start)
	entities.add_child(player)
	player.set_camera_limits(w * T, h * T)
	_index_houses()
	_stream_tiles(-1)
	_spawn_queued(-1)
	var npc_i := 0
	var npc_info := _load_npc_info(name_)
	for m in markers:
		var cell: Vector2i = m[0]
		var pos := cell_center(cell)
		match m[1]:
			MapPalette.M_SLIME: spawn_enemy("slime", pos)
			MapPalette.M_GOBLIN: spawn_enemy("goblin", pos)
			MapPalette.M_ARCHER: spawn_enemy("archer", pos)
			MapPalette.M_BOSS:
				if not Game.boss_defeated:
					boss = Boss.new()
					boss.world = self
					boss.position = pos
					boss.arena = room_rect(cell)
					entities.add_child(boss)
			MapPalette.M_HEART, MapPalette.M_COIN, MapPalette.M_KEY:
				var id := "%s:%d,%d" % [name_, cell.x, cell.y]
				if not Game.collected.has(id):
					var kind_name: String = {MapPalette.M_HEART: "heart", MapPalette.M_COIN: "coin", MapPalette.M_KEY: "key"}[m[1]]
					var pk := spawn_pickup(kind_name, pos, false)
					pk.save_id = id
			MapPalette.M_NPC:
				var n := _add_npc(pos)
				var info: Dictionary = npc_info.get(cell, {})
				n.speaker = info.get("name", NPC_NAMES[npc_i % NPC_NAMES.size()])
				n.lines = info.get("lines", NPC_LINES[npc_i % NPC_LINES.size()])
				n.texture = Art.npc_textures[npc_i % Art.npc_textures.size()]
				npc_i += 1
			MapPalette.M_OLDMAN:
				var o := _add_npc(pos)
				o.speaker = "Старик"
				o.is_old_man = true
				o.texture = Art.old_man_texture
	for n in npcs:
		entities.add_child(n)
	if name_ == "overworld":
		_spawn_ambience()
	Sfx.play_music("dungeon" if name_ == "dungeon" else "overworld")
	_update_activation()

## Optional maps/<name>.json: {"npcs": [{"x", "y", "name", "lines"}]} keyed by marker cell.
func _load_npc_info(name_: String) -> Dictionary:
	var out := {}
	var path := "res://maps/%s.json" % name_
	if not FileAccess.file_exists(path):
		return out
	var data = JSON.parse_string(FileAccess.get_file_as_string(path))
	if data is Dictionary:
		for n in data.get("npcs", []):
			out[Vector2i(int(n["x"]), int(n["y"]))] = n
	return out

func _add_npc(pos: Vector2) -> NPC:
	var n := NPC.new()
	n.world = self
	n.position = pos
	npcs.append(n)
	return n

func _neighbor_floor(x: int, y: int, fallback: int) -> int:
	for d in [Vector2i(1, 0), Vector2i(-1, 0), Vector2i(0, 1), Vector2i(0, -1)]:
		var nx: int = x + d.x
		var ny: int = y + d.y
		if nx >= 0 and ny >= 0 and nx < w and ny < h:
			var k := kinds[ny * w + nx]
			if k != 255 and not MapPalette.is_solid(k) and k != MapPalette.CAVE and k != MapPalette.EXIT:
				return k
	return fallback

func _nearest_walkable(c: Vector2i) -> Vector2i:
	for r in range(0, 12):
		for dy in range(-r, r + 1):
			for dx in range(-r, r + 1):
				var t := c + Vector2i(dx, dy)
				var k := kind_at(t)
				if not MapPalette.is_solid(k) and k != MapPalette.CAVE and k != MapPalette.EXIT:
					return t
	return c

func cell_center(c: Vector2i) -> Vector2:
	return Vector2(c.x * T + T / 2, c.y * T + T / 2 + 3)

func kind_at(c: Vector2i) -> int:
	if c.x < 0 or c.y < 0 or c.x >= w or c.y >= h:
		return MapPalette.ROCK
	return kinds[c.y * w + c.x]

func _span(c: Vector2i) -> Vector2i:
	if MapPalette.is_solid(kind_at(c)):
		return Vector2i(c.x, c.x - 1)
	var a := c.x
	var b := c.x
	while a > 0 and not MapPalette.is_solid(kind_at(Vector2i(a - 1, c.y))):
		a -= 1
	while b < w - 1 and not MapPalette.is_solid(kind_at(Vector2i(b + 1, c.y))):
		b += 1
	return Vector2i(a, b)

## Pixel rect of the room around cell c: rows stay in the room while they are at least 6 tiles wide.
func room_rect(c: Vector2i) -> Rect2:
	var s := _span(c)
	var x0 := s.x
	var x1 := s.y
	var y0 := c.y
	var y1 := c.y
	for dir in [-1, 1]:
		var y: int = c.y + dir
		while y >= 0 and y < h:
			var sp := _span(Vector2i(c.x, y))
			if sp.y - sp.x + 1 < 6:
				break
			x0 = mini(x0, sp.x)
			x1 = maxi(x1, sp.y)
			y0 = mini(y0, y)
			y1 = maxi(y1, y)
			y += dir
	return Rect2(x0 * T, y0 * T, (x1 - x0 + 1) * T, (y1 - y0 + 1) * T)

func cell_of(pos: Vector2) -> Vector2i:
	return Vector2i(floori(pos.x / T), floori(pos.y / T))

# ---------------------------------------------------------------- tiles

func _load_meta() -> void:
	var path := "res://maps/%s.json" % map_name
	if FileAccess.file_exists(path):
		var data = JSON.parse_string(FileAccess.get_file_as_string(path))
		if data is Dictionary:
			meta = data
	# houses and props are placed for the generated PNG; a hand-made map of another size gets none
	var size: Array = meta.get("size", [])
	if size.size() != 2 or int(size[0]) != w or int(size[1]) != h:
		for key in ["houses", "gardens", "props", "flat_roofs", "power"]:
			meta.erase(key)

## Each house gets one roof colour; big buildings and the ones OSM tags as blocks get a flat roof.
func _compute_roofs() -> void:
	_load_meta()
	roof_style.resize(w * h)
	roof_style.fill(0)
	var flat_seeds := {}
	for c in meta.get("flat_roofs", []):
		flat_seeds[int(c[1]) * w + int(c[0])] = true
	var mpt: float = meta.get("meters_per_tile", 8.0)
	var flat_cells := int(400.0 / (mpt * mpt)) + 1
	var seen := PackedByteArray()
	seen.resize(w * h)
	for i in w * h:
		if seen[i] or not _is_house(i % w, i / w):
			continue
		var comp := PackedInt32Array([i])
		seen[i] = 1
		var j := 0
		var flat := false
		while j < comp.size():
			var c := comp[j]
			j += 1
			flat = flat or flat_seeds.has(c)
			var cx := c % w
			var cy := c / w
			for d in [Vector2i(1, 0), Vector2i(-1, 0), Vector2i(0, 1), Vector2i(0, -1)]:
				var nx: int = cx + d.x
				var ny: int = cy + d.y
				if _is_house(nx, ny) and not seen[ny * w + nx]:
					seen[ny * w + nx] = 1
					comp.append(ny * w + nx)
		var style := FLAT
		if not flat and comp.size() < flat_cells:
			var r := absi(i * 2654435761) % 100
			style = 0 if r < 34 else 1 if r < 54 else 2 if r < 74 else 3 if r < 87 else 4
		for c in comp:
			roof_style[c] = style

func _build_tilemap() -> void:
	_compute_roofs()
	var ts := TileSet.new()
	ts.tile_size = Vector2i(T, T)
	var src := TileSetAtlasSource.new()
	src.texture = Art.tiles_texture
	src.texture_region_size = Vector2i(T, T)
	ts.add_source(src, 0)
	for i in Art.tile_total:
		src.create_tile(Vector2i(i % Art.ATLAS_COLS, i / Art.ATLAS_COLS))
	tilemap = TileMapLayer.new()
	tilemap.tile_set = ts
	add_child(tilemap)
	decals = Node2D.new()
	add_child(decals)
	_cw = ceili(w / float(CHUNK))
	_painted.resize(_cw * ceili(h / float(CHUNK)))
	_painted.fill(0)

## The big map is painted lazily, chunk by chunk, around the player.
func _stream_tiles(budget: int) -> void:
	var c := cell_of(player.position) / CHUNK
	for r in range(0, 3):
		for cy in range(c.y - r, c.y + r + 1):
			for cx in range(c.x - r, c.x + r + 1):
				if maxi(absi(cx - c.x), absi(cy - c.y)) != r or cx < 0 or cy < 0 or cx >= _cw or cy * CHUNK >= h:
					continue
				var i := cy * _cw + cx
				if _painted[i]:
					continue
				_painted[i] = 1
				_house_queue.append_array(_chunk_houses.get(i, []))
				for y in range(cy * CHUNK, mini((cy + 1) * CHUNK, h)):
					for x in range(cx * CHUNK, mini((cx + 1) * CHUNK, w)):
						_paint(x, y)
				budget -= 1
				if budget == 0:
					return

func _run(x: int, y: int, dx: int, dy: int) -> int:
	var n := 1
	for s in [-1, 1]:
		var i := 1
		while i < 3 and _k(x + dx * i * s, y + dy * i * s) == MapPalette.FENCE:
			n += 1
			i += 1
	return n

## House sprites and vegetable patches from overworld.json, bucketed by chunk so
## they are drawn only when the player comes near.
func _index_houses() -> void:
	house_of.resize(w * h)
	house_of.fill(-1)
	_deco.resize(w * h)
	_deco.fill(0)
	var houses: Array = meta.get("houses", [])
	for i in houses.size():
		var hs: Array = houses[i]
		var x0 := int(hs[0])
		var y0 := int(hs[1])
		if int(hs[5]):
			continue
		for y in range(y0, y0 + int(hs[3])):
			for x in range(x0, x0 + int(hs[2])):
				house_of[y * w + x] = i
		_bucket(x0, y0, Vector2i(0, i))
	var gardens: Array = meta.get("gardens", [])
	for i in gardens.size():
		_bucket(int(gardens[i][0]), int(gardens[i][1]), Vector2i(1, i))

func _bucket(x: int, y: int, item: Vector2i) -> void:
	var ci := (y / CHUNK) * _cw + x / CHUNK
	if not _chunk_houses.has(ci):
		_chunk_houses[ci] = []
	_chunk_houses[ci].append(item)

## Builds queued sprites; a house costs 8 from the budget, anything else 1.
func _spawn_queued(budget: int) -> void:
	while budget != 0 and not _house_queue.is_empty():
		var item: Vector2i = _house_queue.pop_back()
		var i := item.y
		budget = maxi(0, budget - (8 if item.x == 0 else 1)) if budget > 0 else budget
		if item.x == 2:
			_spawn_prop(meta["props"][i])
			continue
		if item.x == 1:
			var g: Array = meta["gardens"][i]
			var gs := Sprite2D.new()
			gs.centered = false
			gs.texture = Art.garden_tex(int(g[2]), int(g[3]), absi(int(g[0]) * 7 + int(g[1])) % 6)
			gs.position = Vector2(int(g[0]) * T, int(g[1]) * T)
			decals.add_child(gs)
			continue
		var hs: Array = meta["houses"][i]
		var cw := int(hs[2])
		var ch := int(hs[3])
		var shed := int(hs[4]) == 1
		var door := int(hs[6]) - int(hs[0]) if int(hs[6]) >= 0 else -1
		var look := absi(int(hs[0]) * 92821 + int(hs[1]) * 68917) % 12
		var s := Sprite2D.new()
		s.centered = false
		s.texture = Art.house_tex(cw, ch, shed, door, look)
		s.offset = Vector2(0, -ch * T)
		s.position = Vector2(int(hs[0]) * T - 2, (int(hs[1]) + ch) * T)
		entities.add_child(s)
		if not shed and look % 5 != 0 and cw >= 3:
			var f := Fx.make("chimney", false)
			f.position = Vector2(int(cw * T * 0.7), Art.house_ridge(cw, ch, false) + 3 - ch * T)
			f.t = randf() * 3.0
			s.add_child(f)

func _k(x: int, y: int) -> int:
	if x < 0 or y < 0 or x >= w or y >= h:
		return -1
	return kinds[y * w + x]

func _green(k: int) -> bool:
	return k == MapPalette.GRASS or k == MapPalette.FLOWERS or k == MapPalette.TREE

## Neighbour mask (1 = N, 2 = E, 4 = S, 8 = W): bit set when the neighbour is "same".
func _mask(x: int, y: int, a: int, b := -2) -> int:
	var m := 0
	var n := [_k(x, y - 1), _k(x + 1, y), _k(x, y + 1), _k(x - 1, y)]
	for i in 4:
		if n[i] == -1 or n[i] == a or n[i] == b:
			m |= 1 << i
	return m

## Bits set where the neighbour is not grass-like (so no grass lip is drawn there).
func _mask_ground(x: int, y: int) -> int:
	var m := 0
	var n := [_k(x, y - 1), _k(x + 1, y), _k(x, y + 1), _k(x - 1, y)]
	for i in 4:
		if n[i] == -1 or not _green(n[i]):
			m |= 1 << i
	return m

func _visual(x: int, y: int) -> Vector2i:
	var k := kinds[y * w + x]
	var hsh := absi((x * 73856093) ^ (y * 19349663))
	if house_of.size() == w * h and house_of[y * w + x] >= 0 or _deco.size() == w * h and _deco[y * w + x]:
		return Art.tile("grass", hsh % 2)
	match k:
		MapPalette.GRASS:
			var up := _k(x, y - 1)
			if up == MapPalette.TREE or up == MapPalette.BUILDING or up == MapPalette.DOOR:
				return Art.tile("grass_shadow")
			return Art.tile("grass", [0, 0, 0, 0, 0, 1, 1, 2, 3, 4, 5, 5][hsh % 12])
		MapPalette.FLOWERS: return Art.tile("flowers", hsh % 2)
		MapPalette.ROAD: return Art.tile("road", _mask_ground(x, y))
		MapPalette.PATH: return Art.tile("path", _mask_ground(x, y))
		MapPalette.FIELD: return Art.tile("field", _mask_ground(x, y))
		MapPalette.SAND: return Art.tile("sand", _mask_ground(x, y))
		MapPalette.WATER: return Art.tile("water", _mask(x, y, MapPalette.WATER, MapPalette.BRIDGE))
		MapPalette.TREE: return Art.tile("tree", _mask(x, y, MapPalette.TREE))
		MapPalette.BUILDING:
			var below := _k(x, y + 1)
			var style: int = roof_style[y * w + x] if roof_style.size() == w * h else 0
			if below == MapPalette.BUILDING or below == MapPalette.DOOR:
				return Art.tile(ROOFS[style], _mask(x, y, MapPalette.BUILDING, MapPalette.DOOR))
			var open := (~_mask(x, y, MapPalette.BUILDING, MapPalette.DOOR) >> 3 & 1) | (~_mask(x, y, MapPalette.BUILDING, MapPalette.DOOR) & 2)
			if style == FLAT:
				return Art.tile("pwall", open)
			return Art.tile("wall", open | (4 if hsh % 3 == 0 else 0))
		MapPalette.DOOR:
			var m := _mask(x, y, MapPalette.BUILDING, MapPalette.DOOR)
			return Art.tile("door", ((~m >> 3) & 1) | (~m & 2))
		MapPalette.BRIDGE: return Art.tile("bridge")
		MapPalette.FENCE:
			# straight runs are picket fences, slanted and doubled OSM fences become hedges
			var fm := _mask(x, y, MapPalette.FENCE)
			var colour := absi(((x >> 4) * 7919) ^ ((y >> 4) * 104729)) % 4
			if fm & 5 == 0 and _run(x, y, 1, 0) >= 3:
				return Art.tile("fence", colour)
			if fm & 10 == 0 and _run(x, y, 0, 1) >= 3:
				return Art.tile("fence", colour | 4)
			return Art.tile("hedge", fm)
		MapPalette.RAIL: return Art.tile("rail")
		MapPalette.ROCK: return Art.tile("rock")
		MapPalette.DFLOOR: return Art.tile("dfloor")
		MapPalette.DWALL:
			var b := _k(x, y + 1)
			return Art.tile("dwall") if b != MapPalette.DWALL and b != MapPalette.ROCK else Art.tile("dwall_top")
		MapPalette.LOCKED: return Art.tile("locked")
		MapPalette.CAVE: return Art.tile("cave")
		MapPalette.EXIT: return Art.tile("exit")
	return Art.tile("grass")

func _paint(x: int, y: int) -> void:
	tilemap.set_cell(Vector2i(x, y), 0, _visual(x, y))

# ---------------------------------------------------------------- collision

func rect_solid(r: Rect2, projectile := false) -> bool:
	var x0 := floori(r.position.x / T)
	var x1 := floori((r.end.x - 0.01) / T)
	var y0 := floori(r.position.y / T)
	var y1 := floori((r.end.y - 0.01) / T)
	for y in range(y0, y1 + 1):
		for x in range(x0, x1 + 1):
			var k := kind_at(Vector2i(x, y))
			if projectile and (k == MapPalette.WATER or k == MapPalette.FENCE):
				continue
			if MapPalette.is_solid(k) or _deco_at(x, y):
				return true
	return false

func _deco_at(x: int, y: int) -> bool:
	return x >= 0 and y >= 0 and x < w and y < h and _deco.size() == w * h and _deco[y * w + x] == 1

func rect_blocked(r: Rect2, who: Node) -> bool:
	if rect_solid(r):
		return true
	if who is Enemy or who is Boss:
		var k := kind_at(cell_of(r.get_center()))
		if k == MapPalette.CAVE or k == MapPalette.EXIT:
			return true
	for n in npcs:
		if n != who and n.feet_rect().intersects(r):
			return true
	return false

# ---------------------------------------------------------------- spawning

func spawn_enemy(kind: String, pos: Vector2) -> Enemy:
	var e := Enemy.new()
	e.setup(kind)
	e.world = self
	e.position = pos
	enemies.append(e)
	entities.add_child(e)
	return e

func spawn_pickup(kind: String, pos: Vector2, temporary: bool) -> Pickup:
	var p := Pickup.new()
	p.world = self
	p.kind = kind
	p.temporary = temporary
	p.position = pos
	pickups.append(p)
	entities.add_child(p)
	return p

func spawn_projectile(pos: Vector2, vel: Vector2, kind: String, dmg: int) -> void:
	var pr := Projectile.new()
	pr.world = self
	pr.position = pos
	pr.vel = vel
	pr.kind = kind
	pr.damage = dmg
	projectiles.append(pr)
	entities.add_child(pr)

func spawn_fx(fx_name: String, pos: Vector2, flip := false, z := 5) -> Fx:
	var f := Fx.make(fx_name, flip)
	f.position = pos
	f.z_index = z
	add_child(f)
	return f

# ---------------------------------------------------------------- interaction

func sword_hit(r: Rect2, pl: Player) -> void:
	for e in enemies.duplicate():
		if is_instance_valid(e) and not pl.swing_hits.has(e.get_instance_id()) and e.hurt_rect().intersects(r):
			pl.swing_hits[e.get_instance_id()] = true
			e.hurt(1, pl.position)
	if boss and is_instance_valid(boss) and not pl.swing_hits.has(boss.get_instance_id()) and boss.hurt_rect().intersects(r):
		pl.swing_hits[boss.get_instance_id()] = true
		boss.hurt(1, pl.position)
	for pr in projectiles.duplicate():
		if is_instance_valid(pr) and pr.rect().intersects(r):
			pr.destroy()

func try_interact(pl: Player) -> void:
	var probe := pl.position + pl.facing * 12.0
	var best: NPC = null
	var bd := 18.0
	for n in npcs:
		var d: float = n.position.distance_to(probe)
		if d < bd:
			best = n
			bd = d
	if best == null:
		return
	var dlg = Game.main.dialog
	if best.is_old_man:
		if not Game.has_sword:
			dlg.open("Старик", [
				"Иван! Наконец-то ты проснулся.",
				"Пока ты спал, Король Слизней поселился в лесу за Хатежино.",
				"Его слизни уже лезут на наши улицы!",
				"Опасно идти одному! Возьми это.",
			], func():
				Game.has_sword = true
				Sfx.play("item")
				Game.message("Получен МИКРОФОН!  Атака: J / Пробел"))
		else:
			dlg.open("Старик", [
				"Король Слизней сидит на поляне в лесу, к юго-западу от деревни.",
				"Иди по улицам на юго-запад, а там по лесной тропинке.",
			])
	else:
		dlg.open(best.speaker, best.lines)

func _unlock(start: Vector2i) -> void:
	var queue: Array = [start]
	var seen := {}
	while not queue.is_empty():
		var c: Vector2i = queue.pop_back()
		if seen.has(c) or kind_at(c) != MapPalette.LOCKED:
			continue
		seen[c] = true
		var i := c.y * w + c.x
		kinds[i] = MapPalette.DFLOOR
		Game.opened["%s:%d" % [map_name, i]] = true
		for d in [Vector2i(1, 0), Vector2i(-1, 0), Vector2i(0, 1), Vector2i(0, -1)]:
			queue.append(c + d)
	for c in seen:
		for dy in range(-1, 2):
			var cc: Vector2i = c + Vector2i(0, dy)
			if cc.y >= 0 and cc.y < h:
				_paint(cc.x, cc.y)

func _check_locked() -> void:
	var r := player.feet_rect().grow(3.0)
	for y in range(floori(r.position.y / T), floori(r.end.y / T) + 1):
		for x in range(floori(r.position.x / T), floori(r.end.x / T) + 1):
			var c := Vector2i(x, y)
			if kind_at(c) == MapPalette.LOCKED:
				if Game.keys > 0:
					Game.keys -= 1
					_unlock(c)
					Sfx.play("door")
					Game.message("Дверь открыта!")
				elif _locked_msg_t <= 0.0:
					_locked_msg_t = 2.5
					Game.message("Заперто. Нужен ключ.")
				return

func on_boss_defeated(pos: Vector2) -> void:
	Game.message("Король Слизней повержен!")
	for pr in projectiles.duplicate():
		pr.destroy()
	spawn_pickup("container", pos, false)
	after(3.5, func(): Game.main.victory())

## Timer owned by this world: it pauses with the world and dies with it.
func after(sec: float, cb: Callable) -> void:
	var t := Timer.new()
	t.one_shot = true
	t.wait_time = sec
	t.timeout.connect(cb)
	add_child(t)
	t.start()

# ---------------------------------------------------------------- ambience

var post: ShaderMaterial
var meta := {}
var roof_style := PackedByteArray()
var house_of := PackedInt32Array()
var _deco := PackedByteArray()
var _chunk_houses := {}
var _house_queue: Array = []
var decals: Node2D
const SOLID_PROPS := ["apple_tree", "birch", "well", "stork_nest", "haystack", "woodpile", "barrel", "doghouse", "bush", "stump"]
const CHUNK := 32
var _cw := 0
var _painted := PackedByteArray()
const ROOFS := ["roof", "roof_brown", "roof_grey", "roof_green", "roof_blue", "flat"]
const FLAT := 5
var _bird_t := 4.0

func _spawn_ambience() -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = 7
	var flowers := []
	for i in w * h:
		if kinds[i] == MapPalette.FLOWERS:
			flowers.append(i)
	for k in mini(70, flowers.size()):
		var i: int = flowers[rng.randi() % flowers.size()]
		var f := spawn_fx("butterfly", cell_center(Vector2i(i % w, i / w)) + Vector2(0, -6), rng.randf() < 0.5, 6)
		f.t = rng.randf() * 3.0
	_spawn_chimneys(rng)
	_spawn_power()
	_spawn_props()
	var layer := CanvasLayer.new()
	layer.layer = 5
	var rect := ColorRect.new()
	rect.set_anchors_preset(Control.PRESET_FULL_RECT)
	rect.mouse_filter = Control.MOUSE_FILTER_IGNORE
	post = ShaderMaterial.new()
	post.shader = preload("res://scripts/post.gdshader")
	rect.material = post
	layer.add_child(rect)
	add_child(layer)

## Props are solid from the start but get their sprite when their chunk is painted.
func _spawn_props() -> void:
	var props: Array = meta.get("props", [])
	for i in props.size():
		var p: Array = props[i]
		if p[0] in SOLID_PROPS:
			_deco[int(p[2]) * w + int(p[1])] = 1
		_bucket(int(p[1]), int(p[2]), Vector2i(2, i))
	for c in _painted.size():
		if _painted[c]:
			_house_queue.append_array(_chunk_houses.get(c, []).filter(func(v): return v.x == 2))
	_spawn_queued(-1)

func _spawn_prop(p: Array) -> void:
	var tex: Texture2D = Art.props.get(p[0])
	if tex == null:
		return
	var s := Sprite2D.new()
	s.texture = tex
	s.centered = false
	s.offset = Vector2(-tex.get_width() / 2, -tex.get_height() + 2)
	s.position = Vector2(int(p[1]) * T + T / 2, int(p[2]) * T + T - 2)
	entities.add_child(s)

## Utility poles and sagging wires along the OSM power lines.
func _spawn_power() -> void:
	for line in meta.get("power", []):
		var tall: bool = line["kind"] == "line"
		var tex: Texture2D = Art.pylon_tex if tall else Art.pole_tex
		var tops := []
		for c in line["pts"]:
			var cell := Vector2i(int(c[0]), int(c[1]))
			var base := cell_center(cell) + Vector2(0, 2)
			tops.append(base + Vector2(0, -tex.get_height() + 3))
			var k := kind_at(cell)
			if k == MapPalette.WATER or k == MapPalette.BUILDING or k == MapPalette.DOOR:
				continue
			var s := Sprite2D.new()
			s.texture = tex
			s.centered = false
			s.offset = Vector2(-tex.get_width() / 2, -tex.get_height())
			s.position = base
			entities.add_child(s)
		for i in tops.size() - 1:
			var a: Vector2 = tops[i]
			var b: Vector2 = tops[i + 1]
			var wire := Line2D.new()
			wire.width = 1.0
			wire.default_color = Color(0.12, 0.1, 0.12, 0.75)
			wire.z_index = 4
			var n := 12
			var sag := clampf(a.distance_to(b) * 0.06, 2.0, 10.0)
			for j in n + 1:
				var u := j / float(n)
				wire.add_point(a.lerp(b, u) + Vector2(0, sag * 4.0 * u * (1.0 - u)))
			add_child(wire)

func _is_house(x: int, y: int) -> bool:
	var k := _k(x, y)
	return k == MapPalette.BUILDING or k == MapPalette.DOOR

## One smoking chimney on the top row of most roofs.
func _spawn_chimneys(rng: RandomNumberGenerator) -> void:
	var under := tilemap.get_index() + 1
	for y in range(1, h - 1):
		for x in range(1, w):
			if not _is_house(x, y) or _is_house(x, y - 1) or not _is_house(x, y + 1) or _is_house(x - 1, y) and not _is_house(x - 1, y - 1):
				continue
			if _is_house(x - 1, y) or roof_style[y * w + x] == FLAT or house_of[y * w + x] >= 0:
				continue
			var run := 0
			while _is_house(x + run, y) and not _is_house(x + run, y - 1):
				run += 1
			if run < 2 or rng.randf() > 0.7:
				continue
			var cx := x + (run * 2) / 3
			var f := spawn_fx("chimney", Vector2(cx * T + 8, y * T + 11), false, 0)
			f.t = rng.randf() * 3.0
			move_child(f, under)

func _update_ambience(delta: float) -> void:
	if post == null:
		return
	var c := player.cam.get_screen_center_position()
	post.set_shader_parameter("cam_pos", c)
	_bird_t -= delta
	if _bird_t <= 0.0:
		_bird_t = randf_range(5.0, 11.0)
		var left := randf() < 0.5
		var b := spawn_fx("bird", c + Vector2(-200.0 if left else 200.0, randf_range(-70.0, 20.0)), not left, 30)
		b.vel = Vector2(70.0 if left else -70.0, randf_range(-8.0, 8.0))
		b.life = 6.0

# ---------------------------------------------------------------- loop

func _update_activation() -> void:
	if player == null:
		return
	var pp := player.position
	for e in enemies:
		e.active = e.position.distance_squared_to(pp) < 300.0 * 300.0

func _process(delta: float) -> void:
	if player != null:
		_stream_tiles(2)
		_spawn_queued(24)
	if player == null or player.dead or _leaving:
		return
	_update_ambience(delta)
	_activate_t -= delta
	if _activate_t <= 0.0:
		_activate_t = 0.25
		_update_activation()
	_locked_msg_t -= delta
	_check_locked()
	trigger_cooldown -= delta
	if trigger_cooldown > 0.0:
		return
	var k := kind_at(cell_of(player.position))
	if k == MapPalette.CAVE:
		if Game.has_sword:
			_leave("dungeon", false)
		else:
			trigger_cooldown = 1.0
			player.knock = Vector2(0, 160)
			Game.message("Без микрофона туда лучше не соваться...")
	elif k == MapPalette.EXIT:
		_leave("overworld", true)

func _leave(target: String, from_dungeon: bool) -> void:
	_leaving = true
	Sfx.play("warp")
	Game.main.call_deferred("enter_world", target, from_dungeon)
