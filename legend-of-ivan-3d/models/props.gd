class_name Props
extends RefCounted
## Дома, заборы, огороды и прочий сельский реквизит. Всё добавляется в MeshKit чанка.

const WALLS := [Color(0.98, 0.93, 0.78), Color(0.98, 0.84, 0.42), Color(0.62, 0.82, 0.93), Color(0.62, 0.84, 0.6), Color(0.96, 0.7, 0.66),
	Color(0.97, 0.97, 0.95), Color(0.8, 0.45, 0.33), Color(0.72, 0.52, 0.34), Color(0.5, 0.72, 0.72)]
const ROOFS := [Color(0.82, 0.25, 0.2), Color(0.56, 0.3, 0.2), Color(0.38, 0.42, 0.5), Color(0.22, 0.5, 0.36), Color(0.2, 0.42, 0.7), Color(0.72, 0.4, 0.2)]
const TRIMS := [Color(1, 1, 1), Color(0.25, 0.5, 0.85), Color(0.2, 0.6, 0.4), Color(0.95, 0.95, 0.9)]
const FENCE := [Color(0.3, 0.6, 0.35), Color(0.3, 0.5, 0.8), Color(0.62, 0.42, 0.26), Color(0.95, 0.85, 0.4), Color(0.85, 0.85, 0.85), Color(0.75, 0.3, 0.25), Color(0.5, 0.36, 0.24)]
const STONE := Color(0.84, 0.76, 0.58)
const WOOD := Color(0.62, 0.43, 0.26)
const GLASS := Color(0.45, 0.75, 0.95)


static func _wall_xf(xf: Transform3D, n: Vector3, dist: float, along: float, y: float) -> Transform3D:
	# локальная +Z смотрит наружу из стены
	var t := Vector3(n.z, 0, -n.x)
	return xf * Transform3D(Basis(Vector3.UP, atan2(n.x, n.z)), n * dist + t * along + Vector3(0, y, 0))


static func _window(k: MeshKit, wx: Transform3D, trim: Color, w := 1.1, h := 1.2) -> void:
	k.box(wx, Vector3(w + 0.3, h + 0.3, 0.16), trim, 0.05)
	k.box(wx * MeshKit.at(Vector3(0, 0, 0.06)), Vector3(w, h, 0.1), GLASS)
	k.box(wx * MeshKit.at(Vector3(0, 0, 0.1)), Vector3(0.08, h, 0.08), trim)
	k.box(wx * MeshKit.at(Vector3(0, 0.12, 0.1)), Vector3(w, 0.08, 0.08), trim)
	k.box(wx * MeshKit.at(Vector3(0, -h * 0.5 - 0.18, 0.1)), Vector3(w + 0.5, 0.1, 0.3), trim)


static func _door(k: MeshKit, wx: Transform3D, col: Color, trim: Color, w := 1.1, h := 2.0) -> void:
	k.box(wx * MeshKit.at(Vector3(0, h * 0.5, 0)), Vector3(w + 0.3, h + 0.15, 0.16), trim, 0.05)
	k.box(wx * MeshKit.at(Vector3(0, h * 0.5 - 0.04, 0.07)), Vector3(w, h - 0.08, 0.1), col, 0.04)
	k.ball(wx * MeshKit.at(Vector3(w * 0.32, h * 0.48, 0.16)), Vector3.ONE * 0.07, Color(1, 0.85, 0.3), 3, 6)


