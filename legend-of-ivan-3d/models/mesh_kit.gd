class_name MeshKit
extends RefCounted
## Копилка геометрии: скруглённые коробки, цилиндры, шары, крыши с цветом в вершинах.
## Всё складывается в один ArrayMesh, чтобы чанк рисовался парой draw call'ов.

var verts := PackedVector3Array()
var norms := PackedVector3Array()
var cols := PackedColorArray()
var idx := PackedInt32Array()


func is_empty() -> bool:
	return idx.is_empty()


func commit() -> ArrayMesh:
	var mesh := ArrayMesh.new()
	if idx.is_empty():
		return mesh
	var arr := []
	arr.resize(Mesh.ARRAY_MAX)
	arr[Mesh.ARRAY_VERTEX] = verts
	arr[Mesh.ARRAY_NORMAL] = norms
	arr[Mesh.ARRAY_COLOR] = cols
	arr[Mesh.ARRAY_INDEX] = idx
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arr)
	return mesh


static func at(pos: Vector3, yaw := 0.0) -> Transform3D:
	return Transform3D(Basis(Vector3.UP, yaw), pos)


func _tri(base: int, a: int, b: int, c: int, lp: Array, out_ref: Vector3) -> void:
	# Godot считает лицевой сторону с обходом по часовой: нормаль (b-a)x(c-a) смотрит внутрь.
	var pa: Vector3 = lp[a]
	var n = (lp[b] - pa).cross(lp[c] - pa)
	var cen: Vector3 = (pa + lp[b] + lp[c]) / 3.0 - out_ref
	if n.dot(cen) > 0.0:
		idx.append(base + a); idx.append(base + c); idx.append(base + b)
	else:
		idx.append(base + a); idx.append(base + b); idx.append(base + c)


## Плоский четырёхугольник a-b-c-d, нормаль в сторону out.
func quad(a: Vector3, b: Vector3, c: Vector3, d: Vector3, col: Color, out: Vector3) -> void:
	var n := (b - a).cross(c - a).normalized()
	var base := verts.size()
	verts.append(a); verts.append(b); verts.append(c); verts.append(d)
	if n.dot(out) < 0.0:
		n = -n
		idx.append(base); idx.append(base + 1); idx.append(base + 2)
		idx.append(base); idx.append(base + 2); idx.append(base + 3)
	else:
		idx.append(base); idx.append(base + 2); idx.append(base + 1)
		idx.append(base); idx.append(base + 3); idx.append(base + 2)
	for i in 4:
		norms.append(n); cols.append(col)


func tri(a: Vector3, b: Vector3, c: Vector3, col: Color, out: Vector3) -> void:
	var n := (b - a).cross(c - a).normalized()
	var base := verts.size()
	verts.append(a); verts.append(b); verts.append(c)
	if n.dot(out) < 0.0:
		n = -n
		idx.append(base); idx.append(base + 1); idx.append(base + 2)
	else:
		idx.append(base); idx.append(base + 2); idx.append(base + 1)
	for i in 3:
		norms.append(n); cols.append(col)


