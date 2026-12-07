class_name Level
extends RefCounted
## Данные уровня: вектор из JSON и три сетки по 1 байту на квадратный метр (земля, растительность, препятствия).

const CHUNK := 64
const G_GRASS := 0
const G_FOREST := 1
const G_FIELD := 2
const G_WATER := 6
enum Deco { NONE, TREE, PINE, BUSH, TALL, FLOWER, ROCK, STUMP, REED, BIRCH, APPLE, OAK, SUNFLOWER, BERRY }

var w := 0
var h := 0
var cw := 0
var ch := 0
var ground: PackedByteArray
var deco: PackedByteArray
var solid: PackedByteArray
var data := {}
var spawn := Vector3.ZERO
var boss := Vector3.ZERO
var boss_r := 15.0
var boss_gate := 0.0
var boss_gate_w := 0.3
var chunks := {}   # ключ чанка -> {"b": дома, "f": заборы, "p": реквизит, "w": опоры, "r": отрезки дорог, "e": сущности}


func load_level(path := "res://levels/khatezhino.json") -> bool:
	var txt := FileAccess.get_file_as_string(path)
	if txt.is_empty():
		push_error("нет файла уровня " + path)
		return false
	data = JSON.parse_string(txt)
	w = int(data.size[0])
	h = int(data.size[1])
	cw = ceili(float(w) / CHUNK)
	ch = ceili(float(h) / CHUNK)
	var raw := FileAccess.get_file_as_bytes(path.get_base_dir().path_join(data.grid)).decompress_dynamic(-1, FileAccess.COMPRESSION_DEFLATE)
	if raw.size() != w * h * 3:
		push_error("сетка уровня повреждена")
		return false
	ground = raw.slice(0, w * h)
	deco = raw.slice(w * h, w * h * 2)
	solid = raw.slice(w * h * 2)
	spawn = Vector3(data.spawn[0], 0, data.spawn[1])
	boss = Vector3(data.boss.x, 0, data.boss.z)
	boss_r = data.boss.r
	boss_gate = data.boss.get("gate", 0.0)
	boss_gate_w = data.boss.get("gate_w", 0.3)
	_index()
	return true


func key(cx: int, cz: int) -> int:
	return cz * 1024 + cx


func key_at(x: float, z: float) -> int:
	return key(clampi(int(x) / CHUNK, 0, cw - 1), clampi(int(z) / CHUNK, 0, ch - 1))


func _bucket(x: float, z: float) -> Dictionary:
	var k := key_at(x, z)
	if not chunks.has(k):
		chunks[k] = {"b": [], "f": [], "p": [], "w": [], "r": [], "e": []}
	return chunks[k]


func _index() -> void:
	for b in data.buildings:
		var c: Array = b.c if b.has("c") else b.p[0]
		_bucket(c[0], c[1]).b.append(b)
	for f in data.fences:
		_bucket(f.p[0][0], f.p[0][1]).f.append(f)
	for p in data.props:
		_bucket(p[1], p[2]).p.append(p)
	for line in data.power:
		var pts: Array = line.p
		for i in pts.size():
			var nxt = pts[i + 1] if i + 1 < pts.size() else null
			_bucket(pts[i][0], pts[i][1]).w.append([line.k, pts[i], nxt])
	for r in data.roads:
		if r.k != "m6" and r.k != "rail" and not (r.k == "asph" and r.w >= 6.5):
			continue
		var pts: Array = r.p
		for i in pts.size() - 1:
			var a := Vector2(pts[i][0], pts[i][1])
			var b := Vector2(pts[i + 1][0], pts[i + 1][1])
			var n := maxi(1, int(a.distance_to(b) / 24.0))
			for j in n:
				var p0 := a.lerp(b, float(j) / n)
				var p1 := a.lerp(b, float(j + 1) / n)
				_bucket(p0.x, p0.y).r.append([r.k, p0, p1, r.w])
	var id := 0
	for e in data.enemies:
		_bucket(e[1], e[2]).e.append(["enemy", e[0], e[1], e[2], "e%d" % id])
		id += 1
	for p in data.pickups:
		_bucket(p[1], p[2]).e.append(["pickup", p[0], p[1], p[2], "p%d" % id])
		id += 1
	for p in data.pots:
		_bucket(p[1], p[2]).e.append(["pot", p[0], p[1], p[2], "o%d" % id])
		id += 1
	for n in data.npcs:
		_bucket(n.x, n.z).e.append(["npc", n, n.x, n.z, "n%d" % id])
		id += 1
	var om: Dictionary = data.oldman
	_bucket(om.x, om.z).e.append(["oldman", om, om.x, om.z, "oldman"])