## Дом по записи уровня. Возвращает список вывесок [[текст, позиция, поворот], ...].
static func building(k: MeshKit, b: Dictionary) -> Array:
	var st := int(b.st)
	var signs := []
	if b.has("p"):
		var pts := PackedVector2Array()
		for p in b.p:
			pts.append(Vector2(p[0], p[1]))
		var hgt := 3.3 * int(b.get("lv", 1)) + 0.4
		var wc: Color = WALLS[st % WALLS.size()]
		k.extrude(pts, 0.0, 0.45, STONE.darkened(0.25), STONE)
		k.extrude(pts, 0.45, hgt, wc, Color(0.42, 0.44, 0.5))
		if b.has("door"):
			var n := Vector3(b.door[2], 0, b.door[3])
			var wx := Transform3D(Basis(Vector3.UP, atan2(n.x, n.z)), Vector3(b.door[0], 0, b.door[1]) - n * 0.95)
			_door(k, wx, WOOD.darkened(0.2), Color.WHITE, 1.3, 2.1)
			if b.has("sign"):
				signs.append([b.sign[0], wx * Vector3(0, 2.75, 0.12), atan2(n.x, n.z)])
		return signs
	var w: float = b.s[0]
	var d: float = b.s[1]
	var xf := MeshKit.at(Vector3(b.c[0], 0, b.c[1]), -float(b.r))
	var kind: String = b.t
	# стена с дверью
	var dn := Vector3.ZERO
	var dal := 0.0
	if b.has("door"):
		var lp: Vector3 = xf.affine_inverse() * Vector3(b.door[0], 0, b.door[1])
		if absf(lp.x) / w > absf(lp.z) / d:
			dn = Vector3(signf(lp.x), 0, 0)
			dal = clampf(lp.z * -dn.x, -d * 0.5 + 1.0, d * 0.5 - 1.0)
		else:
			dn = Vector3(0, 0, signf(lp.z))
			dal = clampf(lp.x * dn.z, -w * 0.5 + 1.0, w * 0.5 - 1.0)
	var sides := [[Vector3(1, 0, 0), w * 0.5, d], [Vector3(-1, 0, 0), w * 0.5, d], [Vector3(0, 0, 1), d * 0.5, w], [Vector3(0, 0, -1), d * 0.5, w]]
	if kind == "shed":
		var hgt := 2.3
		var wc: Color = [WOOD, WOOD.lightened(0.15), Color(0.6, 0.6, 0.62), Color(0.75, 0.4, 0.3)][st % 4]
		k.box(xf * MeshKit.at(Vector3(0, hgt * 0.5, 0)), Vector3(w, hgt, d), wc, 0.1)
		var rc := Color(0.5, 0.52, 0.58) if st % 3 else Color(0.5, 0.3, 0.22)
		if w >= d:
			k.gable_roof(xf * MeshKit.at(Vector3(0, hgt, 0)), w + 0.5, d + 0.6, d * 0.28, rc, wc, 3)
		else:
			k.gable_roof(xf * MeshKit.at(Vector3(0, hgt, 0), PI * 0.5), d + 0.5, w + 0.6, w * 0.28, rc, wc, 3)
		if dn != Vector3.ZERO:
			var dist := (w if dn.x != 0.0 else d) * 0.5
			_door(k, _wall_xf(xf, dn, dist, dal, 0), wc.darkened(0.3), wc.darkened(0.15), 1.4, 1.9)
		return signs
	if kind == "block":
		var lv := int(b.get("lv", 1))
		var hgt := 3.3 * lv + 0.5
		var wc: Color = [Color(0.93, 0.9, 0.84), Color(0.86, 0.8, 0.7), Color(0.8, 0.86, 0.9), Color(0.92, 0.82, 0.7), Color(0.85, 0.5, 0.4)][st % 5]
		k.box(xf * MeshKit.at(Vector3(0, 0.25, 0)), Vector3(w + 0.3, 0.5, d + 0.3), STONE.darkened(0.25), 0.08)
		k.box(xf * MeshKit.at(Vector3(0, hgt * 0.5 + 0.25, 0)), Vector3(w, hgt - 0.5, d), wc, 0.12)
		k.box(xf * MeshKit.at(Vector3(0, hgt + 0.15, 0)), Vector3(w + 0.4, 0.4, d + 0.4), wc.darkened(0.25), 0.1)
		k.box(xf * MeshKit.at(Vector3(0, hgt + 0.36, 0)), Vector3(w - 0.4, 0.05, d - 0.4), Color(0.4, 0.42, 0.48))
		for s in sides:
			var n: Vector3 = s[0]
			var cnt := int(s[2] / 3.2)
			for fl in lv:
				for i in cnt:
					var al = (i + 0.5 - cnt * 0.5) * (s[2] / maxf(cnt, 1))
					if n == dn and fl == 0 and absf(al - dal) < 2.2:
						continue
					_window(k, _wall_xf(xf, n, s[1], al, 2.0 + fl * 3.3), Color.WHITE, 1.5, 1.4)
		if dn != Vector3.ZERO:
			var dist := (w if dn.x != 0.0 else d) * 0.5
			var wx := _wall_xf(xf, dn, dist, dal, 0)
			_door(k, wx * MeshKit.at(Vector3(0, 0.3, 0)), Color(0.35, 0.5, 0.65), Color.WHITE, 1.6, 2.2)
			k.box(wx * MeshKit.at(Vector3(0, 0.15, 0.7)), Vector3(2.6, 0.3, 1.4), STONE, 0.06)
			k.box(wx * MeshKit.at(Vector3(0, 2.75, 0.7)), Vector3(3.0, 0.16, 1.6), ROOFS[st % ROOFS.size()], 0.05)
			if b.has("sign"):
				var names: Array = b.sign
				for i in names.size():
					var off := (i - (names.size() - 1) * 0.5) * 4.6
					var room := (d if dn.x != 0.0 else w) * 0.5 - 2.0
					off = clampf(dal + off, -room, room)
					var sx := _wall_xf(xf, dn, dist, off, 3.35 if lv == 1 else 3.6)
					k.box(sx * MeshKit.at(Vector3(0, 0, 0.08)), Vector3(4.2, 0.9, 0.14), Color(0.16, 0.3, 0.55), 0.06)
					signs.append([names[i], sx * Vector3(0, 0, 0.17), atan2((sx.basis * Vector3.BACK).x, (sx.basis * Vector3.BACK).z)])
		return signs
	# деревенский дом
	var lv := int(b.get("lv", 1))
	var hgt := 2.7 * lv
	var wc: Color = WALLS[st % WALLS.size()]
	var rc: Color = ROOFS[(st >> 4) % ROOFS.size()]
	var trim: Color = TRIMS[(st >> 7) % TRIMS.size()]
	k.box(xf * MeshKit.at(Vector3(0, 0.25, 0)), Vector3(w + 0.25, 0.5, d + 0.25), STONE.darkened(0.2), 0.1)
	k.box(xf * MeshKit.at(Vector3(0, 0.4 + hgt * 0.5, 0)), Vector3(w, hgt, d), wc, 0.14)
	# углы и карниз
	k.box(xf * MeshKit.at(Vector3(0, 0.4 + hgt - 0.08, 0)), Vector3(w + 0.16, 0.2, d + 0.16), trim, 0.05)
	var rh := minf(w, d) * 0.42
	var top := 0.4 + hgt
	var hip := 0.0 if (st >> 9) % 4 else minf(w, d) * 0.4
	if w >= d:
		k.gable_roof(xf * MeshKit.at(Vector3(0, top, 0)), w + 0.9, d + 1.1, rh, rc, wc.darkened(0.06), 5, hip)
	else:
		k.gable_roof(xf * MeshKit.at(Vector3(0, top, 0), PI * 0.5), d + 0.9, w + 1.1, rh, rc, wc.darkened(0.06), 5, hip)
	# труба
	var cp := Vector3(w * 0.22, top + rh * 0.45, 0) if w >= d else Vector3(0, top + rh * 0.45, d * 0.22)
	k.box(xf * MeshKit.at(cp + Vector3(0, 0.5, 0)), Vector3(0.6, 1.5, 0.6), Color(0.72, 0.36, 0.28), 0.06)
	k.box(xf * MeshKit.at(cp + Vector3(0, 1.3, 0)), Vector3(0.78, 0.18, 0.78), Color(0.5, 0.26, 0.2), 0.04)
	for s in sides:
		var n: Vector3 = s[0]
		var cnt := maxi(1, int(s[2] / 3.0))
		for fl in lv:
			for i in cnt:
				var al = (i + 0.5 - cnt * 0.5) * (s[2] / cnt)
				if n == dn and fl == 0 and absf(al - dal) < 1.6:
					continue
				_window(k, _wall_xf(xf, n, s[1], al, 1.85 + fl * 2.7), trim)
	if dn != Vector3.ZERO:
		var dist := (w if dn.x != 0.0 else d) * 0.5
		var wx := _wall_xf(xf, dn, dist, dal, 0)
		_door(k, wx * MeshKit.at(Vector3(0, 0.4, 0)), [WOOD, Color(0.3, 0.45, 0.7), Color(0.6, 0.25, 0.2)][st % 3], trim)
		# крыльцо с навесом
		k.box(wx * MeshKit.at(Vector3(0, 0.2, 0.6)), Vector3(2.0, 0.4, 1.2), WOOD.lightened(0.2), 0.06)
		k.box(wx * MeshKit.at(Vector3(0, 0.1, 1.35)), Vector3(1.6, 0.2, 0.4), WOOD.lightened(0.1), 0.05)
		for sx in [-0.85, 0.85]:
			k.box(wx * MeshKit.at(Vector3(sx, 1.5, 1.05)), Vector3(0.14, 2.2, 0.14), trim)
		var px := wx * Transform3D(Basis(Vector3.RIGHT, 0.3), Vector3(0, 2.75, 0.6))
		k.box(px, Vector3(2.3, 0.14, 1.5), rc, 0.05)
	return signs