## Коробка с центром в xf.origin. bevel > 0 — скруглённые (снятые) рёбра со сглаженными нормалями.
func box(xf: Transform3D, size: Vector3, col: Color, bevel := 0.0) -> void:
	var h := size * 0.5
	var b: float = min(bevel, min(h.x, min(h.y, h.z)) * 0.9)
	var base := verts.size()
	var lp := []
	if b <= 0.0:
		# 6 граней по 4 вершины
		var axes := [Vector3.RIGHT, Vector3.UP, Vector3.BACK]
		for a in 3:
			var u: Vector3 = axes[(a + 1) % 3]
			var v: Vector3 = axes[(a + 2) % 3]
			for s in [-1.0, 1.0]:
				var n: Vector3 = axes[a] * s
				var c: Vector3 = n * h
				var uu: Vector3 = u * h
				var vv: Vector3 = v * h
				var k := lp.size()
				for q in [c - uu - vv, c + uu - vv, c + uu + vv, c - uu + vv]:
					lp.append(q)
					verts.append(xf * q)
					norms.append(xf.basis * n)
					cols.append(col)
				_tri(base, k, k + 1, k + 2, lp, Vector3.ZERO)
				_tri(base, k, k + 2, k + 3, lp, Vector3.ZERO)
		return
	# 8 углов по 3 вершины (по одной на каждую грань)
	for ci in 8:
		var sx := 1.0 if ci & 4 else -1.0
		var sy := 1.0 if ci & 2 else -1.0
		var sz := 1.0 if ci & 1 else -1.0
		var p := [Vector3(sx * h.x, sy * (h.y - b), sz * (h.z - b)), Vector3(sx * (h.x - b), sy * h.y, sz * (h.z - b)), Vector3(sx * (h.x - b), sy * (h.y - b), sz * h.z)]
		var n := [Vector3(sx, 0, 0), Vector3(0, sy, 0), Vector3(0, 0, sz)]
		for a in 3:
			lp.append(p[a])
			verts.append(xf * p[a])
			norms.append(xf.basis * n[a])
			cols.append(col)
		_tri(base, ci * 3, ci * 3 + 1, ci * 3 + 2, lp, Vector3.ZERO)
	var bit := [4, 2, 1]
	for a in 3:
		var u: int = bit[(a + 1) % 3]
		var v: int = bit[(a + 2) % 3]
		for s in 2:
			var c0: int = bit[a] * s
			var q := [(c0) * 3 + a, (c0 | u) * 3 + a, (c0 | u | v) * 3 + a, (c0 | v) * 3 + a]
			_tri(base, q[0], q[1], q[2], lp, Vector3.ZERO)
			_tri(base, q[0], q[2], q[3], lp, Vector3.ZERO)
	for a in 3:
		for a2 in range(a + 1, 3):
			var third: int = bit[3 - a - a2]
			for sa in 2:
				for sb in 2:
					var c0: int = bit[a] * sa + bit[a2] * sb
					var c1: int = c0 | third
					_tri(base, c0 * 3 + a, c1 * 3 + a, c1 * 3 + a2, lp, Vector3.ZERO)
					_tri(base, c0 * 3 + a, c1 * 3 + a2, c0 * 3 + a2, lp, Vector3.ZERO)


## Цилиндр/конус: основание в xf.origin, ось вверх по Y.
func cyl(xf: Transform3D, r0: float, r1: float, height: float, col: Color, sides := 10, caps := true, col_top = null) -> void:
	var base := verts.size()
	var lp := []
	var ct: Color = col if col_top == null else col_top
	var slope = (r0 - r1) / max(height, 0.001)
	for i in sides:
		var a := TAU * i / sides
		var d := Vector3(cos(a), 0, sin(a))
		var n = (d + Vector3.UP * slope).normalized()
		for t in 2:
			var p := d * (r0 if t == 0 else r1) + Vector3.UP * (height * t)
			lp.append(p)
			verts.append(xf * p)
			norms.append(xf.basis * n)
			cols.append(col if t == 0 else ct)
	var mid := Vector3(0, height * 0.5, 0)
	for i in sides:
		var j := (i + 1) % sides
		var cref := Vector3(0, (lp[i * 2] as Vector3).y, 0)
		_tri(base, i * 2, j * 2, j * 2 + 1, lp, mid if r0 == r1 else cref + Vector3(0, height * 0.5, 0))
		_tri(base, i * 2, j * 2 + 1, i * 2 + 1, lp, mid if r0 == r1 else cref + Vector3(0, height * 0.5, 0))
	if not caps:
		return
	for t in 2:
		var r := r0 if t == 0 else r1
		if r <= 0.001:
			continue
		var b2 := verts.size()
		var lp2 := []
		var n := Vector3.DOWN if t == 0 else Vector3.UP
		for i in sides:
			var a := TAU * i / sides
			var p := Vector3(cos(a) * r, height * t, sin(a) * r)
			lp2.append(p)
			verts.append(xf * p)
			norms.append(xf.basis * n)
			cols.append(col if t == 0 else ct)
		for i in range(1, sides - 1):
			_tri(b2, 0, i, i + 1, lp2, Vector3(0, height * t, 0) - n)


## Эллипсоид с центром в xf.origin.
func ball(xf: Transform3D, radius: Vector3, col: Color, rings := 6, sides := 10, col_bottom = null) -> void:
	var base := verts.size()
	var lp := []
	var cb: Color = col if col_bottom == null else col_bottom
	for r in rings + 1:
		var phi := PI * r / rings
		var y := cos(phi)
		var s := sin(phi)
		for i in sides:
			var a := TAU * i / sides
			var d := Vector3(cos(a) * s, y, sin(a) * s)
			lp.append(d * radius)
			verts.append(xf * (d * radius))
			norms.append((xf.basis * (d / radius)).normalized())
			cols.append(cb.lerp(col, y * 0.5 + 0.5))
	for r in rings:
		for i in sides:
			var j := (i + 1) % sides
			var a := r * sides + i
			var b := r * sides + j
			var c := (r + 1) * sides + j
			var d2 := (r + 1) * sides + i
			if r > 0:
				_tri(base, a, b, c, lp, Vector3.ZERO)
			if r < rings - 1:
				_tri(base, a, c, d2, lp, Vector3.ZERO)