func inside(x: int, z: int) -> bool:
	return x >= 0 and z >= 0 and x < w and z < h


func is_solid(x: int, z: int) -> bool:
	return not inside(x, z) or solid[z * w + x] != 0


func set_solid(x: int, z: int, v: bool) -> void:
	if inside(x, z):
		solid[z * w + x] = 1 if v else 0


func ground_at(x: float, z: float) -> int:
	var ix := int(x)
	var iz := int(z)
	return ground[iz * w + ix] if inside(ix, iz) else G_WATER


func deco_at(x: int, z: int) -> int:
	return deco[z * w + x] if inside(x, z) else 0


## Круг радиуса r с центром (x, z) задевает препятствие?
func blocked(x: float, z: float, r: float) -> bool:
	var x0 := int(floor(x - r))
	var x1 := int(floor(x + r))
	var z0 := int(floor(z - r))
	var z1 := int(floor(z + r))
	for iz in range(z0, z1 + 1):
		for ix in range(x0, x1 + 1):
			if not is_solid(ix, iz):
				continue
			var nx: float = clamp(x, ix, ix + 1.0)
			var nz: float = clamp(z, iz, iz + 1.0)
			if (nx - x) * (nx - x) + (nz - z) * (nz - z) < r * r:
				return true
	return false


## Сдвиг со скольжением вдоль стен. Возвращает новую позицию.
func slide(pos: Vector3, step: Vector3, r: float) -> Vector3:
	var n := maxi(1, ceili(step.length() / 0.3))
	var s := step / n
	for i in n:
		if not blocked(pos.x + s.x, pos.z + s.z, r):
			pos.x += s.x
			pos.z += s.z
		elif not blocked(pos.x + s.x, pos.z, r):
			pos.x += s.x
		elif not blocked(pos.x, pos.z + s.z, r):
			pos.z += s.z
		else:
			break
	return pos


## Свободна ли прямая между точками (для стрел и взгляда врагов).
func line_free(a: Vector3, b: Vector3) -> bool:
	var d := a.distance_to(b)
	var n := maxi(1, int(d / 0.5))
	for i in n + 1:
		var p := a.lerp(b, float(i) / n)
		if is_solid(int(p.x), int(p.z)) and ground_at(p.x, p.z) != G_WATER:
			return false
	return true


## Ближайшая свободная точка к (x, z).
func free_near(x: float, z: float, r := 0.45) -> Vector3:
	for ring in 30:
		for i in maxi(1, ring * 6):
			var a := TAU * i / maxi(1, ring * 6)
			var px := x + cos(a) * ring * 0.7
			var pz := z + sin(a) * ring * 0.7
			if not blocked(px, pz, r):
				return Vector3(px, 0, pz)
	return Vector3(x, 0, z)


## Ближайший предмет двора заданного вида (для скриншотов и тестов).
func nearest_prop(kind: String, pos: Vector3) -> Vector3:
	var best := pos
	var bd := 1e18
	for p in data.props:
		if p[0] == kind:
			var d := Vector2(p[1] - pos.x, p[2] - pos.z).length_squared()
			if d < bd:
				bd = d
				best = Vector3(p[1], 0, p[2])
	return best


## Ближайшая клетка с такой растительностью в радиусе 60 м (или ZERO).
func find_deco(kind: int, pos: Vector3) -> Vector3:
	var best := Vector3.ZERO
	var bd := 1e18
	for z in range(maxi(0, int(pos.z) - 60), mini(h, int(pos.z) + 60)):
		for x in range(maxi(0, int(pos.x) - 60), mini(w, int(pos.x) + 60)):
			if deco[z * w + x] == kind:
				var d := Vector2(x - pos.x, z - pos.z).length_squared()
				if d < bd:
					bd = d
					best = Vector3(x + 0.5, 0, z + 0.5)
	return best