static func fence(k: MeshKit, f: Dictionary) -> void:
	var pts: Array = f.p
	var style := int(f.s)
	var col: Color = FENCE[int(f.c) % FENCE.size()]
	for i in pts.size() - 1:
		var a := Vector3(pts[i][0], 0, pts[i][1])
		var b := Vector3(pts[i + 1][0], 0, pts[i + 1][1])
		var ln := a.distance_to(b)
		if ln < 0.05:
			continue
		var dir := (b - a) / ln
		var yaw := atan2(dir.x, dir.z)   # локальная +Z вдоль забора
		var mid := (a + b) * 0.5
		match style:
			0:  # каменная кладка из скруглённых блоков
				var n := maxi(1, roundi(ln / 1.3))
				var bl := ln / n
				for j in n:
					var p := a + dir * (j + 0.5) * bl
					var shade := 0.06 * ((j + i) % 3)
					k.box(MeshKit.at(p + Vector3(0, 0.42, 0), yaw), Vector3(0.62, 0.84, bl + 0.04), STONE.darkened(shade), 0.14)
			2:  # живая изгородь
				k.box(MeshKit.at(mid + Vector3(0, 0.55, 0), yaw), Vector3(0.95, 1.1, ln + 0.5), Color(0.25, 0.6, 0.25), 0.3)
			3:  # жерди
				var n := maxi(1, roundi(ln / 2.2))
				for j in n + 1:
					k.box(MeshKit.at(a + dir * (ln * j / n) + Vector3(0, 0.55, 0), yaw), Vector3(0.18, 1.1, 0.18), WOOD, 0.04)
				for y in [0.45, 0.85]:
					k.box(MeshKit.at(mid + Vector3(0, y, 0), yaw), Vector3(0.09, 0.12, ln), WOOD.lightened(0.1))
			_:  # штакетник
				var n := maxi(1, roundi(ln / 2.4))
				for j in n + 1:
					k.box(MeshKit.at(a + dir * (ln * j / n) + Vector3(0, 0.65, 0), yaw), Vector3(0.2, 1.3, 0.2), col.darkened(0.3), 0.04)
				for y in [0.35, 0.9]:
					k.box(MeshKit.at(mid + Vector3(0, y, 0), yaw), Vector3(0.08, 0.1, ln), col.darkened(0.2))
				var m := maxi(1, int(ln / 0.42))
				for j in m:
					var p := a + dir * (j + 0.5) * (ln / m)
					k.box(MeshKit.at(p + Vector3(0, 0.62, 0), yaw), Vector3(0.14, 1.05, 0.3), col)


