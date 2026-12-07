class_name World
extends Node3D
## Мир: полотно земли, свет, подгрузка чанков 64x64 м вокруг игрока, сущности чанков.

const LOAD_R := 58.0
const UNLOAD_R := 84.0
const WIND := {"tall": [1.0, 0.13], "reed": [1.3, 0.1], "sunflower": [1.6, 0.05], "flower0": [0.4, 0.05], "flower1": [0.4, 0.05], "flower2": [0.4, 0.05], "flower3": [0.4, 0.05]}
const SWAY := ["tree", "oak", "pine", "birch", "apple"]

var level: Level
var headless := false
var player: Node3D
var loaded := {}      # ключ -> Node3D чанка (или null без графики)
var pending := {}
var ents := {}        # ключ -> [узлы сущностей]
var dead := {}        # id убитых врагов и разбитых горшков
var enemies: Array = []
var npcs: Array = []
var liftables: Array = []
var boss: Node3D
var sun: DirectionalLight3D
var env: Environment
var _done := []
var _mutex := Mutex.new()
var _mats := {}
var _center := Vector3(-1e9, 0, 0)
var _static_mat: ShaderMaterial


func setup(lv: Level) -> void:
	level = lv
	headless = DisplayServer.get_name() == "headless"
	_make_light()
	if not headless:
		_make_ground()


func _tex(path: String) -> ImageTexture:
	var img := Image.new()
	img.load_png_from_buffer(FileAccess.get_file_as_bytes(path))
	return ImageTexture.create_from_image(img)


func _make_ground() -> void:
	var m := ShaderMaterial.new()
	m.shader = load("res://shaders/ground.gdshader")
	m.set_shader_parameter("land", _tex("res://levels/land.png"))
	m.set_shader_parameter("road", _tex("res://levels/road.png"))
	m.set_shader_parameter("mask", _tex("res://levels/mask.png"))
	m.set_shader_parameter("map_size", Vector2(level.w, level.h))
	var pm := PlaneMesh.new()
	pm.size = Vector2(level.w, level.h)
	var g := MeshInstance3D.new()
	g.mesh = pm
	g.material_override = m
	g.position = Vector3(level.w * 0.5, 0, level.h * 0.5)
	g.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	g.extra_cull_margin = 16000
	add_child(g)
	# за краем карты — тёмный лес до горизонта
	var out := MeshInstance3D.new()
	var pm2 := PlaneMesh.new()
	pm2.size = Vector2(level.w + 600, level.h + 600)
	out.mesh = pm2
	var sm := StandardMaterial3D.new()
	sm.albedo_color = Color(0.2, 0.42, 0.22)
	sm.roughness = 0.9
	out.material_override = sm
	out.position = Vector3(level.w * 0.5, -0.05, level.h * 0.5)
	add_child(out)
	_static_mat = ShaderMaterial.new()
	_static_mat.shader = load("res://shaders/toon_clay.gdshader")
	_static_mat.set_shader_parameter("roughness", 0.55)
	_static_mat.set_shader_parameter("rim", 0.3)
	_build_arena()


## Толстая каменная стена вокруг поляны босса с проходом со стороны тропы.
func _build_arena() -> void:
	if headless:
		return
	var r := level.boss_r + 1.2
	var glb := Glb.has("wall")
	var n := int(round(TAU * r / 2.3)) if glb else 44
	var k := MeshKit.new()
	var xfs: Array[Transform3D] = []
	var top := Color(0.86, 0.74, 0.5)
	var side := Color(0.62, 0.4, 0.26)
	for i in n:
		var a := TAU * i / n
		if absf(angle_difference(a, level.boss_gate)) < level.boss_gate_w + PI / n:
			continue
		var p := level.boss + Vector3(cos(a), 0, sin(a)) * r
		var len := TAU * r / n + 0.12
		var xf := Transform3D(Basis(Vector3.UP, -a + PI * 0.5), p)
		if glb:
			xfs.append(xf * Transform3D(Basis.from_scale(Vector3(len / 2.4 + 0.03, 1.35, 1.9)), Vector3.ZERO))
		else:
			k.box(xf * MeshKit.at(Vector3(0, 0.55, 0)), Vector3(len, 1.1, 2.2), side.darkened(0.08 * (i % 2)), 0.1)
			k.box(xf * MeshKit.at(Vector3(0, 1.3, 0)), Vector3(len - 0.06, 0.5, 2.5), top.lightened(0.06 * (i % 3)), 0.16)
	for s in [-1.0, 1.0]:
		var a: float = level.boss_gate + s * (level.boss_gate_w + PI / n)
		var p := level.boss + Vector3(cos(a), 0, sin(a)) * r
		if glb:
			xfs.append(Transform3D(Basis(Vector3.UP, -a) * Basis.from_scale(Vector3(1.25, 2.2, 1.5)), p))
		else:
			k.box(MeshKit.at(p + Vector3(0, 1.0, 0), -a), Vector3(2.9, 2.0, 1.5), side, 0.15)
			k.box(MeshKit.at(p + Vector3(0, 2.2, 0), -a), Vector3(3.2, 0.5, 1.8), top, 0.18)
	if glb:
		var mm := MultiMesh.new()
		mm.transform_format = MultiMesh.TRANSFORM_3D
		mm.mesh = Glb.mesh("wall")
		mm.instance_count = xfs.size()
		for i in xfs.size():
			mm.set_instance_transform(i, xfs[i])
		var mmi := MultiMeshInstance3D.new()
		mmi.multimesh = mm
		var m: ShaderMaterial = _static_mat.duplicate()
		m.set_shader_parameter("albedo_tex", Glb.texture("wall"))
		mmi.material_override = m
		add_child(mmi)
		return
	var mi := MeshInstance3D.new()
	mi.mesh = k.commit()
	mi.material_override = _static_mat
	add_child(mi)