## Двускатная крыша: конёк вдоль локальной оси X. w — длина по X, d — ширина по Z, h — высота конька.
## Скаты набраны из рядов «черепицы» (ступеньками), фронтоны закрыты треугольниками.
func gable_roof(xf: Transform3D, w: float, d: float, h: float, col: Color, gable_col: Color, rows := 5, hip := 0.0) -> void:
	var hw := w * 0.5
	var hd := d * 0.5
	var col2 := col.darkened(0.12)
	for side in [-1.0, 1.0]:
		for r in rows:
			var t0 := float(r) / rows
			var t1 := float(r + 1) / rows
			var z0 = side * hd * (1.0 - t0)
			var z1 = side * hd * (1.0 - t1)
			var y0 := h * t0
			var y1 := h * t1
			var lift := 0.09
			var x0 := hw - hip * t0
			var x1 := hw - hip * t1
			var c := col if r % 2 == 0 else col2
			var a := xf * Vector3(-x0, y0 + lift, z0)
			var b := xf * Vector3(x0, y0 + lift, z0)
			var c2 := xf * Vector3(x1, y1 + lift, z1)
			var d2 := xf * Vector3(-x1, y1 + lift, z1)
			quad(a, b, c2, d2, c, xf.basis * Vector3(0, 1, side))
			# торец ряда
			quad(xf * Vector3(-x0, y0, z0), xf * Vector3(x0, y0, z0), b, a, c.darkened(0.2), xf.basis * Vector3(0, 0, side))
	for sx in [-1.0, 1.0]:
		if hip > 0.0:
			# вальма: наклонный треугольник
			tri(xf * Vector3(sx * hw, 0.09, -hd), xf * Vector3(sx * hw, 0.09, hd), xf * Vector3(sx * (hw - hip), h + 0.09, 0), col2, xf.basis * Vector3(sx, 1, 0))
		else:
			var inset := 0.35
			tri(xf * Vector3(sx * (hw - inset), 0, -hd + inset), xf * Vector3(sx * (hw - inset), 0, hd - inset), xf * Vector3(sx * (hw - inset), h * (1.0 - inset / hd), 0), gable_col, xf.basis * Vector3(sx, 0, 0))
			# свес крыши сбоку
			tri(xf * Vector3(sx * hw, 0.09, -hd), xf * Vector3(sx * hw, 0.09, hd), xf * Vector3(sx * hw, h + 0.09, 0), col.darkened(0.25), xf.basis * Vector3(sx, 0, 0))
	# низ свеса
	quad(xf * Vector3(-hw, 0, -hd), xf * Vector3(hw, 0, -hd), xf * Vector3(hw, 0, hd), xf * Vector3(-hw, 0, hd), col.darkened(0.35), xf.basis * Vector3.DOWN)


## Призма по контуру (стены + крышка). pts — Vector2(x, z) в мировых координатах.
func extrude(pts: PackedVector2Array, y0: float, y1: float, col: Color, top_col: Color) -> void:
	var n := pts.size()
	var cen := Vector2.ZERO
	for p in pts:
		cen += p
	cen /= n
	for i in n:
		var a := pts[i]
		var b := pts[(i + 1) % n]
		var e := b - a
		var out := Vector3(e.y, 0, -e.x)
		# наружу — от соседних точек контура: проверяем по знаку площади
		quad(Vector3(a.x, y0, a.y), Vector3(b.x, y0, b.y), Vector3(b.x, y1, b.y), Vector3(a.x, y1, a.y), col, out * _winding(pts))
	var tris := Geometry2D.triangulate_polygon(pts)
	for i in range(0, tris.size(), 3):
		var a := pts[tris[i]]
		var b := pts[tris[i + 1]]
		var c := pts[tris[i + 2]]
		tri(Vector3(a.x, y1, a.y), Vector3(b.x, y1, b.y), Vector3(c.x, y1, c.y), top_col, Vector3.UP)


static func _winding(pts: PackedVector2Array) -> float:
	var s := 0.0
	for i in pts.size():
		var a := pts[i]
		var b := pts[(i + 1) % pts.size()]
		s += a.x * b.y - b.x * a.y
	return 1.0 if s > 0.0 else -1.0