static func _rx(xf: Transform3D, pos: Vector3, yaw := 0.0) -> Transform3D:
	# цилиндр, лежащий на боку: ось Y -> локальная Z
	return xf * Transform3D(Basis(Vector3.UP, yaw) * Basis(Vector3.RIGHT, PI * 0.5), pos)


static func prop(k: MeshKit, p: Array) -> void:
	var kind: String = p[0]
	var xf := MeshKit.at(Vector3(p[1], 0, p[2]), -deg_to_rad(p[3]))
	var h := int(p[1] * 31 + p[2] * 17)
	match kind:
		"bed":
			var w: float = p[4]
			var d: float = p[5]
			var t := int(p[6])
			var rows := maxi(1, int(d / 1.3))
			for r in rows:
				var z := (r + 0.5 - rows * 0.5) * (d / rows)
				k.box(xf * MeshKit.at(Vector3(0, 0.13, z)), Vector3(w, 0.26, d / rows - 0.35), Color(0.45, 0.3, 0.2), 0.1)
				var n := maxi(1, int(w / 0.75))
				for i in n:
					var c := xf * MeshKit.at(Vector3((i + 0.5 - n * 0.5) * (w / n), 0.3, z))
					match t:
						0:  # капуста
							k.ball(c, Vector3(0.28, 0.22, 0.28), Color(0.6, 0.86, 0.5), 4, 7, Color(0.3, 0.6, 0.3))
						1:  # помидоры
							k.cyl(c, 0.03, 0.03, 0.6, WOOD, 4, false)
							k.ball(c * MeshKit.at(Vector3(0, 0.3, 0)), Vector3(0.22, 0.3, 0.22), Color(0.25, 0.6, 0.25), 4, 6)
							k.ball(c * MeshKit.at(Vector3(0.16, 0.25, 0.1)), Vector3.ONE * 0.09, Color(0.95, 0.2, 0.15), 3, 5)
							k.ball(c * MeshKit.at(Vector3(-0.12, 0.4, 0.14)), Vector3.ONE * 0.08, Color(0.95, 0.2, 0.15), 3, 5)
						_:  # морковка/лук: зелёные хвостики
							k.cyl(c, 0.14, 0.02, 0.42, Color(0.3, 0.7, 0.25), 5, false, Color(0.5, 0.85, 0.35))
		"flowerbed":
			k.box(xf * MeshKit.at(Vector3(0, 0.12, 0)), Vector3(2.4, 0.24, 0.9), Color(0.5, 0.33, 0.22), 0.1)
			var pal := [Color(0.95, 0.3, 0.3), Color(1, 0.85, 0.25), Color(0.95, 0.55, 0.85), Color(1, 1, 1), Color(0.6, 0.45, 0.95)]
			for i in 7:
				var c: Color = pal[(i + int(p[4])) % pal.size()]
				var pos := Vector3(-1.0 + i * 0.33, 0.24, 0.18 * (1 if i % 2 else -1))
				k.cyl(xf * MeshKit.at(pos), 0.02, 0.02, 0.3, Color(0.25, 0.6, 0.22), 4, false)
				k.ball(xf * MeshKit.at(pos + Vector3(0, 0.33, 0)), Vector3(0.13, 0.09, 0.13), c, 4, 7)
		"greenhouse":
			var gl := Color(0.82, 0.95, 0.96)
			k.box(xf * MeshKit.at(Vector3(0, 0.75, 0)), Vector3(2.8, 1.5, 5.8), gl, 0.12)
			k.gable_roof(xf * MeshKit.at(Vector3(0, 1.5, 0), PI * 0.5), 5.9, 3.0, 0.8, gl.darkened(0.05), gl, 2)
			for i in 5:
				k.box(xf * MeshKit.at(Vector3(0, 0.8, -2.9 + i * 1.45)), Vector3(2.9, 1.62, 0.08), Color.WHITE)
		"woodpile":
			for row in 3:
				for i in 5 - row:
					var x := (i + 0.5 - (5 - row) * 0.5) * 0.46
					k.cyl(_rx(xf, Vector3(x, 0.22 + row * 0.4, -0.45), PI * 0.5 * 0), 0.22, 0.22, 0.9, WOOD.darkened(0.1), 7, true, Color(0.88, 0.72, 0.48))
		"barrel":
			k.cyl(xf, 0.38, 0.42, 0.95, Color(0.25, 0.45, 0.75), 10, true, Color(0.3, 0.5, 0.8))
			k.cyl(xf * MeshKit.at(Vector3(0, 0.9, 0)), 0.36, 0.36, 0.03, Color(0.5, 0.8, 0.95), 10)
		"doghouse":
			k.box(xf * MeshKit.at(Vector3(0, 0.45, 0)), Vector3(1.1, 0.9, 1.3), WOOD.lightened(0.15), 0.06)
			k.gable_roof(xf * MeshKit.at(Vector3(0, 0.9, 0), PI * 0.5), 1.6, 1.4, 0.5, Color(0.75, 0.25, 0.2), WOOD, 2)
			k.box(xf * MeshKit.at(Vector3(0, 0.33, 0.62)), Vector3(0.5, 0.6, 0.1), Color(0.15, 0.1, 0.1), 0.04)
		"clothesline":
			for sx in [-2.0, 2.0]:
				k.box(xf * MeshKit.at(Vector3(sx, 0.95, 0)), Vector3(0.12, 1.9, 0.12), WOOD)
				k.box(xf * MeshKit.at(Vector3(sx, 1.85, 0)), Vector3(0.1, 0.1, 0.7), WOOD)
			k.box(xf * MeshKit.at(Vector3(0, 1.82, 0)), Vector3(4.0, 0.03, 0.03), Color.WHITE)
			var cl := [Color(1, 1, 1), Color(0.95, 0.4, 0.4), Color(0.4, 0.6, 0.95), Color(1, 0.9, 0.4), Color(0.6, 0.9, 0.6)]
			for i in 4:
				var ww := 0.5 + 0.2 * ((h + i) % 3)
				k.box(xf * MeshKit.at(Vector3(-1.4 + i * 0.95, 1.4 - 0.1 * ((h + i) % 2), 0)), Vector3(ww, 0.8 + 0.2 * ((h + i) % 2), 0.05), cl[(h + i) % cl.size()], 0.02)
		"well":
			k.cyl(xf, 0.8, 0.8, 0.85, STONE.darkened(0.1), 10, true, STONE)
			k.cyl(xf * MeshKit.at(Vector3(0, 0.82, 0)), 0.6, 0.6, 0.05, Color(0.2, 0.45, 0.7), 10)
			for sx in [-0.7, 0.7]:
				k.box(xf * MeshKit.at(Vector3(sx, 1.4, 0)), Vector3(0.14, 1.5, 0.14), WOOD)
			k.gable_roof(xf * MeshKit.at(Vector3(0, 2.1, 0)), 2.1, 1.7, 0.6, Color(0.75, 0.28, 0.2), WOOD, 2)
			k.cyl(_rx(xf, Vector3(-0.6, 1.6, 0), PI * 0.5), 0.1, 0.1, 1.2, WOOD.darkened(0.2), 6)
		"coop":
			k.box(xf * MeshKit.at(Vector3(0, 0.75, 0)), Vector3(2.0, 1.1, 1.6), Color(0.9, 0.8, 0.55), 0.06)
			for sx in [-0.8, 0.8]:
				for sz in [-0.6, 0.6]:
					k.box(xf * MeshKit.at(Vector3(sx, 0.12, sz)), Vector3(0.12, 0.3, 0.12), WOOD)
			k.gable_roof(xf * MeshKit.at(Vector3(0, 1.3, 0)), 2.4, 2.0, 0.6, Color(0.6, 0.3, 0.2), Color(0.9, 0.8, 0.55), 2)
			k.box(xf * MeshKit.at(Vector3(0.3, 0.6, 0.8)), Vector3(0.4, 0.5, 0.08), Color(0.2, 0.14, 0.1))
			# курица
			var hx := xf * MeshKit.at(Vector3(-0.5, 0, 1.5), 0.6)
			k.ball(hx * MeshKit.at(Vector3(0, 0.28, 0)), Vector3(0.2, 0.2, 0.26), Color.WHITE, 4, 7)
			k.ball(hx * MeshKit.at(Vector3(0, 0.5, 0.2)), Vector3.ONE * 0.12, Color.WHITE, 4, 6)
			k.box(hx * MeshKit.at(Vector3(0, 0.62, 0.2)), Vector3(0.04, 0.1, 0.12), Color(0.9, 0.15, 0.15))
			k.box(hx * MeshKit.at(Vector3(0, 0.48, 0.34)), Vector3(0.06, 0.05, 0.1), Color(1, 0.7, 0.1))
		"haystack":
			k.cyl(xf, 1.3, 1.25, 1.0, Color(0.9, 0.74, 0.3), 10, false, Color(0.96, 0.82, 0.36))
			k.ball(xf * MeshKit.at(Vector3(0, 1.0, 0)), Vector3(1.28, 1.1, 1.28), Color(0.98, 0.86, 0.4), 6, 10, Color(0.9, 0.74, 0.3))
		"bench":
			k.box(xf * MeshKit.at(Vector3(0, 0.45, 0)), Vector3(1.6, 0.1, 0.5), WOOD.lightened(0.2), 0.03)
			for sx in [-0.65, 0.65]:
				k.box(xf * MeshKit.at(Vector3(sx, 0.22, 0)), Vector3(0.12, 0.44, 0.45), WOOD)