func _make_light() -> void:
	sun = DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-52, -38, 0)
	sun.light_color = Color(1.0, 0.95, 0.84)
	sun.light_energy = 1.5
	sun.shadow_enabled = true
	sun.shadow_blur = 2.2
	sun.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_2_SPLITS
	sun.directional_shadow_max_distance = 80.0
	sun.shadow_bias = 0.04
	sun.shadow_normal_bias = 1.2
	add_child(sun)
	env = Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color(0.5, 0.78, 0.95)
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color(0.78, 0.86, 1.0)
	env.ambient_light_energy = 0.5
	env.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	env.tonemap_white = 1.6
	env.ssao_enabled = true
	env.ssao_radius = 1.2
	env.ssao_intensity = 1.6
	env.glow_enabled = true
	env.glow_intensity = 0.15
	env.glow_bloom = 0.0
	env.adjustment_enabled = true
	env.adjustment_saturation = 1.12
	env.adjustment_contrast = 1.04
	var we := WorldEnvironment.new()
	we.environment = env
	add_child(we)


func _process(_dt: float) -> void:
	if player:
		stream(player.position)
	_finish_some(2)


## Вернуть врагов, горшки и предметы на места (новая игра, повтор после гибели).
func reset_entities() -> void:
	for k in ents.keys():
		for e in ents[k]:
			if is_instance_valid(e):
				e.free()
		_spawn_entities(k)
	for e in enemies.duplicate():
		if is_instance_valid(e) and e.get("kind") == "mini":
			e.free()


## Подгрузить чанки вокруг точки и выгрузить дальние.
func stream(center: Vector3, force := false) -> void:
	if not force and center.distance_to(_center) < 6.0:
		return
	_center = center
	var c := Level.CHUNK
	var x0 := maxi(0, int((center.x - LOAD_R) / c))
	var x1 := mini(level.cw - 1, int((center.x + LOAD_R) / c))
	var z0 := maxi(0, int((center.z - LOAD_R) / c))
	var z1 := mini(level.ch - 1, int((center.z + LOAD_R) / c))
	for cz in range(z0, z1 + 1):
		for cx in range(x0, x1 + 1):
			var k := level.key(cx, cz)
			if loaded.has(k) or pending.has(k) or _dist(center, cx, cz) > LOAD_R:
				continue
			_spawn_entities(k)
			if headless:
				loaded[k] = null
			else:
				pending[k] = true
				WorkerThreadPool.add_task(_build.bind(cx, cz))
	for k in loaded.keys():
		if _dist(center, k % 1024, k / 1024) > UNLOAD_R:
			if loaded[k] != null:
				loaded[k].queue_free()
			loaded.erase(k)
			for e in ents.get(k, []):
				if is_instance_valid(e):
					e.queue_free()
			ents.erase(k)


func _dist(p: Vector3, cx: int, cz: int) -> float:
	var c := Level.CHUNK
	var dx := maxf(maxf(cx * c - p.x, p.x - (cx + 1) * c), 0.0)
	var dz := maxf(maxf(cz * c - p.z, p.z - (cz + 1) * c), 0.0)
	return sqrt(dx * dx + dz * dz)


## Дождаться всех чанков вокруг точки (для старта и скриншотов).
func stream_now(center: Vector3) -> void:
	stream(center, true)
	while not pending.is_empty():
		_finish_some(100)
		if not pending.is_empty():
			OS.delay_msec(5)


static func _hash(x: int, z: int) -> int:
	var h := (x * 73856093) ^ (z * 19349663)
	h = (h ^ (h >> 13)) * 1274126177
	return (h ^ (h >> 16)) & 0x7fffffff


## Работает в потоке: собирает геометрию чанка.
func _build(cx: int, cz: int) -> void:
	var st := MeshKit.new()
	var signs := []
	var b: Dictionary = level.chunks.get(level.key(cx, cz), {})
	for bd in b.get("b", []):
		signs.append_array(Props.building(st, bd))
	for f in b.get("f", []):
		Props.fence(st, f)
	for p in b.get("p", []):
		Props.prop(st, p)
	for w in b.get("w", []):
		Props.pole(st, w)
	for r in b.get("r", []):
		Props.road_detail(st, r)
	var mm := {}
	var cells := {}
	var c := Level.CHUNK
	for z in range(cz * c, mini((cz + 1) * c, level.h)):
		var row := z * level.w
		for x in range(cx * c, mini((cx + 1) * c, level.w)):
			var d := level.deco[row + x]
			if d == 0:
				continue
			var h := _hash(x, z)
			var kind := ""
			var n := 1
			var sc := 0.85 + (h % 100) / 250.0
			match d:
				Level.Deco.TREE: kind = "tree"
				Level.Deco.PINE: kind = "pine"
				Level.Deco.BUSH: kind = "bush"
				Level.Deco.TALL:
					kind = "tall"
					n = 4
				Level.Deco.FLOWER: kind = "flower%d" % ((h >> 8) % 4)
				Level.Deco.ROCK: kind = "rock"
				Level.Deco.STUMP: kind = "stump"
				Level.Deco.REED: kind = "reed"
				Level.Deco.BIRCH: kind = "birch"
				Level.Deco.APPLE: kind = "apple"
				Level.Deco.OAK: kind = "oak"
				Level.Deco.SUNFLOWER: kind = "sunflower"
				Level.Deco.BERRY: kind = "berry"
			if kind == "":
				continue
			if not mm.has(kind):
				mm[kind] = PackedFloat32Array()
			var buf: PackedFloat32Array = mm[kind]
			var first := buf.size() / 12
			for i in n:
				var hh := _hash(x + i * 131, z + i * 71)
				var px := x + 0.5 + ((hh % 97) / 97.0 - 0.5) * (0.9 if n > 1 else 0.5)
				var pz := z + 0.5 + (((hh >> 7) % 97) / 97.0 - 0.5) * (0.9 if n > 1 else 0.5)
				var a := (hh % 628) / 100.0
				var s := sc * (1.0 + i * 0.08)
				var ca := cos(a) * s
				var sa := sin(a) * s
				buf.append_array([ca, 0.0, sa, px, 0.0, s, 0.0, 0.0, -sa, 0.0, ca, pz])
			if d == Level.Deco.TALL or d == Level.Deco.BUSH or d == Level.Deco.BERRY or d == Level.Deco.FLOWER or d == Level.Deco.SUNFLOWER:
				cells[row + x] = [kind, first, n]
	_mutex.lock()
	_done.append({"cx": cx, "cz": cz, "st": st, "signs": signs, "mm": mm, "cells": cells})
	_mutex.unlock()


func _finish_some(limit: int) -> void:
	for i in limit:
		_mutex.lock()
		var d = _done.pop_front() if not _done.is_empty() else null
		_mutex.unlock()
		if d == null:
			return
		_finish(d)


func _wind_mat(kind: String) -> ShaderMaterial:
	if not _mats.has(kind):
		var m := ShaderMaterial.new()
		if WIND.has(kind):
			m.shader = load("res://shaders/grass_wind.gdshader")
			m.set_shader_parameter("height", WIND[kind][0])
			m.set_shader_parameter("amp", WIND[kind][1])
		else:
			m.shader = load("res://shaders/toon_clay.gdshader")
			m.set_shader_parameter("roughness", 0.6)
			m.set_shader_parameter("rim", 0.45)
			m.set_shader_parameter("sway", 0.035 if kind in SWAY else 0.0)
			if Flora.glb_name(kind) != "":
				m.set_shader_parameter("albedo_tex", Glb.texture(Flora.glb_name(kind)))
		_mats[kind] = m
	return _mats[kind]