## Столб ЛЭП с проводами к следующему. w = [вид, [x, z, аист], следующая точка или null].
static func pole(k: MeshKit, w: Array) -> void:
	var tower: bool = w[0] == "tower"
	var p := Vector3(w[1][0], 0, w[1][1])
	var hgt := 16.0 if tower else 7.0
	var yaw := 0.0
	if w[2] != null:
		var q := Vector3(w[2][0], 0, w[2][1])
		yaw = atan2((q - p).x, (q - p).z)
	var xf := MeshKit.at(p, yaw)
	var arm := 3.0 if tower else 1.1
	if tower:
		var gr := Color(0.7, 0.72, 0.76)
		for s in [[-1, -1], [1, -1], [1, 1], [-1, 1]]:
			var bx := Transform3D(Basis(Vector3(s[1], 0, -s[0]).normalized(), 0.085), p + Vector3(s[0], 0, s[1]) * 1.4)
			k.cyl(bx, 0.1, 0.07, hgt, gr, 5, false)
		for y in [4.0, 8.0, 12.0]:
			var sz = 2.8 * (1.0 - y / hgt) + 0.3
			k.box(xf * MeshKit.at(Vector3(0, y, 0)), Vector3(sz, 0.1, sz), gr)
		k.box(xf * MeshKit.at(Vector3(0, hgt - 1.0, 0)), Vector3(arm * 2 + 0.6, 0.18, 0.18), gr)
		k.box(xf * MeshKit.at(Vector3(0, hgt - 3.5, 0)), Vector3(arm * 2 + 2.0, 0.18, 0.18), gr)
	else:
		k.cyl(xf, 0.16, 0.12, hgt, Color(0.5, 0.38, 0.28), 7, true)
		k.box(xf * MeshKit.at(Vector3(0, hgt - 0.6, 0)), Vector3(arm * 2 + 0.3, 0.12, 0.12), Color(0.45, 0.34, 0.25))
		for sx in [-arm, 0.0, arm]:
			k.cyl(xf * MeshKit.at(Vector3(sx, hgt - 0.55, 0)), 0.06, 0.06, 0.2, Color.WHITE, 5)
		if int(w[1][2]) == 1:
			# гнездо аиста
			k.cyl(xf * MeshKit.at(Vector3(0, hgt, 0)), 0.5, 0.85, 0.35, Color(0.45, 0.33, 0.2), 9, true, Color(0.6, 0.45, 0.28))
			var sx2 := xf * MeshKit.at(Vector3(0, hgt + 0.35, 0), 0.7)
			k.cyl(sx2 * MeshKit.at(Vector3(0.08, 0, 0)), 0.025, 0.025, 0.6, Color(0.9, 0.3, 0.2), 4, false)
			k.cyl(sx2 * MeshKit.at(Vector3(-0.08, 0, 0)), 0.025, 0.025, 0.6, Color(0.9, 0.3, 0.2), 4, false)
			k.ball(sx2 * MeshKit.at(Vector3(0, 0.8, 0)), Vector3(0.24, 0.26, 0.4), Color.WHITE, 5, 8)
			k.ball(sx2 * MeshKit.at(Vector3(0, 0.78, -0.3)), Vector3(0.18, 0.14, 0.2), Color(0.1, 0.1, 0.1), 4, 6)
			k.cyl(sx2 * MeshKit.at(Vector3(0, 0.9, 0.25)), 0.07, 0.06, 0.5, Color.WHITE, 5, false)
			k.ball(sx2 * MeshKit.at(Vector3(0, 1.45, 0.28)), Vector3.ONE * 0.13, Color.WHITE, 4, 6)
			k.cyl(Transform3D(sx2.basis * Basis(Vector3.RIGHT, PI * 0.5), sx2 * Vector3(0, 1.43, 0.36)), 0.04, 0.01, 0.45, Color(0.95, 0.3, 0.15), 4)
	if w[2] == null:
		return
	var q := Vector3(w[2][0], 0, w[2][1])
	var wy := hgt - (1.0 if tower else 0.4)
	var right := Vector3(cos(yaw), 0, -sin(yaw))
	for sx in [-arm, arm] if tower else [-arm, 0.0, arm]:
		var prev = p + right * sx + Vector3(0, wy, 0)
		for i in range(1, 7):
			var t := i / 6.0
			var sag := 4.0 * t * (1.0 - t) * (2.5 if tower else 0.7)
			var cur = p.lerp(q, t) + right * sx + Vector3(0, wy - sag, 0)
			var d = cur - prev
			var bz = d.normalized()
			var bx := Vector3.UP.cross(bz).normalized()
			k.box(Transform3D(Basis(bx, bz.cross(bx), bz), (prev + cur) * 0.5), Vector3(0.05, 0.05, d.length()), Color(0.15, 0.15, 0.18))
			prev = cur