func _finish(d: Dictionary) -> void:
	var k := level.key(d.cx, d.cz)
	if not pending.has(k):
		return
	pending.erase(k)
	var node := Node3D.new()
	node.name = "chunk_%d_%d" % [d.cx, d.cz]
	var st: MeshKit = d.st
	if not st.is_empty():
		var mi := MeshInstance3D.new()
		mi.mesh = st.commit()
		mi.material_override = _static_mat
		node.add_child(mi)
	var mms := {}
	for kind in d.mm:
		var buf: PackedFloat32Array = d.mm[kind]
		var m := MultiMesh.new()
		m.transform_format = MultiMesh.TRANSFORM_3D
		m.mesh = Flora.mesh(kind)
		m.instance_count = buf.size() / 12
		m.buffer = buf
		var mmi := MultiMeshInstance3D.new()
		mmi.multimesh = m
		mmi.material_override = _wind_mat(kind)
		if Flora.glb_name(kind) in ["tree", "bush"]:
			mmi.set_instance_shader_parameter("tint", Color(0.75, 1.3, 0.7))
		if WIND.has(kind):
			mmi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		node.add_child(mmi)
		mms[kind] = m
	for s in d.signs:
		var l := Label3D.new()
		l.text = s[0]
		l.font_size = 96
		l.pixel_size = 0.0065
		l.outline_size = 0
		l.modulate = Color.WHITE
		l.position = s[1]
		l.rotation.y = s[2]
		l.shaded = false
		node.add_child(l)
	node.set_meta("mms", mms)
	node.set_meta("cells", d.cells)
	add_child(node)
	loaded[k] = node


## Срезать траву и кусты в круге. Возвращает число срезанных клеток.
func cut(pos: Vector3, r: float) -> int:
	var n := 0
	for z in range(int(pos.z - r), int(pos.z + r) + 1):
		for x in range(int(pos.x - r), int(pos.x + r) + 1):
			if not level.inside(x, z) or Vector2(x + 0.5 - pos.x, z + 0.5 - pos.z).length() > r:
				continue
			var i := z * level.w + x
			var d := level.deco[i]
			if d != Level.Deco.TALL and d != Level.Deco.BUSH and d != Level.Deco.BERRY and d != Level.Deco.FLOWER and d != Level.Deco.SUNFLOWER:
				continue
			level.deco[i] = 0
			n += 1
			var c := Vector3(x + 0.5, 0.3, z + 0.5)
			var node = loaded.get(level.key_at(x, z))
			if node != null:
				var cell = node.get_meta("cells").get(i)
				if cell != null:
					var m: MultiMesh = node.get_meta("mms")[cell[0]]
					for j in cell[2]:
						m.set_instance_transform(cell[1] + j, Transform3D(Basis.from_scale(Vector3.ONE * 0.001), Vector3(x, -5, z)))
				Fx.leaves(self, c, Color(0.3, 0.7, 0.25))
			var h := _hash(x * 7 + 3, z * 5 + 1) % 100
			if d == Level.Deco.TALL or d == Level.Deco.BUSH:
				if h < 9:
					spawn_pickup("coin", c)
				elif h < 12:
					spawn_pickup("heart", c)
	return n


func _spawn_entities(k: int) -> void:
	var list := []
	for e in level.chunks.get(k, {}).get("e", []):
		var id: String = e[4]
		if dead.has(id) or Game.collected.has(id):
			continue
		var pos := Vector3(e[2], 0, e[3])
		var node: Node3D = null
		match e[0]:
			"enemy":
				node = spawn_enemy(e[1], pos, id)
			"pickup":
				node = spawn_pickup(e[1], pos, id)
			"pot":
				node = Liftable.new()
				node.setup(self, e[1], pos, id)
				add_child(node)
			"npc":
				node = Npc.new()
				node.setup(self, e[1], false)
				add_child(node)
			"oldman":
				node = Npc.new()
				node.setup(self, e[1], true)
				add_child(node)
		if node != null:
			list.append(node)
	ents[k] = list


func spawn_enemy(kind: String, pos: Vector3, id := "") -> Node3D:
	var e := Enemy.new()
	e.setup(self, kind, pos, id)
	add_child(e)
	return e


func spawn_pickup(kind: String, pos: Vector3, id := "") -> Node3D:
	var p := Pickup.new()
	p.setup(self, kind, pos, id)
	add_child(p)
	return p


func nearest_enemy(pos: Vector3, max_d := 1e9) -> Node3D:
	var best: Node3D = null
	for e in enemies:
		if is_instance_valid(e) and e.hp > 0:
			var d: float = e.position.distance_to(pos)
			if d < max_d:
				max_d = d
				best = e
	return best