## Разметка трассы и шоссе, шпалы и рельсы. seg = [вид, a, b, ширина].
static func road_detail(k: MeshKit, seg: Array) -> void:
	var a := Vector3(seg[1].x, 0, seg[1].y)
	var b := Vector3(seg[2].x, 0, seg[2].y)
	var ln := a.distance_to(b)
	if ln < 0.5:
		return
	var dir := (b - a) / ln
	var yaw := atan2(dir.x, dir.z)
	if seg[0] == "rail":
		var n := int(ln / 0.8)
		for i in n:
			k.box(MeshKit.at(a + dir * (i + 0.5) * (ln / n) + Vector3(0, 0.07, 0), yaw), Vector3(2.5, 0.14, 0.34), Color(0.42, 0.3, 0.22), 0.03)
		for sx in [-0.75, 0.75]:
			k.box(MeshKit.at((a + b) * 0.5 + Vector3(dir.z, 0, -dir.x) * sx + Vector3(0, 0.2, 0), yaw), Vector3(0.12, 0.14, ln + 0.1), Color(0.75, 0.76, 0.8))
		return
	var n := int(ln / 6.0)
	for i in n:
		k.box(MeshKit.at(a + dir * (i + 0.5) * (ln / maxi(n, 1)) + Vector3(0, 0.012, 0), yaw), Vector3(0.18, 0.02, 2.6), Color(0.97, 0.97, 0.92))
	if seg[0] == "m6":
		for sx in [-1.0, 1.0]:
			k.box(MeshKit.at((a + b) * 0.5 + Vector3(dir.z, 0, -dir.x) * sx * (seg[3] * 0.5 - 0.5) + Vector3(0, 0.012, 0), yaw), Vector3(0.18, 0.02, ln), Color(0.97, 0.97, 0.92))
